#ifndef PAUL_NOVUS_PROTOCOL_H
#define PAUL_NOVUS_PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

namespace comfoair {

// Protocol constants from lbaey/ha-paul-novus (Paul Novus 300 / F300 RS485, 9600 bps)
static constexpr uint8_t NOVUS_CMD_GET_SET      = 0x85;
static constexpr uint8_t NOVUS_SUB_TEMPERATURES = 0x44;
static constexpr uint8_t NOVUS_SUB_BYPASS       = 0x1A;
static constexpr uint8_t NOVUS_SUB_LEVEL        = 0x28;
static constexpr uint8_t NOVUS_SUB_HOURS        = 0x26;
static constexpr uint8_t NOVUS_SUB_IDENT        = 0x00;
static constexpr uint8_t NOVUS_SUB_FILTER       = 0x09;
static constexpr uint8_t NOVUS_REG_FILTER       = 0x3E;

inline bool novusIsValidCmd(uint8_t cmd) {
  return cmd == 0x00 || cmd == 0x80 || cmd == 0x81 ||
         cmd == 0x84 || cmd == 0x85 || cmd == 0x86 || cmd == 0x87;
}

inline size_t novusPayloadLen(uint8_t len_byte) {
  return (len_byte >= 0x80) ? (size_t)(len_byte - 0x80) : (size_t)len_byte;
}

// CRC-16 CCITT matching lbaey/ha-paul-novus
inline uint16_t novusCrc16(const uint8_t* data, size_t len) {
  uint8_t msb = 0;
  uint8_t lsb = 0;
  for (size_t i = 0; i < len; i++) {
    uint8_t x = data[i] ^ msb;
    x ^= (uint8_t)(x >> 4);
    msb = (uint8_t)((lsb ^ (x >> 3) ^ (x << 4)) & 0xFF);
    lsb = (uint8_t)((x ^ (x << 5)) & 0xFF);
  }
  return (uint16_t)(((uint16_t)msb << 8) | lsb);
}

inline bool novusCrcOk(const uint8_t* frame, size_t len) {
  if (!frame || len < 6) return false;
  uint8_t msb = 0;
  uint8_t lsb = 0;
  auto feed = [&](uint8_t c) {
    uint8_t x = c ^ msb;
    x ^= (uint8_t)(x >> 4);
    msb = (uint8_t)((lsb ^ (x >> 3) ^ (x << 4)) & 0xFF);
    lsb = (uint8_t)((x ^ (x << 5)) & 0xFF);
  };
  for (size_t i = 0; i < 4; i++) feed(frame[i]);
  for (size_t i = 6; i < len; i++) feed(frame[i]);
  return frame[4] == lsb && frame[5] == msb;
}

// 4 bytes -> °C. Example: [130,0,246,0]=24.6 ; [130,0,246,255]=-1.0
inline float novusDecodeTemp(const uint8_t* b) {
  float t = (float)b[2] / 10.0f;
  int hi = (b[3] > 128) ? ((int)b[3] - 256) : (int)b[3];
  t += (float)hi * 25.6f;
  // Round to 0.1 C
  int tenth = (int)(t >= 0.0f ? (t * 10.0f + 0.5f) : (t * 10.0f - 0.5f));
  return (float)tenth / 10.0f;
}

// 5 bytes [min, hour, days_lo, days_hi, years] -> total hours (1 year = 365 days)
inline float novusDecodeDurationHours(const uint8_t* b) {
  uint32_t minute = b[0];
  uint32_t hour   = b[1];
  uint32_t days   = (uint32_t)b[2] | ((uint32_t)b[3] << 8);
  uint32_t years  = b[4];
  return (float)((years * 365UL + days) * 24UL + hour) + ((float)minute / 60.0f);
}

inline int novusDecodeDurationDays(const uint8_t* b) {
  uint32_t days  = (uint32_t)b[2] | ((uint32_t)b[3] << 8);
  uint32_t years = b[4];
  return (int)(years * 365UL + days);
}

enum NovusFrameType {
  NOVUS_FRAME_NONE = 0,
  NOVUS_FRAME_TEMPS,
  NOVUS_FRAME_BYPASS,
  NOVUS_FRAME_LEVEL,
  NOVUS_FRAME_HOURS,
  NOVUS_FRAME_FILTER,
  NOVUS_FRAME_UNKNOWN
};

struct NovusDecoded {
  NovusFrameType type = NOVUS_FRAME_NONE;
  float supply_temp = 0.0f;
  float outdoor_temp = 0.0f;
  float extract_temp = 0.0f;
  float exhaust_temp = 0.0f;
  bool bypass_open = false;
  uint8_t level = 0;
  float service_hours = 0.0f;
  bool has_fan_runtime = false;
  float fan_runtime_hours = 0.0f;
  int filter_days = 0;
};

inline bool novusDecodeFrame(const uint8_t* frame, size_t len, NovusDecoded& out) {
  out = NovusDecoded{};
  if (!frame || len < 7 || !novusCrcOk(frame, len)) return false;
  if (frame[2] != NOVUS_CMD_GET_SET) {
    out.type = NOVUS_FRAME_UNKNOWN;
    return false;
  }

  uint8_t sub = frame[6];
  if (sub == NOVUS_SUB_TEMPERATURES && len == 25) {
    out.type = NOVUS_FRAME_TEMPS;
    out.supply_temp  = novusDecodeTemp(&frame[9]);
    out.outdoor_temp = novusDecodeTemp(&frame[13]);
    out.extract_temp = novusDecodeTemp(&frame[17]);
    out.exhaust_temp = novusDecodeTemp(&frame[21]);
    return true;
  }
  if (sub == NOVUS_SUB_BYPASS && len >= 9) {
    out.type = NOVUS_FRAME_BYPASS;
    out.bypass_open = ((frame[8] >> 4) == 1);
    return true;
  }
  if (sub == NOVUS_SUB_LEVEL && len >= 9) {
    out.type = NOVUS_FRAME_LEVEL;
    out.level = frame[8];
    return true;
  }
  if (sub == NOVUS_SUB_HOURS && len >= 13) {
    out.type = NOVUS_FRAME_HOURS;
    out.service_hours = novusDecodeDurationHours(&frame[8]);
    if (len >= 13 && frame[len - 7] == 0x85 && frame[len - 6] == 0x00) {
      out.has_fan_runtime = true;
      out.fan_runtime_hours = novusDecodeDurationHours(&frame[len - 5]);
    }
    return true;
  }
  if (sub == NOVUS_SUB_FILTER && len >= 34) {
    for (size_t i = 24; i + 6 < len; i++) {
      if (frame[i] == NOVUS_REG_FILTER && frame[i + 1] == 0x00) {
        out.type = NOVUS_FRAME_FILTER;
        out.filter_days = novusDecodeDurationDays(&frame[i + 2]);
        return true;
      }
    }
  }
  out.type = NOVUS_FRAME_UNKNOWN;
  return false;
}

} // namespace comfoair

#endif // PAUL_NOVUS_PROTOCOL_H
