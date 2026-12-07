#include "message.h"
#include "twai_wrapper.h"
#include "CanAddress.h"
#include "commands.h"

#ifdef NATIVE_TEST
#include <serial_logger.h>
#else
#include "../serial_logger.h"
#define Serial LogSerial 
#endif

#define min(a,b) ((a) < (b) ? (a): (b))
#define DEBUG true
void printFrame(CAN_FRAME *message)
{/*
    Serial.print(message->id, HEX);
    Serial.print(" ");
    for (byte i = 0; i < message->length; i++) {
        if(message->data.byte[i] < 16) Serial.print("0");
        Serial.print(message->data.byte[i], HEX);
        Serial.print(" ");
    }
    Serial.println();*/
}
#ifdef DEBUG
uint8_t hextob(char ch)
{
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    return 0;
}
#endif
namespace comfoair {
  void ComfoMessage::test(const char * test, const char * name, const char * expectedValue) {
    #if defined(DEBUG) && !defined(NATIVE_TEST)
    Serial.print("Testing: ");
    Serial.print(test);
    Serial.print(" - ");
    Serial.print(name);
    Serial.print(" - ");
    Serial.println(expectedValue);

    CAN_FRAME frame{};
    frame.extended = true;
    frame.rtr = 0;
    frame.id = 0;    
    for (uint8_t i=0; i< 8; i++) { 
      frame.id <<=4; 
      frame.id += hextob(test[i]); 
    } 
    frame.length = hextob(test[8]); 
    for (uint8_t i=0; i<frame.length; i++) { 
      frame.data.uint8[i] = (hextob(test[i*2+9]) << 4) + hextob(test[i*2+10]); 
    } 
    DecodedMessage decodeddd;  
    this->decode(&frame, &decodeddd); 
    if (strcmp(decodeddd.name, name) != 0) {
      Serial.print("[ERR] Received Name: ");
      Serial.println(decodeddd.name);
    }
    if (strcmp(expectedValue, decodeddd.val) != 0) {
      Serial.print("[ERR] Received Value: ");
      Serial.println(decodeddd.val);
    }
    #endif
  }
  ComfoMessage::ComfoMessage() {
    this->sequence = 0;
    #if defined(DEBUG) && !defined(NATIVE_TEST) 
    this->test("00040041107", "away_indicator", "true");
    this->test("00040041101", "away_indicator", "false");
    this->test("00104041102", "fan_speed", "2");
    this->test("00104041100", "fan_speed", "0");
    this->test("001D4041113", "exhaust_fan_duty", "19");
    this->test("001D4041126", "exhaust_fan_duty", "38");
    this->test("001D8041110", "supply_fan_duty", "16");
    this->test("001DC0412C400", "exhaust_fan_flow", "196");
    this->test("001DC04128200", "exhaust_fan_flow", "130");
    this->test("001E00412C800", "supply_fan_flow", "200");
    this->test("001E00412C900", "supply_fan_flow", "201");
    this->test("001E40412ED07", "exhaust_fan_speed", "2029");
    this->test("001E804127F07", "supply_fan_speed", "1919");
    this->test("0020004123200", "power_consumption_current", "50");
    this->test("0020004123200", "power_consumption_current", "50");
    this->test("0035404126E03", "ah_actual", "8.78");
    this->test("0035404126F03", "ah_actual", "8.79");
    this->test("0035804125401", "ah_ytd", "340");
    this->test("0035804125301", "ah_ytd", "339");
    this->test("0035C04124415", "ah_total", "5444");
    this->test("003500412DB00", "target_temp", "21.9");
    this->test("004480412D100", "extract_air_temp", "20.9");
    this->test("0044C04123700", "exhaust_air_temp", "5.5");
    this->test("0045004120900", "outdoor_air_temp", "0.9");
    this->test("004500412FFFF", "outdoor_air_temp", "-0.1");
    this->test("004500412FFA1", "outdoor_air_temp", "-9.5");
    this->test("004500412FEB3", "outdoor_air_temp", "-33.3");
    this->test("004580412C700", "post_heater_temp_before", "19.9");
    this->test("0048804112D", "extract_air_humidity", "45");
    this->test("00488041129", "extract_air_humidity", "41");
    this->test("0048C04115F", "exhaust_air_humidity", "95");
    this->test("0048C04115E", "exhaust_air_humidity", "94");
    this->test("00490041146", "outdoor_air_humidity", "70");
    this->test("00490041143", "outdoor_air_humidity", "67");
    this->test("00490041145", "outdoor_air_humidity", "69");
    this->test("0049804111B", "supply_air_humidity", "27");
    this->test("003740412C700", "post_heater_temp_after", "19.9");
    #endif
  }

  bool ComfoMessage::sendCommand(char const * command) {
    // FIXED: Use stack-allocated vector (no heap allocation/leak)
    #define CMDIF(name) if (strcmp(command, #name) == 0) { \
                          std::vector<uint8_t> cmd( CMD_ ## name ); \
                          return this->send(cmd.size(), cmd.data()); \
                        } else
    CMDIF(ventilation_level_0)
    CMDIF(ventilation_level_1)
    CMDIF(ventilation_level_2)
    CMDIF(ventilation_level_3)
    CMDIF(boost_10_min)
    CMDIF(boost_20_min)
    CMDIF(boost_30_min)
    CMDIF(boost_60_min)
    CMDIF(boost_end)
    // "auto" must clear BOTH manual overrides: the fan-speed schedule
    // (subunit 01 01, set by ventilation_level_X -> "limited_manual") and the
    // operating-mode schedule (subunit 08 01, set by "manual" -> "unlimited_manual").
    // Deleting an inactive schedule property is a harmless no-op, so sending both
    // returns to auto regardless of how manual was entered. See issue #13.
    if (strcmp(command, "auto") == 0) {
      std::vector<uint8_t> speedReset CMD_auto_speed_reset;  // clear fan-speed override (01 01)
      bool ok1 = this->send(speedReset.size(), speedReset.data());
      std::vector<uint8_t> modeReset CMD_auto;               // clear operating-mode override (08 01)
      bool ok2 = this->send(modeReset.size(), modeReset.data());
      return ok1 && ok2;
    } else
    CMDIF(manual)
    CMDIF(bypass_activate_1h)
    CMDIF(bypass_deactivate_1h)
    CMDIF(bypass_auto)
    CMDIF(ventilation_supply_only)
    CMDIF(ventilation_supply_only_reset)
    CMDIF(ventilation_extract_only)
    CMDIF(ventilation_extract_only_reset)
    CMDIF(temp_profile_normal)
    CMDIF(temp_profile_cool)
    CMDIF(temp_profile_warm)
    return false;
  }

  bool ComfoMessage::sendAwayDays(uint16_t days) {
    if (days == 0) {
      uint8_t cmd[] = { 0x85, 0x15, 0x01, 0x0B };
      return this->send(sizeof(cmd), cmd);
    }
    uint32_t sec = (uint32_t)days * 86400UL;
    uint8_t cmd[] = {
      0x84, 0x15, 0x01, 0x0B,
      0x00, 0x00, 0x00, 0x00,
      (uint8_t)(sec & 0xFF),
      (uint8_t)((sec >> 8) & 0xFF),
      (uint8_t)((sec >> 16) & 0xFF),
      (uint8_t)((sec >> 24) & 0xFF),
      0x01
    };
    return this->send(sizeof(cmd), cmd);
  }

  bool ComfoMessage::decode(CAN_FRAME *frame, DecodedMessage *message) {
    // Clear the message structure to prevent garbage data
    memset(message, 0, sizeof(DecodedMessage));
    
    // ====================================================================
    // SPECIAL CASE: Time response (CAN ID 0x10040001)
    // ====================================================================
    // Tested and confirmed: 2025-10-26
    // Time response comes on a special CAN ID, not via PDOID
    // Format: 4 bytes, little-endian, seconds since 2000-01-01
    // ====================================================================
    if (frame->id == 0x10040001) {
      if (frame->length >= 4) {
        uint8_t *vals = &frame->data.uint8[0];
        uint32_t device_seconds = vals[0] | (vals[1] << 8) | (vals[2] << 16) | (vals[3] << 24);
        
        snprintf(message->val, sizeof(message->val), "%u", device_seconds);
        strncpy(message->name, "device_time", 39);
        message->name[39] = '\0';
        
        Serial.printf("ComfoMessage: Time response decoded: %u seconds\n", device_seconds);
        return true;
      }
    }
    // ====================================================================
    
    uint16_t PDOID = (frame->id & 0x01fff000) >> 14;
    uint8_t *vals = &frame->data.uint8[0];
    #define uint16 (vals[0] + (vals[1]<<8))
    #define int16 (vals[1] < 0x80 ? (vals[0] + (vals[1] << 8)) : - ((vals[0] ^ 0xFF) + ((vals[1] ^ 0xFF) << 8) + 1))
    #define uint32 (uint16 + ((vals[2] + (vals[3]<<8))<<16))
    #define LAZYSWITCH(id, min_len, key, format, transformation) case id: \
                                                  if (frame->length < (min_len)) return false; \
                                                  snprintf(message->val, sizeof(message->val), format, transformation); \
                                                  strncpy(message->name, key, 39); \
                                                  message->name[39] = '\0'; \
                                                  return true;

// For documentation on PDOID's see: https://github.com/michaelarnauts/comfoconnect/blob/master/PROTOCOL-PDO.md
    switch (PDOID) {
     LAZYSWITCH(1, 4, "device_time", "%u", uint32)  // Device time in seconds since 2000-01-01
      LAZYSWITCH(16, 1, "away_indicator", "%s", vals[0] == 0x07 ? "true" : "false")
      //LAZYSWITCH(49, "operating_mode", "%s", vals[0] == 1 ? "limited_manual": (vals[0] == 0xff ? "auto": "unlimited_manual"))  // 01 = limited_manual, FF = auto, 05 = unlimited_manual
      // PDOID 49: Operating Mode
      // Filter out empty RTR ACK frames (length=0)
      case 49: {
        if (frame->length < 1) {
          return false;  // Ignore empty RTR ACK
        }
        const char* mode_str;
        if (vals[0] == 1) {
          mode_str = "limited_manual";
        } else if (vals[0] == 0xff) {
          mode_str = "auto";
        } else {
          mode_str = "unlimited_manual";
        }
        snprintf(message->val, sizeof(message->val), "%s", mode_str);
        strncpy(message->name, "operating_mode", 39);
        message->name[39] = '\0';
        return true;
      }
      LAZYSWITCH(65, 1, "fan_speed", "%d", vals[0])
      //LAZYSWITCH(66, "bypass_activation_mode", "%s", vals[0] == 0 ? "auto": (vals[0] == 1 ? "activated": "deactivated")) // 0 auto, 1 activated, 2 deactivated
      // PDOID 66: Bypass Activation Mode
      // Filter out empty RTR ACK frames (length=0)
      case 66: {
        if (frame->length < 1) {
          return false;  // Ignore empty RTR ACK
        }
        const char* mode_str;
        if (vals[0] == 0) {
          mode_str = "auto";
        } else if (vals[0] == 1) {
          mode_str = "activated";
        } else {
          mode_str = "deactivated";
        }
        snprintf(message->val, sizeof(message->val), "%s", mode_str);
        strncpy(message->name, "bypass_activation_mode", 39);
        message->name[39] = '\0';
        return true;
      }
      LAZYSWITCH(67, 1, "temp_profile", "%s", vals[0] == 0 ? "auto": (vals[0] == 1 ? "cold": "warm")) // 0 auto, 1 cold, 2 warm
      LAZYSWITCH(81, 4, "next_fan_change", "%d", uint32)
      LAZYSWITCH(82, 4, "next_bypass_change", "%d", uint32)

      // Fans
      LAZYSWITCH(117, 1, "exhaust_fan_duty", "%d", vals[0]) // %
      LAZYSWITCH(118, 1, "supply_fan_duty", "%d", vals[0]) // %
      LAZYSWITCH(119, 2, "exhaust_fan_flow", "%d", uint16) // m3/h
      LAZYSWITCH(120, 2, "supply_fan_flow", "%d", uint16) // m3/h
      LAZYSWITCH(121, 2, "exhaust_fan_speed", "%d", uint16) // rpm
      LAZYSWITCH(122, 2, "supply_fan_speed", "%d", uint16) // rpm

      // Power
      LAZYSWITCH(128, 2, "power_consumption_current", "%d", uint16) 
      LAZYSWITCH(129, 2, "power_consumption_ytd", "%d", uint16)  // kWh
      LAZYSWITCH(130, 2, "power_consumption_since_start", "%d", uint16)  // kWh

   
     // PDOID 192: Filter Days Remaining
      // Filter out empty RTR ACK frames (length=0)
      case 192: {
        if (frame->length < 2) {
          return false;  // Ignore empty RTR ACK
        }
        uint16_t raw_value = vals[0] + (vals[1] << 8);
        snprintf(message->val, 15, "%d", raw_value);
        strncpy(message->name, "remaining_days_filter_replacement", 39);
        message->name[39] = '\0';
        return true;
      }
      
      
      // Avoided heating section
      LAZYSWITCH(213, 2, "ah_actual", "%.2f", uint16/ 100.0)  // watts
      LAZYSWITCH(214, 2, "ah_ytd", "%d", uint16)  // kWh
      LAZYSWITCH(215, 2, "ah_total", "%d", uint16)  // kWh
      // AVoided cooling section
      LAZYSWITCH(216, 2, "ac_actual", "%.2f", uint16/ 100.0)  // watts
      LAZYSWITCH(217, 2, "ac_ytd", "%d", uint16)  // wh
      LAZYSWITCH(218, 2, "ac_total", "%d", uint16)  // wh   
      
      //LAZYSWITCH(227, "bypass_state", "%d", vals[0])  // %
      // PDOID 227: Bypass State (open percentage)
      // Filter out empty RTR ACK frames (length=0)
      case 227: {
        if (frame->length < 1) {
          return false;  // Ignore empty RTR ACK
        }
        snprintf(message->val, 15, "%d", vals[0]);
        strncpy(message->name, "bypass_state", 39);
        message->name[39] = '\0';
        return true;
      }
      
      // temps
      LAZYSWITCH(209, 2, "rmot", "%.1f", int16/ 10.0)  // C
      //LAZYSWITCH(212, "target_temp", "%.1f", uint16/ 10.0)  // C

      
      // PDOID 212: Target Temperature
      // Filter out empty RTR ACK frames (length=0)
      case 212: {
        if (frame->length < 2) {
          return false;  // Ignore empty RTR ACK
        }
        uint16_t raw_value = vals[0] + (vals[1] << 8);
        float temp_c = raw_value / 10.0f;
        snprintf(message->val, 15, "%.1f", temp_c);
        strncpy(message->name, "target_temp", 39);
        message->name[39] = '\0';
        return true;
      }
      


      LAZYSWITCH(220, 2, "pre_heater_temp_before", "%.1f", int16/10.0) // C
      LAZYSWITCH(221, 2, "post_heater_temp_after", "%.1f", int16/10.0)  // C
      LAZYSWITCH(274, 2, "extract_air_temp", "%.1f", int16 /10.0)  // C
      LAZYSWITCH(275, 2, "exhaust_air_temp", "%.1f", int16 /10.0)  // C
      LAZYSWITCH(276, 2, "outdoor_air_temp", "%.1f", int16 /10.0)  // C
      LAZYSWITCH(277, 2, "pre_heater_temp_after", "%.1f", int16 /10.0)  // C
      LAZYSWITCH(278, 2, "post_heater_temp_before", "%.1f", int16 /10.0)  // C
      // Humidity
      LAZYSWITCH(290, 1, "extract_air_humidity", "%d", vals[0])  // %
      LAZYSWITCH(291, 1, "exhaust_air_humidity", "%d", vals[0])  // %   
      LAZYSWITCH(292, 1, "outdoor_air_humidity", "%d", vals[0])  // %   
      LAZYSWITCH(293, 1, "pre_heater_humidity_after", "%d", vals[0]) // %
      LAZYSWITCH(294, 1, "supply_air_humidity", "%d", vals[0])  // %   
      
      // ==============================================================================
      // ERROR/ALARM MESSAGES
      // Based on: https://github.com/michaelarnauts/aiocomfoconnect PROTOCOL-RMI.md
      // ==============================================================================
      
      // Status indicators (may show problems)
      LAZYSWITCH(37, 1, "current_rmot", "%d", vals[0])  // Current RMOT (may indicate errors)
      LAZYSWITCH(56, 1, "frost_protection_unbalance", "%d", vals[0])  // Frost protection status
      
      // CRITICAL ERRORS
      LAZYSWITCH(321, 1, "error_overheating", "%s", vals[0] ? "ACTIVE" : "clear")  
      // DANGER! OVERHEATING! Two or more sensors detecting incorrect temperature. Ventilation stopped.
      
      // TEMPERATURE SENSOR ERRORS
      LAZYSWITCH(322, 1, "error_temp_sensor_p_oda", "%s", vals[0] ? "ACTIVE" : "clear")  
      // Pre-conditioned outdoor air temperature sensor detecting incorrect temperature
      
      // PRE-HEATER ERRORS
      LAZYSWITCH(323, 1, "error_preheat_location", "%s", vals[0] ? "ACTIVE" : "clear")  
      // Pre-heater present but not in correct position (right/left)
      
      // PRESSURE ERRORS
      LAZYSWITCH(324, 1, "error_ext_pressure_eha", "%s", vals[0] ? "ACTIVE" : "clear")  
      // Exhaust air pressure too high. Check outlets, ducts, filters for pollution/obstructions. Check valve settings.
      
      LAZYSWITCH(325, 1, "error_ext_pressure_sup", "%s", vals[0] ? "ACTIVE" : "clear")  
      // Supply air pressure too high. Check outlets, ducts, filters for pollution/obstructions. Check valve settings.
      
      // TEMPERATURE CONTROL ERRORS
      LAZYSWITCH(326, 1, "error_tempcontrol_p_oda", "%s", vals[0] ? "ACTIVE" : "clear")  
      // Failed to reach required temperature too often for outdoor air after pre-heater
      
      LAZYSWITCH(327, 1, "error_tempcontrol_sup", "%s", vals[0] ? "ACTIVE" : "clear")  
      // Failed to reach required temperature too often for supply air. Modulating bypass may have malfunction.
      
      // MAINTENANCE ALARMS
      LAZYSWITCH(328, 1, "alarm_filter", "%s", vals[0] ? "REPLACE" : "ok")  
      // Filter replacement alarm
      
      // GENERAL WARNINGS
      LAZYSWITCH(329, 1, "warning_system", "%s", vals[0] ? "WARNING" : "ok")  
      // General system warning
      
      // ==============================================================================
      
      default: 
        return false;
    }
  }
  
  bool ComfoMessage::send(std::vector<uint8_t> *buf) {
    return this->send(buf->size(), buf->data());
  }

  bool ComfoMessage::send(uint8_t length, uint8_t *buf) {
    this->sequence++;
    this->sequence = this->sequence & 0x3;
    CAN_FRAME frame{};
    frame.extended = true;
    frame.rtr = false;
    if (length > 8) {
      CanAddress addr = CanAddress(0x11, 0x1, 0, 1, 0, 1, this->sequence);
      uint8_t dataGrams = length / 7;
      if (dataGrams * 7 == length)  {
        dataGrams--;
      }

      for (uint8_t i = 0; i < dataGrams; i++) {
        memset(frame.data.byte, 0, 8);
        frame.data.uint8[0] = i;
        frame.length = min((i*7)+7, length) - i*7 + 1;
        frame.id = addr.canID();
        memcpy(&frame.data.uint8[1], &buf[i * 7], frame.length - 1);
        CAN0.sendFrame(frame);
        printFrame(&frame);
      }

      // Send last packet
      memset(frame.data.uint8, 0, 8);
      frame.data.uint8[0] = dataGrams | 0x80;
      frame.length = length - dataGrams * 7 + 1;
      frame.id = addr.canID();
      memcpy(&frame.data.uint8[1], &buf[dataGrams * 7], length - dataGrams * 7);
      CAN0.sendFrame(frame);
      printFrame(&frame);

    } else {
      CanAddress addr = CanAddress(0x11, 0x1, 0, 0, 0, 1, this->sequence);
      frame.id = addr.canID();
      frame.length = length;
      memcpy(frame.data.uint8, buf, length);
      CAN0.sendFrame(frame);
      printFrame(&frame);
    }
    return true;
  }

  bool ComfoMessage::requestRTR(uint32_t canId, const char* label) {
    Serial.printf("ComfoMessage: Requesting %s (RTR to 0x%08lX)\n", label, (unsigned long)canId);
    CAN_FRAME rtr_message{};
    rtr_message.id = canId;
    rtr_message.extended = true;
    rtr_message.rtr = true;
    rtr_message.length = 0;

    bool success = CAN0.sendFrame(rtr_message);
    if (!success) {
      Serial.printf("ComfoMessage: %s request failed (no CAN ACK)\n", label);
    }
    return success;
  }

  bool ComfoMessage::requestTime() {
    return requestRTR(0x10080028, "device time");
  }

  bool ComfoMessage::requestFilterDays() {
    return requestRTR(0x00300041, "filter days (PDOID 192)");
  }

  bool ComfoMessage::requestTargetTemp() {
    return requestRTR(0x00350041, "target temp (PDOID 212)");
  }

  bool ComfoMessage::requestBypassStatus() {
    return requestRTR(0x00108041, "bypass status (PDOID 66)");
  }

  bool ComfoMessage::requestOperatingMode() {
    return requestRTR(0x000C4041, "operating mode (PDOID 49)");
  }

  bool ComfoMessage::requestTempProfile() {
    return requestRTR(0x0010C041, "temp profile (PDOID 67)");
  }

  bool ComfoMessage::setTime(uint32_t secondsSince2000) {
    Serial.printf("ComfoMessage: Setting device time to %u seconds since 2000-01-01\n", secondsSince2000);

    CAN_FRAME frame{};
    frame.id = 0x10040001;
    frame.extended = true;
    frame.rtr = false;
    frame.length = 4;

    frame.data.uint8[0] = (secondsSince2000) & 0xFF;
    frame.data.uint8[1] = (secondsSince2000 >> 8) & 0xFF;
    frame.data.uint8[2] = (secondsSince2000 >> 16) & 0xFF;
    frame.data.uint8[3] = (secondsSince2000 >> 24) & 0xFF;

    bool success = CAN0.sendFrame(frame);
    if (success) {
      Serial.printf("ComfoMessage: Time set command sent to 0x10040001: [%02X %02X %02X %02X]\n",
                   frame.data.uint8[0], frame.data.uint8[1],
                   frame.data.uint8[2], frame.data.uint8[3]);
    } else {
      Serial.println("ComfoMessage: Failed to send time set command");
    }

    return success;
  }

  bool ComfoMessage::setTimeFromDateTime(uint16_t year, uint8_t month, uint8_t day,
                                         uint8_t hour, uint8_t minute, uint8_t second) {
    uint32_t seconds = dateTimeToSeconds(year, month, day, hour, minute, second);
    return setTime(seconds);
  }

  uint32_t ComfoMessage::dateTimeToSeconds(uint16_t year, uint8_t month, uint8_t day,
                                           uint8_t hour, uint8_t minute, uint8_t second) {
    // Calculate days since 2000-01-01
    uint32_t days = 0;
    
    // Add days for complete years
    for (uint16_t y = 2000; y < year; y++) {
      days += isLeapYear(y) ? 366 : 365;
    }
    
    // Add days for complete months in current year
    const uint8_t daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    for (uint8_t m = 1; m < month; m++) {
      days += daysInMonth[m - 1];
      if (m == 2 && isLeapYear(year)) {
        days++; // Add leap day
      }
    }
    
    // Add remaining days
    days += day - 1;  // day is 1-indexed
    
    // Convert to seconds
    uint32_t totalSeconds = days * 86400UL + hour * 3600UL + minute * 60UL + second;
    
    return totalSeconds;
  }

  bool ComfoMessage::isLeapYear(uint16_t year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
  }

}