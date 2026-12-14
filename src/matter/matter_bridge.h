#ifndef MATTER_BRIDGE_H
#define MATTER_BRIDGE_H

#if defined(MATTER_ENABLED) && MATTER_ENABLED

#include <stdint.h>

namespace comfoair {

class ComfoAir;

class MatterBridge {
public:
    MatterBridge();

    void setComfoAir(ComfoAir* comfo);
    void setup();
    void loop();

    // Forward decoded CAN telemetry to Matter endpoints
    void onCanValue(const char* name, const char* val);

    // Commissioning helpers
    bool isCommissioned();
    void decommission();

private:
    ComfoAir* comfoair;
    bool started;
    uint8_t last_fan_speed;
    bool suppress_callback;

    static uint8_t speedToPercent(uint8_t speed);
    static uint8_t percentToSpeed(uint8_t percent);
    void handleFanSpeedFromMatter(uint8_t percent);
    void handleFanModeFromMatter(int mode);
};

} // namespace comfoair

#endif // MATTER_ENABLED

#endif // MATTER_BRIDGE_H
