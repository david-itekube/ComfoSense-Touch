#ifndef ZIGBEE_BRIDGE_H
#define ZIGBEE_BRIDGE_H

#if defined(ZIGBEE_ENABLED) && ZIGBEE_ENABLED

#include <stdint.h>

namespace comfoair {

class ComfoAir;

class ZigbeeBridge {
public:
    ZigbeeBridge();

    void setComfoAir(ComfoAir* comfo);
    void setup();
    void loop();

    // Forward decoded CAN telemetry to Zigbee endpoints
    void onCanValue(const char* name, const char* val);

    bool isConnected();
    void factoryReset();

private:
    ComfoAir* comfoair;
    bool started;
    uint8_t last_fan_speed;
    bool suppress_callback;
    unsigned long last_report_ms;

    static ZigbeeBridge* s_instance;
    static void onFanLightChange(bool state, uint8_t level);
    static uint8_t speedToLevel(uint8_t speed);
    static uint8_t levelToSpeed(bool state, uint8_t level);
};

} // namespace comfoair

#endif // ZIGBEE_ENABLED

#endif // ZIGBEE_BRIDGE_H
