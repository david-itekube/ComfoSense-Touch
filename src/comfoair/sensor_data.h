#ifndef SENSOR_DATA_H
#define SENSOR_DATA_H

#include <Arduino.h>

namespace comfoair {

// Sensor data structure
struct SensorData {
    float inside_temp;      // Extract air temp (°C)
    float outside_temp;     // Outdoor air temp (°C)
    float inside_humidity;  // Extract air humidity (%)
    float outside_humidity; // Outdoor air humidity (%)
    bool valid;             // Data validity flag
    unsigned long last_update; // Last update timestamp
};

class SensorDataManager {
public:
    SensorDataManager();
    
    void setup();
    void loop();
    
    // Update sensor values from CAN
    void updateInsideTemp(float temp);
    void updateOutsideTemp(float temp);
    void updateInsideHumidity(float humidity);
    void updateOutsideHumidity(float humidity);
    void updateBulkMetric(const char* name, const char* val);
    
    // Get current values
    SensorData getData();
    
    // Check if data is stale (no updates for timeout period)
    bool isDataStale();
    
private:
    SensorData current_data;
    
    // Track if we've ever received CAN data (disables demo mode)
    bool can_data_ever_received;
    
    // Batching for display updates
    bool display_update_pending;
    unsigned long last_can_update;
    
    // Update GUI display with current data
    void updateDisplay();
    
    // Use dummy data when CAN is unavailable
    void useDummyData();
    
    // Timing
    unsigned long last_display_update;
    
    // OPTIMIZED: Update display every 10 seconds for sensor data (low priority)
    static const unsigned long DISPLAY_UPDATE_INTERVAL = 10000; // 10 seconds

    // Extra grouped metrics for Screen 3
    char exhaust_temp[10];
    char target_temp[10];
    char rmot_temp[10];
    char exhaust_hum[8];
    char supply_hum[8];
    char sup_flow[10];
    char exh_flow[10];
    char sup_duty[8];
    char exh_duty[8];
    char power_w[10];
    char power_ytd[10];
    char ah_w[10];
    char bypass_pct[8];
    char filter_days[8];
};

} // namespace comfoair

#endif