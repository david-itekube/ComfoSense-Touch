#if defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED

#include "zigbee_bridge.h"
#include "../board_config.h"
#include "../comfoair/comfoair.h"
#include "../serial_logger.h"
#undef Serial
#define Serial LogSerial

#include <Arduino.h>
#include <Zigbee.h>
#include <stdlib.h>
#include <string.h>

namespace comfoair {

static ZigbeeDimmableLight zbFan(1);
static ZigbeeTempSensor zbExtract(2);
static ZigbeeTempSensor zbOutdoor(3);
static ZigbeeTempSensor zbSupply(4);
static ZigbeeFlowSensor zbFlow(5);

ZigbeeBridge* ZigbeeBridge::s_instance = nullptr;

ZigbeeBridge::ZigbeeBridge()
    : comfoair(nullptr),
      started(false),
      last_fan_speed(255),
      suppress_callback(false),
      last_report_ms(0) {}

void ZigbeeBridge::setComfoAir(ComfoAir* comfo) {
    comfoair = comfo;
}

uint8_t ZigbeeBridge::speedToLevel(uint8_t speed) {
    switch (speed) {
        case 0: return 0;
        case 1: return 85;
        case 2: return 170;
        case 3: return 254;
        default: return 0;
    }
}

uint8_t ZigbeeBridge::levelToSpeed(bool state, uint8_t level) {
    if (!state || level == 0) return 0;
    if (level <= 110) return 1;
    if (level <= 200) return 2;
    return 3;
}

void ZigbeeBridge::onFanLightChange(bool state, uint8_t level) {
    if (!s_instance || s_instance->suppress_callback || !s_instance->comfoair) return;
    uint8_t speed = levelToSpeed(state, level);
    if (speed == s_instance->last_fan_speed) return;
    s_instance->last_fan_speed = speed;

    char cmd[24];
    snprintf(cmd, sizeof(cmd), "ventilation_level_%u", (unsigned)speed);
    Serial.printf("Zigbee: Fan level (%d, %u) -> CAN command %s\n", state ? 1 : 0, (unsigned)level, cmd);
    s_instance->comfoair->sendCommand(cmd);
}

void ZigbeeBridge::setup() {
    if (started) return;
    s_instance = this;

    Serial.println("\n=== Zigbee Bridge Initialization ===");

    zbFan.setManufacturerAndModel("ComfoSense", "ComfoAirQ-ZB");
    zbFan.setPowerSource(ZB_POWER_SOURCE_MAINS);
    zbFan.onLightChange(ZigbeeBridge::onFanLightChange);
    Zigbee.addEndpoint(&zbFan);

    zbExtract.setManufacturerAndModel("ComfoSense", "ComfoAirQ-Extract");
    zbExtract.setMinMaxValue(-20.0f, 60.0f);
    zbExtract.setTolerance(0.5f);
    zbExtract.addHumiditySensor(0.0f, 100.0f, 1.0f);
    Zigbee.addEndpoint(&zbExtract);

    zbOutdoor.setManufacturerAndModel("ComfoSense", "ComfoAirQ-Outdoor");
    zbOutdoor.setMinMaxValue(-40.0f, 60.0f);
    zbOutdoor.setTolerance(0.5f);
    zbOutdoor.addHumiditySensor(0.0f, 100.0f, 1.0f);
    Zigbee.addEndpoint(&zbOutdoor);

    zbSupply.setManufacturerAndModel("ComfoSense", "ComfoAirQ-Supply");
    zbSupply.setMinMaxValue(-20.0f, 60.0f);
    zbSupply.setTolerance(0.5f);
    zbSupply.addHumiditySensor(0.0f, 100.0f, 1.0f);
    Zigbee.addEndpoint(&zbSupply);

    zbFlow.setManufacturerAndModel("ComfoSense", "ComfoAirQ-Flow");
    zbFlow.setMinMaxValue(0.0f, 600.0f);
    zbFlow.setTolerance(1.0f);
    Zigbee.addEndpoint(&zbFlow);

    // Mains-powered End Device with rx_on_when_idle=true (stays responsive)
    Zigbee.setRxOnWhenIdle(true);
    if (!Zigbee.begin(ZIGBEE_END_DEVICE)) {
        Serial.println("❌ Zigbee: Failed to start stack!");
        return;
    }

    pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
    started = true;
    Serial.println("Zigbee: Waiting for coordinator network join...");
    Serial.println("=== Zigbee Bridge Ready ===\n");
}

void ZigbeeBridge::loop() {
    if (!started) return;

    // Hold BOOT button 5s to factory-reset Zigbee pairing
    static unsigned long press_start = 0;
    if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
        if (press_start == 0) {
            press_start = millis();
        } else if (millis() - press_start >= 5000) {
            press_start = 0;
            factoryReset();
        }
    } else {
        press_start = 0;
    }

    // Periodic Zigbee reporting every 30s once connected
    if (Zigbee.connected() && (millis() - last_report_ms >= 30000)) {
        last_report_ms = millis();
        zbExtract.report();
        zbOutdoor.report();
        zbSupply.report();
        zbFlow.report();
    }
}

void ZigbeeBridge::onCanValue(const char* name, const char* val) {
    if (!started || !name || !val) return;

    if (strcmp(name, "fan_speed") == 0) {
        uint8_t speed = (uint8_t)atoi(val);
        if (speed <= 3 && speed != last_fan_speed) {
            last_fan_speed = speed;
            suppress_callback = true;
            zbFan.setLight(speed > 0, speedToLevel(speed));
            suppress_callback = false;
        }
    } else if (strcmp(name, "extract_air_temp") == 0) {
        zbExtract.setTemperature((float)atof(val));
    } else if (strcmp(name, "extract_air_humidity") == 0) {
        zbExtract.setHumidity((float)atof(val));
    } else if (strcmp(name, "outdoor_air_temp") == 0) {
        zbOutdoor.setTemperature((float)atof(val));
    } else if (strcmp(name, "outdoor_air_humidity") == 0) {
        zbOutdoor.setHumidity((float)atof(val));
    } else if (strcmp(name, "supply_air_temp") == 0 || strcmp(name, "post_heater_temp_after") == 0) {
        zbSupply.setTemperature((float)atof(val));
    } else if (strcmp(name, "supply_air_humidity") == 0) {
        zbSupply.setHumidity((float)atof(val));
    } else if (strcmp(name, "supply_fan_flow") == 0) {
        zbFlow.setFlow((float)atof(val));
    }
}

bool ZigbeeBridge::isConnected() {
    return started && Zigbee.connected();
}

void ZigbeeBridge::factoryReset() {
    Serial.println("Zigbee: Factory resetting Zigbee NVS & rebooting...");
    Zigbee.factoryReset();
}

} // namespace comfoair

#endif // ZIGBEE_ENABLED
