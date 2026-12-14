#include <unity.h>
#include <cstring>
#include "comfoair/message.h"
#include "comfoair/twai_wrapper.h"
#include "mqtt/ha_discovery.h"

TWAIWrapper CAN0;

static uint8_t hex_nibble(char ch) {
    if (ch >= '0' && ch <= '9') return (uint8_t)(ch - '0');
    if (ch >= 'A' && ch <= 'F') return (uint8_t)(ch - 'A' + 10);
    if (ch >= 'a' && ch <= 'f') return (uint8_t)(ch - 'a' + 10);
    return 0;
}

static CAN_FRAME parse_frame(const char* hex) {
    CAN_FRAME f{};
    f.extended = 1;
    f.rtr = 0;
    for (uint8_t i = 0; i < 8; i++) {
        f.id = (f.id << 4) | hex_nibble(hex[i]);
    }
    f.length = hex_nibble(hex[8]);
    for (uint8_t i = 0; i < f.length; i++) {
        f.data.uint8[i] = (uint8_t)((hex_nibble(hex[i * 2 + 9]) << 4) | hex_nibble(hex[i * 2 + 10]));
    }
    return f;
}

static void assert_decode(const char* hex, const char* expected_name, const char* expected_val) {
    comfoair::ComfoMessage msg;
    comfoair::DecodedMessage decoded{};
    CAN_FRAME frame = parse_frame(hex);
    TEST_ASSERT_TRUE(msg.decode(&frame, &decoded));
    TEST_ASSERT_EQUAL_STRING(expected_name, decoded.name);
    TEST_ASSERT_EQUAL_STRING(expected_val, decoded.val);
}

void setUp(void) {
    CAN0.sent_frames.clear();
    CAN0.rx_queue.clear();
}

void tearDown(void) {}

void test_decode_fan_and_away(void) {
    assert_decode("00040041107", "away_indicator", "true");
    assert_decode("00040041101", "away_indicator", "false");
    assert_decode("00104041102", "fan_speed", "2");
    assert_decode("00104041100", "fan_speed", "0");
    assert_decode("001D4041113", "exhaust_fan_duty", "19");
    assert_decode("001D8041110", "supply_fan_duty", "16");
    assert_decode("001DC0412C400", "exhaust_fan_flow", "196");
    assert_decode("001E00412C800", "supply_fan_flow", "200");
    assert_decode("001E40412ED07", "exhaust_fan_speed", "2029");
    assert_decode("001E804127F07", "supply_fan_speed", "1919");
}

void test_decode_temperatures_positive_and_negative(void) {
    assert_decode("003500412DB00", "target_temp", "21.9");
    assert_decode("004480412D100", "extract_air_temp", "20.9");
    assert_decode("0044C04123700", "exhaust_air_temp", "5.5");
    assert_decode("0045004120900", "outdoor_air_temp", "0.9");
    assert_decode("004500412FFFF", "outdoor_air_temp", "-0.1");
    assert_decode("004500412A1FF", "outdoor_air_temp", "-9.5");
    assert_decode("004500412B3FE", "outdoor_air_temp", "-33.3");
    assert_decode("004580412C700", "post_heater_temp_before", "19.9");
    assert_decode("003740412C700", "post_heater_temp_after", "19.9");
}

void test_decode_humidity_and_energy(void) {
    assert_decode("0048804112D", "extract_air_humidity", "45");
    assert_decode("0048C04115F", "exhaust_air_humidity", "95");
    assert_decode("00490041146", "outdoor_air_humidity", "70");
    assert_decode("0049804111B", "supply_air_humidity", "27");
    assert_decode("0020004123200", "power_consumption_current", "50");
    assert_decode("0035404126E03", "ah_actual", "8.78");
    assert_decode("0035804125401", "ah_ytd", "340");
    assert_decode("0035C04124415", "ah_total", "5444");
}

void test_decode_modes_and_empty_rtr_ignored(void) {
    assert_decode("000C4041101", "operating_mode", "limited_manual");
    assert_decode("000C40411FF", "operating_mode", "auto");
    assert_decode("000C4041105", "operating_mode", "unlimited_manual");
    assert_decode("00108041100", "bypass_activation_mode", "auto");
    assert_decode("00108041101", "bypass_activation_mode", "activated");
    assert_decode("00108041102", "bypass_activation_mode", "deactivated");

    // Empty RTR ACK (length 0) must be ignored for all PDOIDs
    comfoair::ComfoMessage msg;
    comfoair::DecodedMessage decoded{};
    CAN_FRAME empty_rtr = parse_frame("000C40410");
    TEST_ASSERT_FALSE(msg.decode(&empty_rtr, &decoded));
    empty_rtr = parse_frame("003500410");
    TEST_ASSERT_FALSE(msg.decode(&empty_rtr, &decoded));
    empty_rtr = parse_frame("004480410");  // extract_air_temp (needs >= 2 bytes)
    TEST_ASSERT_FALSE(msg.decode(&empty_rtr, &decoded));
    empty_rtr = parse_frame("004880410");  // extract_air_humidity (needs >= 1 byte)
    TEST_ASSERT_FALSE(msg.decode(&empty_rtr, &decoded));
}

void test_decode_device_time(void) {
    comfoair::ComfoMessage msg;
    comfoair::DecodedMessage decoded{};
    CAN_FRAME frame{};
    frame.id = 0x10040001;
    frame.extended = 1;
    frame.length = 4;
    frame.data.uint8[0] = 0x01;
    frame.data.uint8[1] = 0x00;
    frame.data.uint8[2] = 0x00;
    frame.data.uint8[3] = 0x00;
    TEST_ASSERT_TRUE(msg.decode(&frame, &decoded));
    TEST_ASSERT_EQUAL_STRING("device_time", decoded.name);
    TEST_ASSERT_EQUAL_STRING("1", decoded.val);
}

void test_send_command_auto_sends_two_frames(void) {
    comfoair::ComfoMessage msg;
    TEST_ASSERT_TRUE(msg.sendCommand("auto"));
    TEST_ASSERT_EQUAL_UINT32(2, (uint32_t)CAN0.sent_frames.size());
    TEST_ASSERT_TRUE(msg.sendCommand("ventilation_level_2"));
    // ventilation_level_2 is 13 bytes -> 2 multi-frames (2 + 2 = 4)
    TEST_ASSERT_EQUAL_UINT32(4, (uint32_t)CAN0.sent_frames.size());
    TEST_ASSERT_FALSE(msg.sendCommand("unknown_cmd"));
}

void test_send_away_days(void) {
    comfoair::ComfoMessage msg;
    TEST_ASSERT_TRUE(msg.sendAwayDays(7));
    TEST_ASSERT_EQUAL_UINT32(2, (uint32_t)CAN0.sent_frames.size()); // 13 bytes -> 2 multi-frames
    CAN0.sent_frames.clear();
    TEST_ASSERT_TRUE(msg.sendAwayDays(0));
    TEST_ASSERT_EQUAL_UINT32(1, (uint32_t)CAN0.sent_frames.size()); // 4 bytes -> 1 single frame
}

void test_send_bypass_and_temp_profile_commands(void) {
    comfoair::ComfoMessage msg;
    const char* cmds[] = {
        "bypass_auto", "bypass_activate_1h", "bypass_deactivate_1h",
        "temp_profile_normal", "temp_profile_cool", "temp_profile_warm"
    };
    for (const char* cmd : cmds) {
        CAN0.sent_frames.clear();
        TEST_ASSERT_TRUE(msg.sendCommand(cmd));
        TEST_ASSERT_GREATER_THAN_UINT32(0, (uint32_t)CAN0.sent_frames.size());
    }
}

void test_ha_discovery_payloads(void) {
    PubSubClient mockClient;
    comfoair::publishHADiscovery(mockClient);
    TEST_ASSERT_GREATER_OR_EQUAL_UINT32(55, (uint32_t)mockClient.published.size());

    bool found_fan = false;
    bool found_bus = false;
    for (const auto& m : mockClient.published) {
        TEST_ASSERT_TRUE(m.retained);
        TEST_ASSERT_EQUAL_CHAR('{', m.payload.front());
        TEST_ASSERT_EQUAL_CHAR('}', m.payload.back());
        TEST_ASSERT_NOT_NULL(strstr(m.payload.c_str(), "\"unique_id\":"));
        TEST_ASSERT_NOT_NULL(strstr(m.payload.c_str(), "\"availability_topic\":\"comfoair/status\""));

        if (m.topic == "homeassistant/fan/comfoair_010203/mvhr/config") {
            found_fan = true;
            TEST_ASSERT_NOT_NULL(strstr(m.payload.c_str(), "\"value_template\":"));
            TEST_ASSERT_NULL(strstr(m.payload.c_str(), "\"state_value_template\":"));
            TEST_ASSERT_NOT_NULL(strstr(m.payload.c_str(), "\"speed_range_min\":1,\"speed_range_max\":3"));
        }
        if (m.topic == "homeassistant/binary_sensor/comfoair_010203/bus/config") {
            found_bus = true;
            TEST_ASSERT_NOT_NULL(strstr(m.payload.c_str(), "\"device_class\":\"connectivity\""));
            TEST_ASSERT_NOT_NULL(strstr(m.payload.c_str(), "\"state_topic\":\"comfoair/bus\""));
        }
    }
    TEST_ASSERT_TRUE(found_fan);
    TEST_ASSERT_TRUE(found_bus);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_decode_fan_and_away);
    RUN_TEST(test_decode_temperatures_positive_and_negative);
    RUN_TEST(test_decode_humidity_and_energy);
    RUN_TEST(test_decode_modes_and_empty_rtr_ignored);
    RUN_TEST(test_decode_device_time);
    RUN_TEST(test_send_command_auto_sends_two_frames);
    RUN_TEST(test_send_away_days);
    RUN_TEST(test_send_bypass_and_temp_profile_commands);
    RUN_TEST(test_ha_discovery_payloads);
    return UNITY_END();
}
