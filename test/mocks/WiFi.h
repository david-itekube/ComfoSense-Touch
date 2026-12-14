#ifndef MOCK_WIFI_H
#define MOCK_WIFI_H

#include <stdint.h>
#include <stdio.h>
#include <string>

class IPAddress {
  uint8_t octets[4];
public:
  IPAddress(uint8_t a = 0, uint8_t b = 0, uint8_t c = 0, uint8_t d = 0) {
    octets[0] = a; octets[1] = b; octets[2] = c; octets[3] = d;
  }
  bool operator!=(const IPAddress& other) const {
    return octets[0] != other.octets[0] || octets[1] != other.octets[1] ||
           octets[2] != other.octets[2] || octets[3] != other.octets[3];
  }
  std::string toString() const {
    char buf[20];
    snprintf(buf, sizeof(buf), "%u.%u.%u.%u", octets[0], octets[1], octets[2], octets[3]);
    return std::string(buf);
  }
};

class MockWiFiClass {
public:
  void macAddress(uint8_t* mac) {
    mac[0] = 0xAA; mac[1] = 0xBB; mac[2] = 0xCC;
    mac[3] = 0x01; mac[4] = 0x02; mac[5] = 0x03;
  }
  IPAddress localIP() { return IPAddress(192, 168, 1, 50); }
};

static MockWiFiClass WiFi;

#endif // MOCK_WIFI_H
