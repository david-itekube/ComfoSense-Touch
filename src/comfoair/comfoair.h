#ifndef COMFOAIRClass_H
#define COMFOAIRClass_H
#include "message.h"

// Forward declarations
namespace comfoair {
  class SensorDataManager;
  class FilterDataManager;
  class ControlManager;
  class TimeManager;
  class ErrorDataManager;  // ← NEW
#if defined(MATTER_ENABLED) && MATTER_ENABLED
  class MatterBridge;
#endif
#if defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED
  class ZigbeeBridge;
#endif
}

namespace comfoair {
  struct ComfoTelemetry {
    bool has_extract_temp = false;
    bool has_outdoor_temp = false;
    bool has_supply_temp = false;
    bool has_exhaust_temp = false;
    bool has_extract_hum = false;
    bool has_outdoor_hum = false;
    bool has_supply_hum = false;
    bool has_exhaust_hum = false;
    bool has_supply_flow = false;
    bool has_exhaust_flow = false;
    bool has_power_w = false;
    bool has_target_temp = false;
    bool has_fan_speed = false;
    bool has_bypass = false;
    bool has_filter = false;
    bool has_efficiency = false;
    float extract_temp = 0.0f;
    float outdoor_temp = 0.0f;
    float supply_temp = 0.0f;
    float exhaust_temp = 0.0f;
    float extract_hum = 0.0f;
    float outdoor_hum = 0.0f;
    float supply_hum = 0.0f;
    float exhaust_hum = 0.0f;
    int supply_flow = 0;
    int exhaust_flow = 0;
    int power_w = 0;
    float target_temp = 0.0f;
    int fan_speed = 0;
    int bypass_state = 0;
    int filter_days = 0;
    float heat_recovery_eff = 0.0f;
    char operating_mode[12] = "--";
    char bypass_mode[16] = "--";
    char temp_profile[12] = "--";
    uint16_t alerts_mask = 0; // bitmask of active VMC errors/alarms
  };

  class ComfoAir {
    public:
      ComfoAir();
      void setup();
      void loop();
      void setSensorDataManager(SensorDataManager* manager);
      void setFilterDataManager(FilterDataManager* manager);
      void setControlManager(ControlManager* manager);
      void setTimeManager(TimeManager* manager);
      void setErrorDataManager(ErrorDataManager* manager);  // ← NEW
#if defined(MATTER_ENABLED) && MATTER_ENABLED
      void setMatterBridge(MatterBridge* bridge);
#endif
#if defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED
      void setZigbeeBridge(ZigbeeBridge* bridge);
#endif
      
      // Send CAN command
      bool sendCommand(const char* command);
      bool sendAwayDays(uint16_t days);
      
      // Time synchronization methods
      void requestDeviceTime();
      void setDeviceTime(uint32_t device_seconds);
      
      // Data request methods (RTR)
      void requestFilterDays();        // PDOID 192 - Filter days remaining
      void requestTargetTemp();        // PDOID 212 - Target temperature
      void requestBypassStatus();      // PDOID 66  - Bypass activation mode
      void requestOperatingMode();     // PDOID 49  - Operating mode
      void requestTempProfile();       // PDOID 67  - Temperature profile
      void requestFanSpeed();          // PDOID 65  - Fan speed level
      void refreshSlowData();          // Trigger non-blocking refresh of all slow PDOs
      bool hasReceivedCAN() const { return can_ever_received; }
      bool isCanOnline() const { return can_bus_online; }
      const ComfoTelemetry& getTelemetry() const { return telemetry; }
      uint32_t getCanRxTotal() const;
      uint32_t getCanRxDropped() const;
      uint32_t getCanBusOffCount() const;
      
    private:
      CAN_FRAME canMessage;
      ComfoMessage comfoMessage;
      DecodedMessage decodedMessage;
      ComfoTelemetry telemetry;
      SensorDataManager* sensorManager;
      FilterDataManager* filterManager;
      ControlManager* controlManager;
      TimeManager* timeManager;
      ErrorDataManager* errorManager;  // ← NEW
#if defined(MATTER_ENABLED) && MATTER_ENABLED
      MatterBridge* matterBridge = nullptr;
#endif
#if defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED
      ZigbeeBridge* zigbeeBridge = nullptr;
#endif
      
      // Echo detection: ignore MQTT commands matching CAN-confirmed speed
      unsigned long last_fan_speed_command_time;  // When we last sent a speed command
      uint8_t current_fan_speed;  // CAN-confirmed MVHR speed (used for echo detection)
      
      // Handle device time response
      void handleDeviceTimeResponse(uint32_t device_seconds);

      // Non-blocking slow data request state machine
      uint8_t slow_data_step = 0;
      unsigned long last_slow_data_step_time = 0;
      bool can_ever_received = false;
      bool can_bus_online = false;
      unsigned long last_can_rx_ms = 0;
      unsigned long last_bus_heartbeat_ms = 0;
  };
}

#endif