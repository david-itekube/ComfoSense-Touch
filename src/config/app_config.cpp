#include "app_config.h"
#include "../secrets_loader.h"
#include <Preferences.h>
#include <string.h>

#ifndef CAN_TX_GPIO
#define CAN_TX_GPIO 2
#endif
#ifndef CAN_RX_GPIO
#define CAN_RX_GPIO 1
#endif
#ifndef CAN_LISTEN_ONLY
#define CAN_LISTEN_ONLY false
#endif

namespace comfoair {

static AppConfig g_cfg = {
  MQTT_HOST,
  MQTT_PORT,
  MQTT_USER,
  MQTT_PASS,
  CAN_TX_GPIO,
  CAN_RX_GPIO,
  CAN_LISTEN_ONLY,
  true
};
static bool g_cfg_loaded = false;

AppConfig& getAppConfig() {
  if (!g_cfg_loaded) {
    loadAppConfig();
  }
  return g_cfg;
}

void loadAppConfig() {
  g_cfg_loaded = true;
  Preferences prefs;
  if (!prefs.begin("comfoair", true)) {
    return;
  }
  String host = prefs.getString("mqtt_host", MQTT_HOST);
  String user = prefs.getString("mqtt_user", MQTT_USER);
  String pass = prefs.getString("mqtt_pass", MQTT_PASS);
  strncpy(g_cfg.mqtt_host, host.c_str(), sizeof(g_cfg.mqtt_host) - 1);
  g_cfg.mqtt_host[sizeof(g_cfg.mqtt_host) - 1] = '\0';
  strncpy(g_cfg.mqtt_user, user.c_str(), sizeof(g_cfg.mqtt_user) - 1);
  g_cfg.mqtt_user[sizeof(g_cfg.mqtt_user) - 1] = '\0';
  strncpy(g_cfg.mqtt_pass, pass.c_str(), sizeof(g_cfg.mqtt_pass) - 1);
  g_cfg.mqtt_pass[sizeof(g_cfg.mqtt_pass) - 1] = '\0';

  g_cfg.mqtt_port   = prefs.getUShort("mqtt_port", MQTT_PORT);
  g_cfg.can_tx_gpio = prefs.getChar("can_tx", CAN_TX_GPIO);
  g_cfg.can_rx_gpio = prefs.getChar("can_rx", CAN_RX_GPIO);
  g_cfg.can_listen_only = prefs.getBool("can_listen", CAN_LISTEN_ONLY);
  g_cfg.led_enabled = prefs.getBool("led_en", true);
  prefs.end();
}

void saveAppConfig() {
  Preferences prefs;
  if (!prefs.begin("comfoair", false)) {
    return;
  }
  prefs.putString("mqtt_host", g_cfg.mqtt_host);
  prefs.putUShort("mqtt_port", g_cfg.mqtt_port);
  prefs.putString("mqtt_user", g_cfg.mqtt_user);
  prefs.putString("mqtt_pass", g_cfg.mqtt_pass);
  prefs.putChar("can_tx", g_cfg.can_tx_gpio);
  prefs.putChar("can_rx", g_cfg.can_rx_gpio);
  prefs.putBool("can_listen", g_cfg.can_listen_only);
  prefs.putBool("led_en", g_cfg.led_enabled);
  prefs.end();
}

} // namespace comfoair
