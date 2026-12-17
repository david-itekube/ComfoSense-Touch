#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>

namespace comfoair {

struct AppConfig {
  char mqtt_host[64];
  uint16_t mqtt_port;
  char mqtt_user[32];
  char mqtt_pass[64];
  int8_t can_tx_gpio;
  int8_t can_rx_gpio;
  bool can_listen_only;
  bool led_enabled;
};

AppConfig& getAppConfig();
void loadAppConfig();
void saveAppConfig();

} // namespace comfoair

#endif // APP_CONFIG_H
