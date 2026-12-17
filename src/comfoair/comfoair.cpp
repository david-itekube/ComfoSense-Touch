#include "comfoair.h"
#include "commands.h"
#ifndef HEADLESS_BRIDGE
#include "sensor_data.h"
#include "filter_data.h"
#include "control_manager.h"
#include "error_data.h"
#include "../time/time_manager.h"
#endif
#if defined(MATTER_ENABLED) && MATTER_ENABLED
#include "../matter/matter_bridge.h"
#endif
#if defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED
#include "../zigbee/zigbee_bridge.h"
#else
#include "../mqtt/mqtt.h"
#include <WiFi.h>
#endif

#include "../config/validation.h"
#include "../secrets_loader.h"

#include "../serial_logger.h"
#undef Serial
#define Serial LogSerial 

// Only include TWAI wrapper in non-remote client mode
#if !defined(REMOTE_CLIENT_MODE) || !REMOTE_CLIENT_MODE
  #include "twai_wrapper.h"
#endif


void printFrame2(CAN_FRAME *message)
{ /*
  Serial.print(message->id, HEX);
  if (message->extended) Serial.print(" X ");
  else Serial.print(" S ");   
  Serial.print(message->length, DEC);
  for (int i = 0; i < message->length; i++) {
    Serial.print(" ");
    if (message->data.byte[i] < 0x10) Serial.print("0");
    Serial.print(message->data.byte[i], HEX); 
  }
  Serial.println(); */
}

// ============================================================================
// âœ… PROPER: Deduplication based on LAST SENT COMMAND (not CAN state)
// This prevents echo loops while allowing legitimate commands
// ============================================================================
#define subscribe(command) if (mqtt) { mqtt->subscribeTo(MQTT_PREFIX "/commands/" command, [this](char const * _1,uint8_t const * _2, int _3) { \
    Serial.print("Received: "); \
    Serial.println(command); \
    \
    /* Extract requested speed from command */ \
    uint8_t requested_speed = 255; /* 255 = not a speed command */ \
    if (strcmp(command, "ventilation_level_0") == 0) requested_speed = 0; \
    else if (strcmp(command, "ventilation_level_1") == 0) requested_speed = 1; \
    else if (strcmp(command, "ventilation_level_2") == 0) requested_speed = 2; \
    else if (strcmp(command, "ventilation_level_3") == 0) requested_speed = 3; \
    \
    /* Dedup: ignore if requested speed matches CAN-confirmed MVHR speed */ \
    /* AND a command was sent recently (i.e. this is an HA echo).         */ \
    /* Using current_fan_speed (not last_sent) so HA echoes can't poison  */ \
    /* the dedup state when rapid 1→2→1 sequences are sent.               */ \
    unsigned long now = millis(); \
    bool is_echo = (requested_speed != 255 && \
                    requested_speed == this->current_fan_speed && \
                    now - this->last_fan_speed_command_time < 2000); \
    \
    if (is_echo) { \
      Serial.printf("    Echo ignored - MVHR already at speed %d (cmd %lu ms ago)\n", \
                    requested_speed, now - this->last_fan_speed_command_time); \
    } else { \
      Serial.printf("  Sending command to MVHR\n"); \
      this->comfoMessage.sendCommand(command); \
      \
      /* Track command time for echo detection */ \
      if (requested_speed != 255) { \
        this->last_fan_speed_command_time = now; \
      } \
    } \
  }); }

#if !(defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED)
extern comfoair::MQTT *mqtt;
#endif
char mqttTopicMsgBuf[64];
char mqttTopicValBuf[32];
char otherBuf[30];

// Track last published MQTT values — only publish on change to reduce broker load
// Zero heap allocation: fixed arrays with strcmp (no std::map/std::string)
#define MAX_PUBLISHED_TOPICS 56
struct LastPublishedEntry {
  char name[40];
  char value[30];
};
static LastPublishedEntry lastPublished[MAX_PUBLISHED_TOPICS];
static uint8_t lastPublishedCount = 0;
static unsigned long lastHeartbeatTime = 0;
static const unsigned long HEARTBEAT_INTERVAL_MS = 10000;  // Force-republish all values every 10s


// Slow/medium-changing PDOs polled once 8s after boot, every 10 min, and on Refresh.
// Last entry MUST remain PDOID 65 (fan_speed) for quick post-command poll.
static const uint16_t kSlowPdos[] = {
  192, 212, 66, 49, 67, 227, 117, 118, 119, 120, 128, 129, 130, 16,
  216, 217, 218, 221, 274, 275, 276, 290, 291, 292, 294, 65
};
static const uint8_t kSlowPdoCount = sizeof(kSlowPdos) / sizeof(kSlowPdos[0]);

namespace comfoair {
  ComfoAir::ComfoAir() : 
    sensorManager(nullptr), 
    filterManager(nullptr), 
    controlManager(nullptr),
    timeManager(nullptr),
    errorManager(nullptr),
    last_fan_speed_command_time(0),
    current_fan_speed(255) {}  // â† Time-based deduplication

  void ComfoAir::setSensorDataManager(SensorDataManager* manager) {
    sensorManager = manager;
    Serial.println("ComfoAir: SensorDataManager linked ");
  }

  void ComfoAir::setFilterDataManager(FilterDataManager* manager) {
    filterManager = manager;
    Serial.println("ComfoAir: FilterDataManager linked ");
  }

  void ComfoAir::setControlManager(ControlManager* manager) {
    controlManager = manager;
    Serial.println("ComfoAir: ControlManager linked ");
  }

  void ComfoAir::setTimeManager(TimeManager* manager) {
    timeManager = manager;
    Serial.println("ComfoAir: TimeManager linked ");
  }

  // ============================================================================
  // â† NEW FUNCTION
  // ============================================================================
  void ComfoAir::setErrorDataManager(ErrorDataManager* manager) {
    errorManager = manager;
    Serial.println("ComfoAir: ErrorDataManager linked ");
  }
#if defined(MATTER_ENABLED) && MATTER_ENABLED
  void ComfoAir::setMatterBridge(MatterBridge* bridge) {
    matterBridge = bridge;
    Serial.println("ComfoAir: MatterBridge linked");
  }
#endif
#if defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED
  void ComfoAir::setZigbeeBridge(ZigbeeBridge* bridge) {
    zigbeeBridge = bridge;
    Serial.println("ComfoAir: ZigbeeBridge linked");
  }
#endif
  // ============================================================================

  bool ComfoAir::sendCommand(const char* command) {
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      Serial.println("ComfoAir: sendCommand() called in Remote Client Mode - command ignored");
      return false;
    #else
      // Track command time for echo detection — prevents HA echoes
      if (strncmp(command, "ventilation_level_", 18) == 0) {
        uint8_t speed = command[18] - '0';
        if (speed <= 3) {
          last_fan_speed_command_time = millis();
        }
      }
      return comfoMessage.sendCommand(command);
    #endif
  }

  bool ComfoAir::sendAwayDays(uint16_t days) {
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      return false;
    #else
      return comfoMessage.sendAwayDays(days);
    #endif
  }

  void ComfoAir::requestDeviceTime() {
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      Serial.println("ComfoAir: requestDeviceTime() not supported in Remote Client Mode");
    #else
      Serial.println("ComfoAir: Requesting device time via CAN...");
      comfoMessage.requestTime();
    #endif
  }

  void ComfoAir::setDeviceTime(uint32_t device_seconds) {
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      Serial.println("ComfoAir: setDeviceTime() not supported in Remote Client Mode");
    #else
      Serial.printf("ComfoAir: Setting device time to %u seconds since 2000-01-01\n", 
                    device_seconds);
      comfoMessage.setTime(device_seconds);
    #endif
  }

  void ComfoAir::handleDeviceTimeResponse(uint32_t device_seconds) {
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      Serial.println("ComfoAir: handleDeviceTimeResponse() not used in Remote Client Mode");
    #elif !defined(HEADLESS_BRIDGE)
      if (timeManager) {
        timeManager->onDeviceTimeReceived(device_seconds);
      } else {
        Serial.println("ComfoAir: Received device time but TimeManager not linked!");
      }
    #else
      (void)device_seconds;
    #endif
  }

  // ============================================================================
  // ✅ NEW: Request filter days remaining
  // ============================================================================
  void ComfoAir::requestFilterDays() {
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      Serial.println("ComfoAir: requestFilterDays() not supported in Remote Client Mode");
    #else
      Serial.println("ComfoAir: Requesting filter days via CAN...");
      // Send RTR - uses local variable, won't pollute global message state
      // MVHR will respond when ready, we don't wait for response here
      comfoMessage.requestFilterDays();
    #endif
  }

  // ============================================================================
  // ✅ NEW: Request target temperature
  // ============================================================================
  void ComfoAir::requestTargetTemp() {
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      Serial.println("ComfoAir: requestTargetTemp() not supported in Remote Client Mode");
    #else
      Serial.println("ComfoAir: Requesting target temp via CAN...");
      comfoMessage.requestTargetTemp();
    #endif
  }

  // ============================================================================
  // ✅ NEW: Request bypass status
  // ============================================================================
  void ComfoAir::requestBypassStatus() {
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      Serial.println("ComfoAir: requestBypassStatus() not supported in Remote Client Mode");
    #else
      Serial.println("ComfoAir: Requesting bypass status via CAN...");
      comfoMessage.requestBypassStatus();
    #endif
  }

  // ============================================================================
  // ✅ NEW: Request operating mode
  // ============================================================================
  void ComfoAir::requestOperatingMode() {
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      Serial.println("ComfoAir: requestOperatingMode() not supported in Remote Client Mode");
    #else
      Serial.println("ComfoAir: Requesting operating mode via CAN...");
      comfoMessage.requestOperatingMode();
    #endif
  }

  void ComfoAir::requestTempProfile() {
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      Serial.println("ComfoAir: requestTempProfile() not supported in Remote Client Mode");
    #else
      Serial.println("ComfoAir: Requesting temp profile via CAN...");
      comfoMessage.requestTempProfile();
    #endif
  }

  void ComfoAir::requestFanSpeed() {
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      Serial.println("ComfoAir: requestFanSpeed() not supported in Remote Client Mode");
    #else
      Serial.println("ComfoAir: Requesting fan speed via CAN...");
      comfoMessage.requestFanSpeed();
    #endif
  }

  void ComfoAir::refreshSlowData() {
    #if !(defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE)
      Serial.println("ComfoAir: Refreshing all slow PDOs via CAN...");
      slow_data_step = 1;
      last_slow_data_step_time = millis() - 500;
    #endif
  }

  void ComfoAir::setup() {

    
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      // ========================================================================
      // REMOTE CLIENT MODE - NO CAN INITIALIZATION
      // ========================================================================
      Serial.println("\n=== Remote Client Mode - CAN Bus DISABLED ===");
      Serial.println("All communication via MQTT");
      Serial.println("Waiting for MQTT data from bridge device...");
      Serial.println("=== Remote Client Ready ===\n");
      
    #else
      // ========================================================================
      // NORMAL MODE - INITIALIZE CAN BUS
      // ========================================================================
      Serial.println("\n=== CAN Bus Initialization ===");
      Serial.printf("Board: %s\n", getBoardName());
      Serial.println("Using native TWAI driver");
      
      // CAN pins depend on the detected board (getCAN_TX()/getCAN_RX() in board_config.h)
      if (!CAN0.begin(50000)) {
        Serial.println("CAN init FAILED!");
        return;
      }
      
      Serial.println("CAN initialized at 50 kbps");
      Serial.println("=== CAN Bus Ready ===\n");
      
      // Subscribe to MQTT commands (only if MQTT is enabled)
#if !(defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED)
      if (mqtt) {
          // Subscribe to MQTT commands
          subscribe("ventilation_level_0");
          subscribe("ventilation_level_1");
          subscribe("ventilation_level_2");
          subscribe("ventilation_level_3");
          subscribe("boost_10_min");
          subscribe("boost_20_min");
          subscribe("boost_30_min");
          subscribe("boost_60_min");
          subscribe("boost_end");
          subscribe("auto");
          subscribe("manual");
          subscribe("bypass_activate_1h");
          subscribe("bypass_deactivate_1h");
          subscribe("bypass_auto");
          subscribe("ventilation_supply_only");
          subscribe("ventilation_supply_only_reset");
          subscribe("ventilation_extract_only");
          subscribe("ventilation_extract_only_reset");
          subscribe("temp_profile_normal");
          subscribe("temp_profile_cool");
          subscribe("temp_profile_warm");

          mqtt->subscribeTo(MQTT_PREFIX "/commands/" "ventilation_level", [this](char const * _1,uint8_t const * _2, int _3) {
            if (_3 < 1 || _2[0] < '0' || _2[0] > '3') {
              Serial.printf("MQTT: Invalid ventilation_level payload (len=%d)\n", _3);
              return false;
            }
            uint8_t requested_speed = _2[0] - '0';
            snprintf(otherBuf, sizeof(otherBuf), "ventilation_level_%d", requested_speed);
            Serial.print("Received: ");
            Serial.println(_1);
            Serial.println(otherBuf);

            // Dedup: ignore if speed matches CAN-confirmed MVHR speed (HA echo)
            unsigned long now = millis();
            bool is_echo = (requested_speed <= 3 &&
                            requested_speed == this->current_fan_speed &&
                            now - this->last_fan_speed_command_time < 2000);

            if (is_echo) {
              Serial.printf("    Echo ignored - MVHR already at speed %d (cmd %lu ms ago)\n",
                            requested_speed, now - this->last_fan_speed_command_time);
              return false;
            } else {
              Serial.printf("  Sending command to MVHR\n");

              this->last_fan_speed_command_time = now;
              bool ok = this->comfoMessage.sendCommand(otherBuf);
              if (ok && slow_data_step == 0) {
                slow_data_step = kSlowPdoCount; // Last entry in kSlowPdos[] = PDOID 65 (fan_speed)
                last_slow_data_step_time = now + 1500; // 1.5s + 0.5s = 2s delay
              }
              return ok;
            }
          });
          
          mqtt->subscribeTo(MQTT_PREFIX "/commands/" "set_mode", [this](char const * _1,uint8_t const * _2, int _3) {
            const char* cmd = parseSetMode(_2, _3);
            if (!cmd) {
              Serial.printf("MQTT: Invalid set_mode payload (len=%d)\n", _3);
              return false;
            }
            Serial.print("Received: ");
            Serial.println(_1);
            return this->comfoMessage.sendCommand(cmd);
          });

          mqtt->subscribeTo(MQTT_PREFIX "/commands/" "away_days", [this](char const * _1, uint8_t const * _2, int _3) {
            (void)_1;
            uint16_t days = 0;
            if (!parseAwayDays(_2, _3, days)) {
              Serial.printf("MQTT: Invalid away_days payload (len=%d)\n", _3);
              return false;
            }
            return this->comfoMessage.sendAwayDays(days);
          });

          mqtt->subscribeTo(MQTT_PREFIX "/commands/" "set_bypass_mode", [this](char const * _1, uint8_t const * _2, int _3) {
            (void)_1;
            const char* cmd = parseBypassMode(_2, _3);
            if (!cmd) {
              Serial.printf("MQTT: Invalid set_bypass_mode payload (len=%d)\n", _3);
              return false;
            }
            return this->comfoMessage.sendCommand(cmd);
          });

          mqtt->subscribeTo(MQTT_PREFIX "/commands/" "set_temp_profile", [this](char const * _1, uint8_t const * _2, int _3) {
            (void)_1;
            const char* cmd = parseTempProfile(_2, _3);
            if (!cmd) {
              Serial.printf("MQTT: Invalid set_temp_profile payload (len=%d)\n", _3);
              return false;
            }
            return this->comfoMessage.sendCommand(cmd);
          });

          mqtt->subscribeTo(MQTT_PREFIX "/commands/" "refresh", [this](char const * _1, uint8_t const * _2, int _3) {
            (void)_1; (void)_2; (void)_3;
            this->refreshSlowData();
            return true;
          });

          mqtt->subscribeTo(MQTT_PREFIX "/commands/" "restart", [](char const * _1, uint8_t const * _2, int _3) {
            (void)_1; (void)_2; (void)_3;
            Serial.println("MQTT: Restart command received -> rebooting");
            ESP.restart();
            return true;
          });
             Serial.println("MQTT subscriptions complete");

      } else {
        Serial.println(" MQTT disabled - skipping subscriptions");
      }
#endif
      
      // Slow-changing data will be requested non-blocking after 8 seconds
      // (handled by state machine in loop())
      Serial.println("ComfoAir: Slow-changing data will be requested ~8s after boot (non-blocking)");

    #endif
  }
  
  void ComfoAir::loop() {
    #if defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE
      // In remote client mode, do nothing - all data comes from MQTT
      return;
      
    #else
      // ========================================================================
      // NORMAL MODE - PROCESS CAN BUS MESSAGES
      // ========================================================================
      static bool first_message = true;
      static unsigned long last_can_rx_report = 0;
      static int can_rx_count = 0;
      
      // ✅ Request slow-changing data periodically (every 10 minutes)
      // Filter days, target temp, bypass status, and operating mode change very slowly
      static unsigned long last_slow_data_request = 0;
      static bool slow_data_request_initialized = false;
      
      // Initialize: schedule first slow data request ~8s after boot
      if (!slow_data_request_initialized) {
        last_slow_data_request = millis() - 600000 + 8000;  // Trigger in ~8s, then every 10 min
        slow_data_request_initialized = true;
      }

      // Non-blocking slow data requests: one request every 500ms via state machine
      // Last entry is PDOID 65 (fan_speed) for quick post-command poll
      {
        unsigned long now_ms = millis();
        if (slow_data_step > 0) {
          // State machine in progress — send next request after 500ms gap
          if (now_ms >= last_slow_data_step_time && (now_ms - last_slow_data_step_time >= 500)) {
            if (slow_data_step <= kSlowPdoCount) {
              comfoMessage.requestPDO(kSlowPdos[slow_data_step - 1]);
            }
            last_slow_data_step_time = now_ms;
            if (slow_data_step >= kSlowPdoCount) {
              slow_data_step = 0;  // Cycle complete
              last_slow_data_request = now_ms;
              Serial.println("ComfoAir: Slow data request cycle complete");
            } else {
              slow_data_step++;
            }
          }
        } else if (slow_data_request_initialized && now_ms - last_slow_data_request >= 600000) {  // 10 min
          // Time to start a new cycle
          Serial.println("ComfoAir: Starting slow data request cycle (non-blocking)...");
          comfoMessage.requestPDO(kSlowPdos[0]);
          last_slow_data_step_time = now_ms;
          slow_data_step = 2;
        }
      }
      
      CAN_FRAME incoming;
      while (CAN0.read(incoming)) {
        can_rx_count++;
        unsigned long now_rx = millis();
        last_can_rx_ms = now_rx;
#if !(defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED)
        if (mqtt && mqtt->isConnected() &&
            (!can_bus_online || now_rx - last_bus_heartbeat_ms >= 30000)) {
          can_bus_online = true;
          last_bus_heartbeat_ms = now_rx;
          mqtt->writeToTopic(MQTT_PREFIX "/bus", "online", true);
        }
#else
        can_bus_online = true;
#endif

        // Report CAN RX rate every 10 seconds
        if (millis() - last_can_rx_report >= 10000) {
          Serial.printf("[CAN] rx=%d in 10s (%.1f/sec)\n", can_rx_count, can_rx_count / 10.0);
          can_rx_count = 0;
          last_can_rx_report = millis();
        }
        
        this->canMessage = incoming;
        
        if (first_message) {
          Serial.println("\nFIRST CAN FRAME RECEIVED! ");
          first_message = false;
          can_ever_received = true;
        }
        
        printFrame2(&this->canMessage);
        
        // âœ… CRITICAL: Zero out the decoded message structure before decoding
        memset(&this->decodedMessage, 0, sizeof(DecodedMessage));
        
        if (this->comfoMessage.decode(&this->canMessage, &this->decodedMessage)) {
          // âœ… Make local copies IMMEDIATELY after decode to prevent corruption
          char decoded_name[40];
          char decoded_val[20];
          strncpy(decoded_name, this->decodedMessage.name, 39);
          decoded_name[39] = '\0';
          strncpy(decoded_val, this->decodedMessage.val, 19);
          decoded_val[19] = '\0';
          
          /*
          Serial.print("  â†’ ");
          Serial.print(decoded_name);
          Serial.print(" = ");
          Serial.println(decoded_val);
          */
          /* DEBUG: Print manager status and message details
          Serial.printf("  â†’ Manager status: sensorManager=%s, filterManager=%s, controlManager=%s\n",
                        sensorManager ? "LINKED" : "NULL",
                        filterManager ? "LINKED" : "NULL",
                        controlManager ? "LINKED" : "NULL");
          Serial.printf("  â†’ Message name: '%s' (length=%d)\n", 
                        this->decodedMessage.name, 
                        strlen(this->decodedMessage.name));
          */
          // **Check for device time response**
          if (strcmp(decoded_name, "device_time") == 0) {
            uint32_t device_seconds = strtoul(decoded_val, NULL, 10);
            Serial.printf(" Device time: %u seconds since 2000\n", device_seconds);
            handleDeviceTimeResponse(device_seconds);
          }
          
          /*DEBUG: Print manager status and message details 
          Serial.printf("  â†’ Manager status: sensorManager=%s, filterManager=%s, controlManager=%s\n",
                        sensorManager ? "LINKED" : "NULL",
                        filterManager ? "LINKED" : "NULL",
                        controlManager ? "LINKED" : "NULL");
          Serial.printf("  â†’ Message name: '%s' (length=%d)\n", 
                        decoded_name, 
                        strlen(decoded_name));
                        */
          
          // Publish to MQTT — only when value CHANGES (reduces broker load ~95%)
          // Uses fixed arrays (zero heap allocation) to avoid ESP32 malloc fragmentation
          // that was causing TWAI RX queue overflow and dropped CAN frames.
          // Heartbeat: reset count every 10s to force-republish ALL values.
#if !(defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED)
          if (mqtt) {
            unsigned long now_pub = millis();
            if (now_pub - lastHeartbeatTime >= HEARTBEAT_INTERVAL_MS) {
              lastHeartbeatTime = now_pub;
              lastPublishedCount = 0;  // Reset → forces republish of all values
            }

            // Linear scan of fixed array (tiny — ~20 entries max)
            bool found = false;
            bool changed = true;
            for (uint8_t i = 0; i < lastPublishedCount; i++) {
              if (strcmp(lastPublished[i].name, decoded_name) == 0) {
                found = true;
                if (strcmp(lastPublished[i].value, decoded_val) == 0) {
                  changed = false;  // Same value — skip publish
                } else {
                  strncpy(lastPublished[i].value, decoded_val, sizeof(lastPublished[i].value) - 1);
                  lastPublished[i].value[sizeof(lastPublished[i].value) - 1] = '\0';
                }
                break;
              }
            }
            if (!found && lastPublishedCount < MAX_PUBLISHED_TOPICS) {
              strncpy(lastPublished[lastPublishedCount].name, decoded_name, sizeof(lastPublished[0].name) - 1);
              lastPublished[lastPublishedCount].name[sizeof(lastPublished[0].name) - 1] = '\0';
              strncpy(lastPublished[lastPublishedCount].value, decoded_val, sizeof(lastPublished[0].value) - 1);
              lastPublished[lastPublishedCount].value[sizeof(lastPublished[0].value) - 1] = '\0';
              lastPublishedCount++;
            }

            if (changed) {
              snprintf(mqttTopicMsgBuf, sizeof(mqttTopicMsgBuf), "%s/%s", MQTT_PREFIX, decoded_name);
              snprintf(mqttTopicValBuf, sizeof(mqttTopicValBuf), "%s", decoded_val);
              bool retain = (strcmp(decoded_name, "fan_speed") == 0 ||
                             strcmp(decoded_name, "extract_air_temp") == 0 ||
                             strcmp(decoded_name, "outdoor_air_temp") == 0 ||
                             strcmp(decoded_name, "extract_air_humidity") == 0 ||
                             strcmp(decoded_name, "outdoor_air_humidity") == 0 ||
                             strcmp(decoded_name, "temp_profile") == 0 ||
                             strcmp(decoded_name, "remaining_days_filter_replacement") == 0 ||
                             strcmp(decoded_name, "error_overheating") == 0 ||
                             strcmp(decoded_name, "alarm_filter") == 0);
              mqtt->writeToTopic(mqttTopicMsgBuf, mqttTopicValBuf, retain);
            }
          }
#endif
          // âœ… DEBUG: Check routing logic
         // Serial.println("  â†’ Checking sensor data routing...");
          
          // Always track current_fan_speed for MQTT echo deduplication (even in HEADLESS_BRIDGE)
          if (strcmp(decoded_name, "fan_speed") == 0) {
            current_fan_speed = atoi(decoded_val);
            telemetry.fan_speed = current_fan_speed;
            telemetry.has_fan_speed = true;
          } else if (strcmp(decoded_name, "extract_air_temp") == 0) {
            telemetry.extract_temp = (float)atof(decoded_val);
            telemetry.has_extract_temp = true;
          } else if (strcmp(decoded_name, "outdoor_air_temp") == 0) {
            telemetry.outdoor_temp = (float)atof(decoded_val);
            telemetry.has_outdoor_temp = true;
          } else if (strcmp(decoded_name, "supply_air_temp") == 0 || strcmp(decoded_name, "post_heater_temp_after") == 0) {
            telemetry.supply_temp = (float)atof(decoded_val);
            telemetry.has_supply_temp = true;
          } else if (strcmp(decoded_name, "exhaust_air_temp") == 0) {
            telemetry.exhaust_temp = (float)atof(decoded_val);
            telemetry.has_exhaust_temp = true;
          } else if (strcmp(decoded_name, "extract_air_humidity") == 0) {
            telemetry.extract_hum = (float)atof(decoded_val);
            telemetry.has_extract_hum = true;
          } else if (strcmp(decoded_name, "outdoor_air_humidity") == 0) {
            telemetry.outdoor_hum = (float)atof(decoded_val);
            telemetry.has_outdoor_hum = true;
          } else if (strcmp(decoded_name, "supply_air_humidity") == 0) {
            telemetry.supply_hum = (float)atof(decoded_val);
            telemetry.has_supply_hum = true;
          } else if (strcmp(decoded_name, "exhaust_air_humidity") == 0) {
            telemetry.exhaust_hum = (float)atof(decoded_val);
            telemetry.has_exhaust_hum = true;
          } else if (strcmp(decoded_name, "supply_fan_flow") == 0) {
            telemetry.supply_flow = atoi(decoded_val);
            telemetry.has_supply_flow = true;
          } else if (strcmp(decoded_name, "exhaust_fan_flow") == 0) {
            telemetry.exhaust_flow = atoi(decoded_val);
            telemetry.has_exhaust_flow = true;
          } else if (strcmp(decoded_name, "power_consumption_current") == 0) {
            telemetry.power_w = atoi(decoded_val);
            telemetry.has_power_w = true;
          } else if (strcmp(decoded_name, "target_temp") == 0) {
            telemetry.target_temp = (float)atof(decoded_val);
            telemetry.has_target_temp = true;
          } else if (strcmp(decoded_name, "operating_mode") == 0) {
            snprintf(telemetry.operating_mode, sizeof(telemetry.operating_mode), "%s", decoded_val);
          } else if (strcmp(decoded_name, "bypass_activation_mode") == 0) {
            snprintf(telemetry.bypass_mode, sizeof(telemetry.bypass_mode), "%s", decoded_val);
          } else if (strcmp(decoded_name, "temp_profile") == 0) {
            snprintf(telemetry.temp_profile, sizeof(telemetry.temp_profile), "%s", decoded_val);
          } else if (strcmp(decoded_name, "bypass_state") == 0) {
            telemetry.bypass_state = atoi(decoded_val);
            telemetry.has_bypass = true;
          } else if (strcmp(decoded_name, "remaining_days_filter_replacement") == 0) {
            telemetry.filter_days = atoi(decoded_val);
            telemetry.has_filter = true;
          } else {
            // Update alerts bitmask for /status web dashboard
            bool is_active = (strcmp(decoded_val, "ACTIVE") == 0 ||
                              strcmp(decoded_val, "REPLACE") == 0 ||
                              strcmp(decoded_val, "WARNING") == 0);
            int bit = -1;
            if (strcmp(decoded_name, "error_overheating") == 0) bit = 0;
            else if (strcmp(decoded_name, "error_temp_sensor_p_oda") == 0) bit = 1;
            else if (strcmp(decoded_name, "error_preheat_location") == 0) bit = 2;
            else if (strcmp(decoded_name, "error_ext_pressure_eha") == 0) bit = 3;
            else if (strcmp(decoded_name, "error_ext_pressure_sup") == 0) bit = 4;
            else if (strcmp(decoded_name, "error_tempcontrol_p_oda") == 0) bit = 5;
            else if (strcmp(decoded_name, "error_tempcontrol_sup") == 0) bit = 6;
            else if (strcmp(decoded_name, "alarm_filter") == 0) bit = 7;
            else if (strcmp(decoded_name, "warning_system") == 0) bit = 8;
            if (bit >= 0) {
              if (is_active) telemetry.alerts_mask |= (1u << bit);
              else telemetry.alerts_mask &= ~(1u << bit);
            }
          }

          // Recompute extract-side heat recovery efficiency when temps change
          if (telemetry.has_extract_temp && telemetry.has_outdoor_temp && telemetry.has_exhaust_temp &&
              (strcmp(decoded_name, "extract_air_temp") == 0 ||
               strcmp(decoded_name, "outdoor_air_temp") == 0 ||
               strcmp(decoded_name, "exhaust_air_temp") == 0)) {
            float eta = 0.0f;
            if (computeHeatRecoveryEfficiency(telemetry.extract_temp, telemetry.outdoor_temp, telemetry.exhaust_temp, eta)) {
              telemetry.heat_recovery_eff = eta;
              telemetry.has_efficiency = true;
#if !(defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED)
              if (mqtt && mqtt->isConnected()) {
                char etaBuf[16];
                snprintf(etaBuf, sizeof(etaBuf), "%.1f", eta);
                mqtt->writeToTopic(MQTT_PREFIX "/heat_recovery_efficiency", etaBuf, false);
              }
#endif
            }
          }

#if defined(MATTER_ENABLED) && MATTER_ENABLED
          if (matterBridge) {
            matterBridge->onCanValue(decoded_name, decoded_val);
          }
#endif
#if defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED
          if (zigbeeBridge) {
            zigbeeBridge->onCanValue(decoded_name, decoded_val);
          }
#endif

#ifndef HEADLESS_BRIDGE
          // Route sensor data
          if (sensorManager) {
            if (strcmp(decoded_name, "extract_air_temp") == 0) {
              Serial.println(" MATCH: extract_air_temp - calling updateInsideTemp()");
              sensorManager->updateInsideTemp(atof(decoded_val));
            }
            else if (strcmp(decoded_name, "outdoor_air_temp") == 0) {
              Serial.println("  MATCH: outdoor_air_temp - calling updateOutsideTemp()");
              sensorManager->updateOutsideTemp(atof(decoded_val));
            }
            else if (strcmp(decoded_name, "extract_air_humidity") == 0) {
              Serial.println("  MATCH: extract_air_humidity - calling updateInsideHumidity()");
              sensorManager->updateInsideHumidity(atof(decoded_val));
            }
            else if (strcmp(decoded_name, "outdoor_air_humidity") == 0) {
              Serial.println("  MATCH: outdoor_air_humidity - calling updateOutsideHumidity()");
              sensorManager->updateOutsideHumidity(atof(decoded_val));
            }
            else {
              sensorManager->updateBulkMetric(decoded_name, decoded_val);
            }
          } else {
            // Serial.println("  sensorManager is NULL!"); // Note: sensorManager is NULL in bridge mode (headless) - this is expected
          }
          
          // Route filter data
          if (filterManager) {
            if (strcmp(decoded_name, "remaining_days_filter_replacement") == 0) {
              Serial.println("  MATCH: remaining_days_filter_replacement - calling updateFilterDays()");
              filterManager->updateFilterDays(atoi(decoded_val));
            }
          }
          
          // Route control feedback
          if (controlManager) {
            if (strcmp(decoded_name, "fan_speed") == 0) {
              Serial.println("  MATCH: fan_speed - calling updateFanSpeedFromCAN()");
              
              // âœ… FIXED: Track current fan speed for deduplication
              current_fan_speed = atoi(decoded_val);
              
              controlManager->updateFanSpeedFromCAN(current_fan_speed);
            }
            else if (strcmp(decoded_name, "temp_profile") == 0) {
              Serial.println(" MATCH: temp_profile - calling updateTempProfileFromCAN()");
              uint8_t profile = 0;
              if (strcmp(decoded_val, "cold") == 0) profile = 1;
              else if (strcmp(decoded_val, "warm") == 0) profile = 2;
              controlManager->updateTempProfileFromCAN(profile);
            }
            else if (strcmp(decoded_name, "operating_mode") == 0) {
              bool is_auto = (strcmp(decoded_val, "auto") == 0);
              controlManager->updateOperatingModeFromCAN(is_auto);
            }
            else if (strcmp(decoded_name, "bypass_state") == 0) {
              controlManager->updateBypassStateFromCAN(atoi(decoded_val));
            }
            else if (strcmp(decoded_name, "bypass_activation_mode") == 0) {
              controlManager->updateBypassModeFromCAN(decoded_val);
            }
            else if (strcmp(decoded_name, "away_indicator") == 0) {
              controlManager->updateAwayFromCAN(strcmp(decoded_val, "true") == 0);
            }
          }
          
          // ============================================================================
          // â† NEW: Route error/alarm messages
          // ============================================================================
          if (errorManager) {
            // Determine if error is active based on value string
            bool error_value = (strcmp(decoded_val, "ACTIVE") == 0 || 
                              strcmp(decoded_val, "REPLACE") == 0 ||
                              strcmp(decoded_val, "WARNING") == 0);
            
            if (strcmp(decoded_name, "error_overheating") == 0) {
              errorManager->updateErrorOverheating(error_value);
            }
            else if (strcmp(decoded_name, "error_temp_sensor_p_oda") == 0) {
              errorManager->updateErrorTempSensorPODA(error_value);
            }
            else if (strcmp(decoded_name, "error_preheat_location") == 0) {
              errorManager->updateErrorPreheatLocation(error_value);
            }
            else if (strcmp(decoded_name, "error_ext_pressure_eha") == 0) {
              errorManager->updateErrorExtPressureEHA(error_value);
            }
            else if (strcmp(decoded_name, "error_ext_pressure_sup") == 0) {
              errorManager->updateErrorExtPressureSUP(error_value);
            }
            else if (strcmp(decoded_name, "error_tempcontrol_p_oda") == 0) {
              errorManager->updateErrorTempControlPODA(error_value);
            }
            else if (strcmp(decoded_name, "error_tempcontrol_sup") == 0) {
              errorManager->updateErrorTempControlSUP(error_value);
            }
            else if (strcmp(decoded_name, "alarm_filter") == 0) {
              errorManager->updateAlarmFilter(error_value);
            }
            else if (strcmp(decoded_name, "warning_system") == 0) {
              errorManager->updateWarningSystem(error_value);
            }
          }
#endif // !HEADLESS_BRIDGE
          // ============================================================================
        }
      }

#if !(defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED)
      // Mark CAN bus offline in HA if no frame received for 60 seconds
      if (can_bus_online && mqtt && mqtt->isConnected() &&
          (millis() - last_can_rx_ms > 60000)) {
        can_bus_online = false;
        mqtt->writeToTopic(MQTT_PREFIX "/bus", "offline", true);
      }

      // Publish diagnostic RSSI, uptime, and CAN counters every 60 seconds
      static unsigned long last_diag_pub = 0;
      if (mqtt && mqtt->isConnected() && (millis() - last_diag_pub >= 60000)) {
        last_diag_pub = millis();
        char diagBuf[16];
        snprintf(diagBuf, sizeof(diagBuf), "%d", (int)WiFi.RSSI());
        mqtt->writeToTopic(MQTT_PREFIX "/wifi_rssi", diagBuf, false);
        snprintf(diagBuf, sizeof(diagBuf), "%lu", millis() / 1000UL);
        mqtt->writeToTopic(MQTT_PREFIX "/uptime", diagBuf, false);
        snprintf(diagBuf, sizeof(diagBuf), "%lu", (unsigned long)CAN0.getRxTotal());
        mqtt->writeToTopic(MQTT_PREFIX "/can_rx_total", diagBuf, false);
        snprintf(diagBuf, sizeof(diagBuf), "%lu", (unsigned long)CAN0.getBusOffCount());
        mqtt->writeToTopic(MQTT_PREFIX "/can_bus_off_count", diagBuf, false);
      }
#else
      if (can_bus_online && (millis() - last_can_rx_ms > 60000)) {
        can_bus_online = false;
      }
#endif
    #endif
  }

  uint32_t ComfoAir::getCanRxTotal() const {
#if !defined(REMOTE_CLIENT_MODE) || !REMOTE_CLIENT_MODE
    return CAN0.getRxTotal();
#else
    return 0;
#endif
  }

  uint32_t ComfoAir::getCanRxDropped() const {
#if !defined(REMOTE_CLIENT_MODE) || !REMOTE_CLIENT_MODE
    return CAN0.getRxDropped();
#else
    return 0;
#endif
  }

  uint32_t ComfoAir::getCanBusOffCount() const {
#if !defined(REMOTE_CLIENT_MODE) || !REMOTE_CLIENT_MODE
    return CAN0.getBusOffCount();
#else
    return 0;
#endif
  }
}