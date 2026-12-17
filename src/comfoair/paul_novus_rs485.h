#ifndef PAUL_NOVUS_RS485_H
#define PAUL_NOVUS_RS485_H

#include <Arduino.h>
#include <stdint.h>
#include "comfoair.h"

namespace comfoair {

// Read-only passive RS485 bridge for Zehnder Paul Novus F300 / 300 (9600 bps, 8N1).
// Never transmits on the bus (DE/RE forced LOW when configured).
// Decodes frames per lbaey/ha-paul-novus (CRC-16 CCITT) and publishes telemetry to MQTT.
class PaulNovusRS485 {
public:
  PaulNovusRS485();
  void setup();
  void loop();

  uint32_t getFramesRx() const { return frames_rx; }
  uint32_t getBytesRx() const { return bytes_rx; }
  bool isBusOnline() const { return bus_online; }
  const ComfoTelemetry& getTelemetry() const { return telemetry; }

private:
  static const size_t STREAM_BUF_SIZE = 256;

  uint8_t buf[STREAM_BUF_SIZE];
  size_t buf_len;
  uint32_t frames_rx;
  uint32_t bytes_rx;
  bool bus_online;
  unsigned long last_valid_frame_ms;
  unsigned long last_bus_heartbeat_ms;
  ComfoTelemetry telemetry;

  void consumeBytes(size_t count);
  void processBuffer();
  void publishDecoded(const uint8_t* frame, size_t len);
};

} // namespace comfoair

#endif // PAUL_NOVUS_RS485_H
