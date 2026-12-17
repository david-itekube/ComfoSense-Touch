#if defined(MATTER_ENABLED) && MATTER_ENABLED

#include "matter_bridge.h"
#include "../board_config.h"
#include "../comfoair/comfoair.h"
#include <Arduino.h>
#include <Matter.h>
#include <stdlib.h>
#include <string.h>

namespace comfoair {

static MatterFan matterFan;
static MatterTemperatureSensor matterExtractTemp;
static MatterTemperatureSensor matterOutdoorTemp;
static MatterHumiditySensor matterExtractHum;
static MatterHumiditySensor matterOutdoorHum;

MatterBridge::MatterBridge()
    : comfoair(nullptr),
      started(false),
      last_fan_speed(255),
      suppress_callback(false) {}

void MatterBridge::setComfoAir(ComfoAir* comfo) {
    comfoair = comfo;
}

uint8_t MatterBridge::speedToPercent(uint8_t speed) {
    switch (speed) {
        case 0: return 0;
        case 1: return 33;
        case 2: return 66;
        case 3: return 100;
        default: return 0;
    }
}

uint8_t MatterBridge::percentToSpeed(uint8_t percent) {
    if (percent == 0) return 0;
    if (percent <= 40) return 1;
    if (percent <= 80) return 2;
    return 3;
}

void MatterBridge::handleFanSpeedFromMatter(uint8_t percent) {
    if (suppress_callback || !comfoair) return;
    uint8_t speed = percentToSpeed(percent);
    if (speed == last_fan_speed) return;
    last_fan_speed = speed;

    char cmd[24];
    snprintf(cmd, sizeof(cmd), "ventilation_level_%u", (unsigned)speed);
    Serial.printf("Matter: Fan speed %u%% -> CAN command %s\n", (unsigned)percent, cmd);
    comfoair->sendCommand(cmd);
}

void MatterBridge::handleFanModeFromMatter(int mode) {
    if (suppress_callback || !comfoair) return;

    if (mode == MatterFan::FAN_MODE_OFF) {
        last_fan_speed = 0;
        comfoair->sendCommand("ventilation_level_0");
    } else if (mode == MatterFan::FAN_MODE_LOW) {
        last_fan_speed = 1;
        comfoair->sendCommand("ventilation_level_1");
    } else if (mode == MatterFan::FAN_MODE_MEDIUM) {
        last_fan_speed = 2;
        comfoair->sendCommand("ventilation_level_2");
    } else if (mode == MatterFan::FAN_MODE_HIGH) {
        last_fan_speed = 3;
        comfoair->sendCommand("ventilation_level_3");
    } else if (mode == MatterFan::FAN_MODE_AUTO) {
        Serial.println("Matter: Fan mode AUTO -> CAN command auto");
        comfoair->sendCommand("auto");
    }
}

void MatterBridge::setup() {
    if (started) return;

    Serial.println("\n=== Matter Bridge Initialization ===");

    matterFan.begin(0, MatterFan::FAN_MODE_AUTO, MatterFan::FAN_MODE_SEQ_OFF_LOW_MED_HIGH_AUTO);
    matterFan.onChangeSpeedPercent([this](uint8_t speed_percent) {
        this->handleFanSpeedFromMatter(speed_percent);
        return true;
    });
    matterFan.onChangeMode([this](MatterFan::FanMode_t mode) {
        this->handleFanModeFromMatter((int)mode);
        return true;
    });

    matterExtractTemp.begin(21.0f);
    matterOutdoorTemp.begin(15.0f);
    matterExtractHum.begin(50.0f);
    matterOutdoorHum.begin(50.0f);

    Matter.begin();
    pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
    started = true;

    if (!Matter.isDeviceCommissioned()) {
        Serial.println("Matter: Device NOT yet commissioned.");
        Serial.printf("Matter: Manual pairing code: %s\n", Matter.getManualPairingCode().c_str());
        Serial.printf("Matter: QR code URL: %s\n", Matter.getOnboardingQRCodeUrl().c_str());
    } else {
        Serial.println("Matter: Device already commissioned.");
    }
    Serial.println("=== Matter Bridge Ready ===\n");
}

void MatterBridge::loop() {
    // Allow holding BOOT button for 5s to decommission/reset Matter
    static unsigned long press_start = 0;
    if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
        if (press_start == 0) {
            press_start = millis();
        } else if (millis() - press_start >= 5000) {
            press_start = 0;
            decommission();
        }
    } else {
        press_start = 0;
    }
}

void MatterBridge::onCanValue(const char* name, const char* val) {
    if (!started || !name || !val) return;

    if (strcmp(name, "fan_speed") == 0) {
        uint8_t speed = (uint8_t)atoi(val);
        if (speed <= 3 && speed != last_fan_speed) {
            last_fan_speed = speed;
            suppress_callback = true;
            matterFan.setSpeedPercent(speedToPercent(speed));
            suppress_callback = false;
        }
    } else if (strcmp(name, "operating_mode") == 0) {
        suppress_callback = true;
        if (strcmp(val, "auto") == 0) {
            matterFan.setMode(MatterFan::FAN_MODE_AUTO);
        } else {
            switch (last_fan_speed) {
                case 0: matterFan.setMode(MatterFan::FAN_MODE_OFF); break;
                case 1: matterFan.setMode(MatterFan::FAN_MODE_LOW); break;
                case 2: matterFan.setMode(MatterFan::FAN_MODE_MEDIUM); break;
                case 3: matterFan.setMode(MatterFan::FAN_MODE_HIGH); break;
                default: break;
            }
        }
        suppress_callback = false;
    } else if (strcmp(name, "extract_air_temp") == 0) {
        matterExtractTemp.setTemperature((float)atof(val));
    } else if (strcmp(name, "outdoor_air_temp") == 0) {
        matterOutdoorTemp.setTemperature((float)atof(val));
    } else if (strcmp(name, "extract_air_humidity") == 0) {
        matterExtractHum.setHumidity((float)atof(val));
    } else if (strcmp(name, "outdoor_air_humidity") == 0) {
        matterOutdoorHum.setHumidity((float)atof(val));
    }
}

bool MatterBridge::isCommissioned() {
    return started && Matter.isDeviceCommissioned();
}

void MatterBridge::decommission() {
    Serial.println("Matter: Decommissioning device (factory reset)...");
    Matter.decommission();
}

} // namespace comfoair

#endif // MATTER_ENABLED
