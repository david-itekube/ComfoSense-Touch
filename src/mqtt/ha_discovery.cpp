#include "ha_discovery.h"
#include "../secrets_loader.h"
#include "../version.h"
#include <Arduino.h>
#include <WiFi.h>
#include <stdio.h>
#include <string.h>

namespace comfoair {

namespace {

// Build stable node ID from prefix + last 3 bytes of MAC (e.g. "comfoair_a1b2c3")
void getNodeId(char* out, size_t len) {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  snprintf(out, len, "%s_%02x%02x%02x", MQTT_PREFIX, mac[3], mac[4], mac[5]);
}

void publishConfig(PubSubClient& client, const char* domain, const char* nodeId,
                   const char* objectId, const char* bodyJson, uint16_t& count) {
  char topic[128];
  char payload[1152];
  IPAddress ip = WiFi.localIP();
  char cuJson[64] = "";
  if (ip != IPAddress(0, 0, 0, 0)) {
    snprintf(cuJson, sizeof(cuJson), ",\"configuration_url\":\"http://%s/\"", ip.toString().c_str());
  }
  snprintf(topic, sizeof(topic), "homeassistant/%s/%s/%s/config", domain, nodeId, objectId);
#if defined(USE_PAUL_NOVUS_RS485) && USE_PAUL_NOVUS_RS485
#define HA_DEVICE_NAME  "Paul Novus 300 MVHR"
#define HA_DEVICE_MODEL "Paul Novus 300"
#else
#define HA_DEVICE_NAME  "ComfoAir Q MVHR"
#define HA_DEVICE_MODEL "ComfoAir Q"
#endif

  snprintf(payload, sizeof(payload),
           "{%s,"
           "\"unique_id\":\"%s_%s\","
           "\"availability_topic\":\"%s/status\","
           "\"payload_available\":\"online\","
           "\"payload_not_available\":\"offline\","
           "\"device\":{\"identifiers\":[\"%s\"],\"name\":\"" HA_DEVICE_NAME "\","
           "\"manufacturer\":\"Zehnder\",\"model\":\"" HA_DEVICE_MODEL "\","
           "\"sw_version\":\"" FIRMWARE_VERSION "\"%s}}",
           bodyJson, nodeId, objectId, MQTT_PREFIX, nodeId, cuJson);

  if (!client.publish(topic, payload, true)) {
    Serial.printf("HA Discovery: failed to publish %s (len=%u)\n", topic, (unsigned)strlen(payload));
  }
  count++;
  if (count % 4 == 0) {
    client.loop();
  }
}

void pubSensor(PubSubClient& client, const char* nodeId, const char* id, const char* name,
               const char* devClass, const char* unit, const char* stateClass,
               const char* icon, const char* category, uint16_t& count) {
  char body[384];
  int pos = snprintf(body, sizeof(body),
                     "\"name\":\"%s\",\"state_topic\":\"%s/%s\"",
                     name, MQTT_PREFIX, id);
  if (devClass && devClass[0])
    pos += snprintf(body + pos, sizeof(body) - pos, ",\"device_class\":\"%s\"", devClass);
  if (unit && unit[0])
    pos += snprintf(body + pos, sizeof(body) - pos, ",\"unit_of_measurement\":\"%s\"", unit);
  if (stateClass && stateClass[0])
    pos += snprintf(body + pos, sizeof(body) - pos, ",\"state_class\":\"%s\"", stateClass);
  if (icon && icon[0])
    pos += snprintf(body + pos, sizeof(body) - pos, ",\"icon\":\"%s\"", icon);
  if (category && category[0])
    pos += snprintf(body + pos, sizeof(body) - pos, ",\"entity_category\":\"%s\"", category);

  publishConfig(client, "sensor", nodeId, id, body, count);
}

void pubBinarySensor(PubSubClient& client, const char* nodeId, const char* id, const char* name,
                     const char* devClass, const char* plOn, const char* plOff,
                     const char* icon, const char* category, uint16_t& count) {
  char body[384];
  int pos = snprintf(body, sizeof(body),
                     "\"name\":\"%s\",\"state_topic\":\"%s/%s\","
                     "\"payload_on\":\"%s\",\"payload_off\":\"%s\"",
                     name, MQTT_PREFIX, id, plOn, plOff);
  if (devClass && devClass[0])
    pos += snprintf(body + pos, sizeof(body) - pos, ",\"device_class\":\"%s\"", devClass);
  if (icon && icon[0])
    pos += snprintf(body + pos, sizeof(body) - pos, ",\"icon\":\"%s\"", icon);
  if (category && category[0])
    pos += snprintf(body + pos, sizeof(body) - pos, ",\"entity_category\":\"%s\"", category);

  publishConfig(client, "binary_sensor", nodeId, id, body, count);
}

void pubButton(PubSubClient& client, const char* nodeId, const char* cmd,
               const char* name, const char* icon, uint16_t& count) {
  char body[256];
  snprintf(body, sizeof(body),
           "\"name\":\"%s\",\"command_topic\":\"%s/commands/%s\","
           "\"payload_press\":\"1\",\"icon\":\"%s\"",
           name, MQTT_PREFIX, cmd, icon);
  publishConfig(client, "button", nodeId, cmd, body, count);
}

void pubSelect(PubSubClient& client, const char* nodeId, const char* id, const char* name,
               const char* stateTopicSuffix, const char* cmdTopicSuffix,
               const char* optionsJson, const char* valTpl, const char* icon, uint16_t& count) {
  char body[448];
  int pos = snprintf(body, sizeof(body),
                     "\"name\":\"%s\",\"state_topic\":\"%s/%s\","
                     "\"command_topic\":\"%s/commands/%s\","
                     "\"options\":%s,\"icon\":\"%s\"",
                     name, MQTT_PREFIX, stateTopicSuffix, MQTT_PREFIX, cmdTopicSuffix,
                     optionsJson, icon);
  if (valTpl && valTpl[0])
    snprintf(body + pos, sizeof(body) - pos, ",\"value_template\":\"%s\"", valTpl);
  publishConfig(client, "select", nodeId, id, body, count);
}

} // namespace

void publishHADiscovery(PubSubClient& client) {
  char nodeId[48];
  getNodeId(nodeId, sizeof(nodeId));
  uint16_t count = 0;

  Serial.printf("HA Discovery: Publishing entities for node %s...\n", nodeId);

#if defined(USE_PAUL_NOVUS_RS485) && USE_PAUL_NOVUS_RS485
  // --- Paul Novus 300 (RS485 read-only) ---
  pubSensor(client, nodeId, "supply_air_temp",                   "Supply Air Temperature",   "temperature", "°C", "measurement", nullptr,          nullptr,      count);
  pubSensor(client, nodeId, "outdoor_air_temp",                  "Outdoor Air Temperature",  "temperature", "°C", "measurement", nullptr,          nullptr,      count);
  pubSensor(client, nodeId, "extract_air_temp",                  "Extract Air Temperature",  "temperature", "°C", "measurement", nullptr,          nullptr,      count);
  pubSensor(client, nodeId, "exhaust_air_temp",                  "Exhaust Air Temperature",  "temperature", "°C", "measurement", nullptr,          nullptr,      count);
  pubSensor(client, nodeId, "heat_recovery_efficiency",          "Heat Recovery Efficiency", nullptr,       "%",  "measurement", "mdi:heat-wave",  nullptr,      count);
  pubSensor(client, nodeId, "bypass_state",                      "Bypass Open",              nullptr,       "%",  "measurement", "mdi:valve",      nullptr,      count);
  pubSensor(client, nodeId, "fan_speed",                         "Fan Speed Level",          nullptr,       nullptr,"measurement","mdi:fan",       nullptr,      count);
  pubSensor(client, nodeId, "remaining_days_filter_replacement", "Filter Days Remaining",    nullptr,       "d",  nullptr,       "mdi:air-filter", "diagnostic", count);
  pubSensor(client, nodeId, "service_hours_total",               "Service Hours Total",      "duration",    "h",  "total_increasing", "mdi:clock-outline", "diagnostic", count);
  pubSensor(client, nodeId, "fan_runtime_hours",                 "Fan Runtime Hours",        "duration",    "h",  "total_increasing", "mdi:fan-clock",     "diagnostic", count);
  pubBinarySensor(client, nodeId, "bus",                         "RS485 Bus",                "connectivity","online", "offline", "mdi:bus",        "diagnostic", count);
#else
  // --- Temperatures ---
  pubSensor(client, nodeId, "extract_air_temp",        "Extract Air Temperature",     "temperature", "°C", "measurement", nullptr, nullptr, count);
  pubSensor(client, nodeId, "exhaust_air_temp",        "Exhaust Air Temperature",     "temperature", "°C", "measurement", nullptr, nullptr, count);
  pubSensor(client, nodeId, "outdoor_air_temp",        "Outdoor Air Temperature",     "temperature", "°C", "measurement", nullptr, nullptr, count);
  pubSensor(client, nodeId, "pre_heater_temp_before",  "Pre-Heater Temp Before",      "temperature", "°C", "measurement", nullptr, nullptr, count);
  pubSensor(client, nodeId, "pre_heater_temp_after",   "Pre-Heater Temp After",       "temperature", "°C", "measurement", nullptr, nullptr, count);
  pubSensor(client, nodeId, "post_heater_temp_before", "Post-Heater Temp Before",     "temperature", "°C", "measurement", nullptr, nullptr, count);
  pubSensor(client, nodeId, "post_heater_temp_after",  "Post-Heater Temp After",      "temperature", "°C", "measurement", nullptr, nullptr, count);
  pubSensor(client, nodeId, "target_temp",             "Target Temperature",          "temperature", "°C", "measurement", nullptr, nullptr, count);
  pubSensor(client, nodeId, "rmot",                    "Running Mean Outdoor Temp",   "temperature", "°C", "measurement", nullptr, nullptr, count);

  // --- Humidity ---
  pubSensor(client, nodeId, "extract_air_humidity",    "Extract Air Humidity",        "humidity", "%", "measurement", nullptr, nullptr, count);
  pubSensor(client, nodeId, "exhaust_air_humidity",    "Exhaust Air Humidity",        "humidity", "%", "measurement", nullptr, nullptr, count);
  pubSensor(client, nodeId, "outdoor_air_humidity",    "Outdoor Air Humidity",        "humidity", "%", "measurement", nullptr, nullptr, count);
  pubSensor(client, nodeId, "supply_air_humidity",     "Supply Air Humidity",         "humidity", "%", "measurement", nullptr, nullptr, count);
  pubSensor(client, nodeId, "pre_heater_humidity_after","Pre-Heater Humidity After",  "humidity", "%", "measurement", nullptr, nullptr, count);

  // --- Power & Energy ---
  pubSensor(client, nodeId, "power_consumption_current",     "Power Consumption",       "power",  "W",   "measurement",      nullptr, nullptr, count);
  pubSensor(client, nodeId, "power_consumption_ytd",         "Energy Consumption YTD",  "energy", "kWh", "total_increasing", nullptr, nullptr, count);
  pubSensor(client, nodeId, "power_consumption_since_start", "Energy Consumption Total","energy", "kWh", "total_increasing", nullptr, nullptr, count);
  pubSensor(client, nodeId, "ah_actual", "Avoided Heating Power", "power",  "W",   "measurement",      nullptr, nullptr, count);
  pubSensor(client, nodeId, "ah_ytd",    "Avoided Heating YTD",   "energy", "kWh", "total_increasing", nullptr, nullptr, count);
  pubSensor(client, nodeId, "ah_total",  "Avoided Heating Total", "energy", "kWh", "total_increasing", nullptr, nullptr, count);
  pubSensor(client, nodeId, "ac_actual", "Avoided Cooling Power", "power",  "W",   "measurement",      nullptr, nullptr, count);
  pubSensor(client, nodeId, "ac_ytd",    "Avoided Cooling YTD",   "energy", "Wh",  "total_increasing", nullptr, nullptr, count);
  pubSensor(client, nodeId, "ac_total",  "Avoided Cooling Total", "energy", "Wh",  "total_increasing", nullptr, nullptr, count);

  // --- Fans & Airflow ---
  pubSensor(client, nodeId, "exhaust_fan_speed", "Exhaust Fan Speed", nullptr, "rpm",  "measurement", "mdi:fan",           nullptr, count);
  pubSensor(client, nodeId, "supply_fan_speed",  "Supply Fan Speed",  nullptr, "rpm",  "measurement", "mdi:fan",           nullptr, count);
  pubSensor(client, nodeId, "exhaust_fan_duty",  "Exhaust Fan Duty",  nullptr, "%",    "measurement", "mdi:percent",       nullptr, count);
  pubSensor(client, nodeId, "supply_fan_duty",   "Supply Fan Duty",   nullptr, "%",    "measurement", "mdi:percent",       nullptr, count);
  pubSensor(client, nodeId, "exhaust_fan_flow",  "Exhaust Fan Flow",  nullptr, "m³/h", "measurement", "mdi:weather-windy", nullptr, count);
  pubSensor(client, nodeId, "supply_fan_flow",   "Supply Fan Flow",   nullptr, "m³/h", "measurement", "mdi:weather-windy", nullptr, count);
  pubSensor(client, nodeId, "fan_speed",         "Fan Speed Level",   nullptr, nullptr,"measurement", "mdi:fan",           nullptr, count);

  // --- Bypass, Filter, Timers, Status ---
  pubSensor(client, nodeId, "bypass_state",                      "Bypass Open",           nullptr, "%", "measurement", "mdi:valve",            nullptr,      count);
  pubSensor(client, nodeId, "remaining_days_filter_replacement", "Filter Days Remaining", nullptr, "d", nullptr,       "mdi:air-filter",       "diagnostic", count);
  pubSensor(client, nodeId, "next_fan_change",                   "Next Fan Change",       "duration", "s", nullptr,    "mdi:timer-outline",    "diagnostic", count);
  pubSensor(client, nodeId, "next_bypass_change",                "Next Bypass Change",    "duration", "s", nullptr,    "mdi:timer-outline",    "diagnostic", count);
  pubSensor(client, nodeId, "operating_mode",                    "Operating Mode",        nullptr, nullptr, nullptr,   "mdi:cog",              "diagnostic", count);
  pubSensor(client, nodeId, "bypass_activation_mode",            "Bypass Mode",           nullptr, nullptr, nullptr,   "mdi:valve",            "diagnostic", count);
  pubSensor(client, nodeId, "temp_profile",                      "Temperature Profile",   nullptr, nullptr, nullptr,   "mdi:thermometer-lines","diagnostic", count);

  // --- Binary Sensors (Bus, Away & Alarms/Errors) ---
  pubBinarySensor(client, nodeId, "bus",                     "CAN Bus",                      "connectivity", "online",  "offline", "mdi:bus",          "diagnostic", count);
  pubBinarySensor(client, nodeId, "away_indicator",          "Away Mode",                    nullptr,        "true",    "false",   "mdi:bag-suitcase", nullptr,      count);
  pubBinarySensor(client, nodeId, "alarm_filter",            "Filter Alarm",                 "problem", "REPLACE", "ok",    "mdi:air-filter",   "diagnostic", count);
  pubBinarySensor(client, nodeId, "warning_system",          "System Warning",               "problem", "WARNING", "ok",    nullptr,            "diagnostic", count);
  pubBinarySensor(client, nodeId, "error_overheating",       "Overheating Error",            "problem", "ACTIVE",  "clear", nullptr,            "diagnostic", count);
  pubBinarySensor(client, nodeId, "error_temp_sensor_p_oda", "Outdoor Temp Sensor Error",    "problem", "ACTIVE",  "clear", nullptr,            "diagnostic", count);
  pubBinarySensor(client, nodeId, "error_preheat_location",  "Pre-Heater Location Error",    "problem", "ACTIVE",  "clear", nullptr,            "diagnostic", count);
  pubBinarySensor(client, nodeId, "error_ext_pressure_eha",  "Exhaust Pressure Error",       "problem", "ACTIVE",  "clear", nullptr,            "diagnostic", count);
  pubBinarySensor(client, nodeId, "error_ext_pressure_sup",  "Supply Pressure Error",        "problem", "ACTIVE",  "clear", nullptr,            "diagnostic", count);
  pubBinarySensor(client, nodeId, "error_tempcontrol_p_oda", "Pre-Heater Temp Control Error","problem", "ACTIVE",  "clear", nullptr,            "diagnostic", count);
  pubBinarySensor(client, nodeId, "error_tempcontrol_sup",   "Supply Temp Control Error",    "problem", "ACTIVE",  "clear", nullptr,            "diagnostic", count);

  // --- Fan Entity ---
  {
    char body[640];
    snprintf(body, sizeof(body),
             "\"name\":\"Ventilation\","
             "\"state_topic\":\"%s/fan_speed\","
             "\"value_template\":\"{{ 'OFF' if value == '0' else 'ON' }}\","
             "\"command_topic\":\"%s/commands/ventilation_level\","
             "\"payload_on\":\"2\",\"payload_off\":\"0\","
             "\"percentage_state_topic\":\"%s/fan_speed\","
             "\"percentage_value_template\":\"{{ value | int }}\","
             "\"percentage_command_topic\":\"%s/commands/ventilation_level\","
             "\"speed_range_min\":1,\"speed_range_max\":3,"
             "\"preset_modes\":[\"auto\",\"manual\"],"
             "\"preset_mode_state_topic\":\"%s/operating_mode\","
             "\"preset_mode_value_template\":\"{{ 'auto' if value == 'auto' else 'manual' }}\","
             "\"preset_mode_command_topic\":\"%s/commands/set_mode\"",
             MQTT_PREFIX, MQTT_PREFIX, MQTT_PREFIX, MQTT_PREFIX, MQTT_PREFIX, MQTT_PREFIX);
    publishConfig(client, "fan", nodeId, "mvhr", body, count);
  }

  // --- Select Controls ---
  pubSelect(client, nodeId, "fan_speed_select",      "Fan Speed",           "fan_speed",              "ventilation_level", "[\"0\",\"1\",\"2\",\"3\"]",              nullptr,                                             "mdi:fan",               count);
  pubSelect(client, nodeId, "operating_mode_select", "Operating Mode",      "operating_mode",         "set_mode",          "[\"auto\",\"manual\"]",                  "{{ 'auto' if value == 'auto' else 'manual' }}",     "mdi:cog",               count);
  pubSelect(client, nodeId, "bypass_mode_select",    "Bypass Mode",         "bypass_activation_mode", "set_bypass_mode",   "[\"auto\",\"activated\",\"deactivated\"]",nullptr,                                            "mdi:valve",             count);
  pubSelect(client, nodeId, "temp_profile_select",   "Temperature Profile", "temp_profile",           "set_temp_profile",  "[\"auto\",\"cold\",\"warm\"]",           nullptr,                                             "mdi:thermometer-lines", count);

  // --- Number Control (Away Days) ---
  {
    char body[256];
    snprintf(body, sizeof(body),
             "\"name\":\"Away Days\","
             "\"command_topic\":\"%s/commands/away_days\","
             "\"min\":0,\"max\":30,\"step\":1,\"unit_of_measurement\":\"d\","
             "\"icon\":\"mdi:bag-suitcase\"",
             MQTT_PREFIX);
    publishConfig(client, "number", nodeId, "away_days", body, count);
  }

  // --- Action Buttons ---
  pubButton(client, nodeId, "boost_10_min",                   "Boost 10 min",       "mdi:fan-plus",   count);
  pubButton(client, nodeId, "boost_20_min",                   "Boost 20 min",       "mdi:fan-plus",   count);
  pubButton(client, nodeId, "boost_30_min",                   "Boost 30 min",       "mdi:fan-plus",   count);
  pubButton(client, nodeId, "boost_60_min",                   "Boost 60 min",       "mdi:fan-plus",   count);
  pubButton(client, nodeId, "boost_end",                      "Boost End",          "mdi:fan-off",    count);
  pubButton(client, nodeId, "ventilation_supply_only",        "Supply Only (1h)",   "mdi:arrow-right",count);
  pubButton(client, nodeId, "ventilation_supply_only_reset",  "Supply Only Reset",  "mdi:restore",    count);
  pubButton(client, nodeId, "ventilation_extract_only",       "Extract Only (1h)",  "mdi:arrow-left", count);
  pubButton(client, nodeId, "ventilation_extract_only_reset", "Extract Only Reset", "mdi:restore",    count);
  pubButton(client, nodeId, "refresh",                        "Refresh Data",       "mdi:refresh",    count);

  // --- CAN & Heat Recovery ---
  pubSensor(client, nodeId, "heat_recovery_efficiency", "Heat Recovery Efficiency", nullptr, "%", "measurement", "mdi:heat-wave", nullptr, count);
  pubSensor(client, nodeId, "can_rx_total",      "CAN Frames Received", nullptr, nullptr, "total_increasing", "mdi:counter", "diagnostic", count);
  pubSensor(client, nodeId, "can_bus_off_count", "CAN Bus-Off Errors",  nullptr, nullptr, "total_increasing", "mdi:alert-circle-outline", "diagnostic", count);
#endif // !USE_PAUL_NOVUS_RS485

  // --- Diagnostics & Device Controls (all bridges) ---
  pubSensor(client, nodeId, "wifi_rssi", "WiFi Signal", "signal_strength", "dBm", "measurement", nullptr, "diagnostic", count);
  pubSensor(client, nodeId, "uptime",    "Uptime",      "duration",        "s",   "total_increasing", nullptr, "diagnostic", count);
  {
    char body[256];
    snprintf(body, sizeof(body),
             "\"name\":\"Restart\",\"command_topic\":\"%s/commands/restart\","
             "\"payload_press\":\"1\",\"device_class\":\"restart\","
             "\"entity_category\":\"config\",\"icon\":\"mdi:restart\"",
             MQTT_PREFIX);
    publishConfig(client, "button", nodeId, "restart", body, count);
  }

  Serial.printf("HA Discovery: Published %u entities\n", (unsigned)count);
}

} // namespace comfoair
