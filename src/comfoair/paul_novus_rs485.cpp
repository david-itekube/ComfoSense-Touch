#if defined(USE_PAUL_NOVUS_RS485) && USE_PAUL_NOVUS_RS485

#include "paul_novus_rs485.h"
#include "paul_novus_protocol.h"
#include "../board_config.h"
#include "../config/validation.h"
#include "../mqtt/mqtt.h"
#include "../secrets_loader.h"
#include "../serial_logger.h"
#undef Serial
#define Serial LogSerial

#include <HardwareSerial.h>
#include <string.h>

extern comfoair::MQTT *mqtt;

namespace comfoair {

static HardwareSerial NovusSerial(1);

PaulNovusRS485::PaulNovusRS485()
  : buf_len(0),
    frames_rx(0),
    bytes_rx(0),
    bus_online(false),
    last_valid_frame_ms(0),
    last_bus_heartbeat_ms(0) {}

void PaulNovusRS485::setup() {
  if (RS485_DERE_GPIO >= 0) {
    pinMode(RS485_DERE_GPIO, OUTPUT);
    digitalWrite(RS485_DERE_GPIO, LOW); // Strictly RX-only (never drive the bus)
  }

  NovusSerial.begin(RS485_BAUD, SERIAL_8N1, RS485_RX_GPIO, RS485_TX_GPIO);
  Serial.println("\n=== Paul Novus 300 RS485 Read-Only Bridge ===");
  Serial.printf("RS485: RX=GPIO%d, TX=GPIO%d (unused), DE/RE=%d, baud=%d 8N1\n",
                RS485_RX_GPIO, RS485_TX_GPIO, RS485_DERE_GPIO, RS485_BAUD);
  Serial.println("RS485: Passive decoding enabled (lbaey/ha-paul-novus protocol).");
}

void PaulNovusRS485::consumeBytes(size_t count) {
  if (count >= buf_len) {
    buf_len = 0;
    return;
  }
  memmove(buf, buf + count, buf_len - count);
  buf_len -= count;
}

void PaulNovusRS485::publishDecoded(const uint8_t* frame, size_t len) {
  NovusDecoded d;
  if (!novusDecodeFrame(frame, len, d)) {
    // Log unknown 0x85 frames to assist debugging/reverse engineering
    if (len >= 7 && frame[2] == NOVUS_CMD_GET_SET) {
      char line[256];
      int pos = snprintf(line, sizeof(line), "[RS485] sub=0x%02X len=%u:", frame[6], (unsigned)len);
      for (size_t i = 0; i < len && pos < (int)sizeof(line) - 4; i++) {
        pos += snprintf(line + pos, sizeof(line) - pos, " %02X", frame[i]);
      }
      Serial.println(line);
    }
    return;
  }

  char val[24];
  switch (d.type) {
    case NOVUS_FRAME_TEMPS:
      telemetry.supply_temp = d.supply_temp;
      telemetry.has_supply_temp = true;
      telemetry.outdoor_temp = d.outdoor_temp;
      telemetry.has_outdoor_temp = true;
      telemetry.extract_temp = d.extract_temp;
      telemetry.has_extract_temp = true;
      telemetry.exhaust_temp = d.exhaust_temp;
      telemetry.has_exhaust_temp = true;
      {
        float eta = 0.0f;
        if (computeHeatRecoveryEfficiency(d.extract_temp, d.outdoor_temp, d.exhaust_temp, eta)) {
          telemetry.heat_recovery_eff = eta;
          telemetry.has_efficiency = true;
        }
      }
      Serial.printf("[RS485] TEMPS sup=%.1f out=%.1f ext=%.1f exh=%.1f C\n",
                    d.supply_temp, d.outdoor_temp, d.extract_temp, d.exhaust_temp);
      if (mqtt && mqtt->isConnected()) {
        snprintf(val, sizeof(val), "%.1f", d.supply_temp);
        mqtt->writeToTopic(MQTT_PREFIX "/supply_air_temp", val, false);
        snprintf(val, sizeof(val), "%.1f", d.outdoor_temp);
        mqtt->writeToTopic(MQTT_PREFIX "/outdoor_air_temp", val, true);
        snprintf(val, sizeof(val), "%.1f", d.extract_temp);
        mqtt->writeToTopic(MQTT_PREFIX "/extract_air_temp", val, true);
        snprintf(val, sizeof(val), "%.1f", d.exhaust_temp);
        mqtt->writeToTopic(MQTT_PREFIX "/exhaust_air_temp", val, false);
        if (telemetry.has_efficiency) {
          snprintf(val, sizeof(val), "%.1f", telemetry.heat_recovery_eff);
          mqtt->writeToTopic(MQTT_PREFIX "/heat_recovery_efficiency", val, false);
        }
      }
      break;

    case NOVUS_FRAME_BYPASS:
      telemetry.bypass_state = d.bypass_open ? 100 : 0;
      telemetry.has_bypass = true;
      Serial.printf("[RS485] BYPASS %s\n", d.bypass_open ? "OPEN" : "CLOSED");
      if (mqtt && mqtt->isConnected()) {
        mqtt->writeToTopic(MQTT_PREFIX "/bypass_state", d.bypass_open ? "100" : "0", true);
      }
      break;

    case NOVUS_FRAME_LEVEL:
      telemetry.fan_speed = d.level;
      telemetry.has_fan_speed = true;
      Serial.printf("[RS485] LEVEL %u\n", (unsigned)d.level);
      if (mqtt && mqtt->isConnected()) {
        snprintf(val, sizeof(val), "%u", (unsigned)d.level);
        mqtt->writeToTopic(MQTT_PREFIX "/fan_speed", val, true);
      }
      break;

    case NOVUS_FRAME_HOURS:
      Serial.printf("[RS485] HOURS total=%.1f fan=%.1f\n", d.service_hours, d.fan_runtime_hours);
      if (mqtt && mqtt->isConnected()) {
        snprintf(val, sizeof(val), "%.1f", d.service_hours);
        mqtt->writeToTopic(MQTT_PREFIX "/service_hours_total", val, false);
        if (d.has_fan_runtime) {
          snprintf(val, sizeof(val), "%.1f", d.fan_runtime_hours);
          mqtt->writeToTopic(MQTT_PREFIX "/fan_runtime_hours", val, false);
        }
      }
      break;

    case NOVUS_FRAME_FILTER:
      telemetry.filter_days = d.filter_days;
      telemetry.has_filter = true;
      Serial.printf("[RS485] FILTER remaining=%d d\n", d.filter_days);
      if (mqtt && mqtt->isConnected()) {
        snprintf(val, sizeof(val), "%d", d.filter_days);
        mqtt->writeToTopic(MQTT_PREFIX "/remaining_days_filter_replacement", val, true);
      }
      break;

    default:
      break;
  }
}

void PaulNovusRS485::processBuffer() {
  while (buf_len >= 6) {
    size_t pl = novusPayloadLen(buf[3]);
    size_t total = 6 + pl;
    if (!novusIsValidCmd(buf[2]) || total < 6 || total > 128) {
      consumeBytes(1); // Resync 1 byte
      continue;
    }
    if (buf_len < total) {
      break; // Wait for remaining bytes
    }
    if (novusCrcOk(buf, total)) {
      frames_rx++;
      unsigned long now = millis();
      last_valid_frame_ms = now;
      if (mqtt && mqtt->isConnected() &&
          (!bus_online || now - last_bus_heartbeat_ms >= 30000)) {
        bus_online = true;
        last_bus_heartbeat_ms = now;
        mqtt->writeToTopic(MQTT_PREFIX "/bus", "online", true);
      }
      publishDecoded(buf, total);
      consumeBytes(total);
    } else {
      consumeBytes(1); // Bad CRC -> resync 1 byte
    }
  }
}

void PaulNovusRS485::loop() {
  while (NovusSerial.available() > 0) {
    int b = NovusSerial.read();
    if (b < 0) break;
    bytes_rx++;
    if (buf_len >= STREAM_BUF_SIZE) {
      // Keep most recent half to avoid getting stuck on noise
      consumeBytes(STREAM_BUF_SIZE / 2);
    }
    buf[buf_len++] = (uint8_t)b;
  }

  if (buf_len >= 6) {
    processBuffer();
  }

  // Mark bus offline if no CRC-valid frame arrived for 60 seconds
  if (bus_online && mqtt && mqtt->isConnected() &&
      (millis() - last_valid_frame_ms > 60000)) {
    bus_online = false;
    mqtt->writeToTopic(MQTT_PREFIX "/bus", "offline", true);
  }
}

} // namespace comfoair

#endif // USE_PAUL_NOVUS_RS485
