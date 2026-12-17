#include <PubSubClient.h>
#include <WiFi.h>
#include <map>
#include "../secrets_loader.h"
#include "../board_config.h"
#ifndef HEADLESS_BRIDGE
#include "../ui/GUI.h"
#endif
#include "mqtt.h"
#include "ha_discovery.h"
#include "../config/app_config.h"
#include "../serial_logger.h"

#define Serial LogSerial

namespace comfoair {

WiFiClient wifiClient;
  MQTT::MQTT() {
    this->client = PubSubClient(wifiClient);
  }

  void MQTT::subscribeTo(const char* topic, MQTT_CALLBACK_SIGNATURE) {
    this->callbackMap[topic] = callback;
    if (this->client.connected()) {
      this->subscribeToTopics();
    }
  }

  void MQTT::setup() {
    const AppConfig& cfg = getAppConfig();
    this->client.setServer(cfg.mqtt_host, cfg.mqtt_port);
    this->client.setSocketTimeout(2);  // Cap TCP operations at 2s (default 15s blocks main loop)
    this->client.setKeepAlive(30);     // Tolerate brief Wi-Fi jitter without false LWT offline
    this->client.setBufferSize(1280);  // Fit HA MQTT Discovery JSON payloads
    this->client.setCallback([this](char* topic, unsigned char* payload, unsigned int length){
      if (length >= client.getBufferSize()) {
        Serial.printf("MQTT: Payload too large (%u bytes), dropped\n", length);
        return;
      }
      // Null-terminate payload (safe: length < bufferSize)
      payload[length] = '\0';

      Serial.println("-------new message from broker-----");
      Serial.print("channel:");
      Serial.println(topic);
      Serial.print("data:");
      Serial.write(payload, length);
      Serial.println();

      // Safe dispatch: only call callback if topic is registered
      auto it = callbackMap.find(topic);
      if (it != callbackMap.end()) {
        it->second(topic, payload, length);
      } else {
        Serial.print("MQTT: No handler for topic: ");
        Serial.println(topic);
      }
    });
  }

  void MQTT::loop() {
    this->ensureConnected();
    client.loop();

    static bool last_conn = false;
    bool now_conn = client.connected();
    if (now_conn != last_conn) {
      last_conn = now_conn;
#ifndef HEADLESS_BRIDGE
      if (hasDisplay()) {
        lv_obj_set_style_image_recolor(GUI_Image__screen__mqttstatus,
            now_conn ? lv_color_hex(0x4ADE80) : lv_color_hex(0x64748B), LV_PART_MAIN);
        lv_obj_invalidate(GUI_Image__screen__mqttstatus);
      }
#endif
    }
  }

  bool MQTT::isConnected() {
    return this->client.connected();
  }

  void MQTT::writeToTopic(const char* topic, const char* payload, bool retained) {
    if (!this->client.connected()) {
      return;  // Skip publish when disconnected; data re-sent on next cycle
    }
    this->client.publish(topic, payload, retained);
  }

// PRIVATE STUFF

  void MQTT::ensureConnected() {
    if (this->client.connected()) {
      return;
    }

    // Non-blocking: only attempt reconnection every 5 seconds
    unsigned long now = millis();
    if (now - lastReconnectAttempt < 5000) {
      return;
    }
    lastReconnectAttempt = now;

    Serial.print("Attempting MQTT connection...");
    wifiClient.stop();  // Ensure no stale socket remains from a dropped connection
    // Deterministic MAC-based clientId so a rebooted session cleanly replaces the old one
    // without the broker firing the old session's LWT "offline" 30-45s later.
    uint8_t mac[6];
    ::WiFi.macAddress(mac);
    char clientId[24];
    snprintf(clientId, sizeof(clientId), "comfoair_%02x%02x%02x", mac[3], mac[4], mac[5]);
    const AppConfig& cfg = getAppConfig();
    if (client.connect(clientId, cfg.mqtt_user, cfg.mqtt_pass,
                       MQTT_PREFIX "/status", 0, true, "offline")) {
      Serial.println("connected");
#if !(defined(REMOTE_CLIENT_MODE) && REMOTE_CLIENT_MODE)
      client.publish(MQTT_PREFIX "/status", "online", true);
      publishHADiscovery(this->client);
#endif
      subscribeToTopics();
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" will retry in 5 seconds");
    }
  }

  void MQTT::subscribeToTopics() {
    int count = 0;
    int failed = 0;
    for (auto it = callbackMap.begin(); it != callbackMap.end(); ++it) {
      const char* topic = it->first.c_str();

      // Retry each subscription up to 3 times without blocking delay()
      bool ok = false;
      for (int attempt = 0; attempt < 3 && !ok; attempt++) {
        ok = client.subscribe(topic, 1);
        if (!ok) {
          client.loop();
        }
      }

      if (!ok) {
        Serial.print("SUBSCRIBE FAILED: ");
        Serial.println(topic);
        failed++;
      }
      count++;

      // Yield every 4 subscriptions to let TCP stack process SUBACK/retained messages
      if (count % 4 == 0) {
        client.loop();
      }
    }
    Serial.printf("MQTT: Subscribed to %d topics (%d failed)\n", count, failed);
  }

} // namespace comfoair