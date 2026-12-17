#ifndef CONFIG_VALIDATION_H
#define CONFIG_VALIDATION_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

namespace comfoair {

inline bool parseAwayDays(const uint8_t* payload, int len, uint16_t& outDays) {
  if (!payload || len <= 0 || len >= 8) return false;
  char buf[8];
  memcpy(buf, payload, len);
  buf[len] = '\0';
  char* endptr = nullptr;
  long days = strtol(buf, &endptr, 10);
  if (endptr == buf || *endptr != '\0' || days < 0 || days > 365) return false;
  outDays = (uint16_t)days;
  return true;
}

inline const char* parseBypassMode(const uint8_t* payload, int len) {
  if (!payload) return nullptr;
  if (len == 4 && memcmp("auto", payload, 4) == 0) return "bypass_auto";
  if (len == 9 && memcmp("activated", payload, 9) == 0) return "bypass_activate_1h";
  if (len == 11 && memcmp("deactivated", payload, 11) == 0) return "bypass_deactivate_1h";
  return nullptr;
}

inline const char* parseTempProfile(const uint8_t* payload, int len) {
  if (!payload) return nullptr;
  if (len == 4 && memcmp("auto", payload, 4) == 0) return "temp_profile_normal";
  if (len == 4 && memcmp("cold", payload, 4) == 0) return "temp_profile_cool";
  if (len == 4 && memcmp("warm", payload, 4) == 0) return "temp_profile_warm";
  return nullptr;
}

inline const char* parseSetMode(const uint8_t* payload, int len) {
  if (!payload) return nullptr;
  if (len == 4 && memcmp("auto", payload, 4) == 0) return "auto";
  if (len == 6 && memcmp("manual", payload, 6) == 0) return "manual";
  return nullptr;
}

inline bool isValidConfigString(const char* s) {
  if (!s) return false;
  for (const char* p = s; *p; ++p) {
    unsigned char c = (unsigned char)*p;
    if (c < 0x20 || c == 0x7F || c == '"' || c == '\\') return false;
  }
  return true;
}

inline bool parseStrictInt(const char* s, int& outVal) {
  if (!s || *s == '\0') return false;
  char* endptr = nullptr;
  long v = strtol(s, &endptr, 10);
  if (endptr == s || *endptr != '\0' || v < -2147483647L || v > 2147483647L) return false;
  outVal = (int)v;
  return true;
}

inline bool isValidCanPins(int tx, int rx) {
  return tx >= 0 && tx <= 48 && rx >= 0 && rx <= 48 && tx != rx;
}

inline bool isValidPort(int port) {
  return port > 0 && port <= 65535;
}

// Extract-side heat recovery efficiency (%) clamped to 0..100.
// Requires |t_extract - t_outdoor| >= 2.0 C to avoid division noise.
inline bool computeHeatRecoveryEfficiency(float t_extract, float t_outdoor, float t_exhaust, float& outPct) {
  float denom = t_extract - t_outdoor;
  if (denom > -2.0f && denom < 2.0f) return false;
  float eta = ((t_extract - t_exhaust) / denom) * 100.0f;
  if (eta < 0.0f) eta = 0.0f;
  if (eta > 100.0f) eta = 100.0f;
  outPct = eta;
  return true;
}

} // namespace comfoair

#endif // CONFIG_VALIDATION_H
