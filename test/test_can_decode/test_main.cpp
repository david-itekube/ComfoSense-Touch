#include <unity.h>
#include <cstring>
#include "comfoair/message.h"
#include "comfoair/twai_wrapper.h"
#include "mqtt/ha_discovery.h"
#include "config/validation.h"
#include "comfoair/paul_novus_protocol.h"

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
    bool found_rssi = false;
    bool found_uptime = false;
    bool found_restart = false;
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
        if (m.topic == "homeassistant/sensor/comfoair_010203/wifi_rssi/config") found_rssi = true;
        if (m.topic == "homeassistant/sensor/comfoair_010203/uptime/config") found_uptime = true;
        if (m.topic == "homeassistant/button/comfoair_010203/restart/config") found_restart = true;
    }
    TEST_ASSERT_TRUE(found_fan);
    TEST_ASSERT_TRUE(found_bus);
    TEST_ASSERT_TRUE(found_rssi);
    TEST_ASSERT_TRUE(found_uptime);
    TEST_ASSERT_TRUE(found_restart);
}

void test_mqtt_and_config_validation(void) {
    uint16_t days = 99;
    TEST_ASSERT_TRUE(comfoair::parseAwayDays((const uint8_t*)"0", 1, days));
    TEST_ASSERT_EQUAL_UINT16(0, days);
    TEST_ASSERT_TRUE(comfoair::parseAwayDays((const uint8_t*)"14", 2, days));
    TEST_ASSERT_EQUAL_UINT16(14, days);
    TEST_ASSERT_FALSE(comfoair::parseAwayDays((const uint8_t*)"abc", 3, days));
    TEST_ASSERT_FALSE(comfoair::parseAwayDays((const uint8_t*)"-5", 2, days));
    TEST_ASSERT_FALSE(comfoair::parseAwayDays((const uint8_t*)"400", 3, days));
    TEST_ASSERT_FALSE(comfoair::parseAwayDays((const uint8_t*)"", 0, days));

    TEST_ASSERT_EQUAL_STRING("bypass_auto", comfoair::parseBypassMode((const uint8_t*)"auto", 4));
    TEST_ASSERT_EQUAL_STRING("bypass_activate_1h", comfoair::parseBypassMode((const uint8_t*)"activated", 9));
    TEST_ASSERT_EQUAL_STRING("bypass_deactivate_1h", comfoair::parseBypassMode((const uint8_t*)"deactivated", 11));
    TEST_ASSERT_NULL(comfoair::parseBypassMode((const uint8_t*)"autoX", 5));

    TEST_ASSERT_EQUAL_STRING("temp_profile_normal", comfoair::parseTempProfile((const uint8_t*)"auto", 4));
    TEST_ASSERT_EQUAL_STRING("temp_profile_cool", comfoair::parseTempProfile((const uint8_t*)"cold", 4));
    TEST_ASSERT_EQUAL_STRING("temp_profile_warm", comfoair::parseTempProfile((const uint8_t*)"warm", 4));
    TEST_ASSERT_NULL(comfoair::parseTempProfile((const uint8_t*)"hot", 3));

    TEST_ASSERT_EQUAL_STRING("auto", comfoair::parseSetMode((const uint8_t*)"auto", 4));
    TEST_ASSERT_EQUAL_STRING("manual", comfoair::parseSetMode((const uint8_t*)"manual", 6));
    TEST_ASSERT_NULL(comfoair::parseSetMode((const uint8_t*)"auto1", 5));

    TEST_ASSERT_TRUE(comfoair::isValidConfigString("homeassistant.local"));
    TEST_ASSERT_FALSE(comfoair::isValidConfigString("bad\"host"));
    TEST_ASSERT_FALSE(comfoair::isValidConfigString("bad\\user"));
    TEST_ASSERT_FALSE(comfoair::isValidConfigString("bad\nhost"));
    TEST_ASSERT_FALSE(comfoair::isValidConfigString("bad\rhost"));
    int parsed = -1;
    TEST_ASSERT_TRUE(comfoair::parseStrictInt("1883", parsed));
    TEST_ASSERT_EQUAL_INT(1883, parsed);
    TEST_ASSERT_TRUE(comfoair::parseStrictInt("0", parsed));
    TEST_ASSERT_EQUAL_INT(0, parsed);
    TEST_ASSERT_FALSE(comfoair::parseStrictInt("", parsed));
    TEST_ASSERT_FALSE(comfoair::parseStrictInt("abc", parsed));
    TEST_ASSERT_FALSE(comfoair::parseStrictInt("12abc", parsed));
    TEST_ASSERT_TRUE(comfoair::isValidCanPins(2, 1));
    TEST_ASSERT_FALSE(comfoair::isValidCanPins(2, 2));
    TEST_ASSERT_FALSE(comfoair::isValidCanPins(-1, 1));
    TEST_ASSERT_FALSE(comfoair::isValidCanPins(50, 1));
    TEST_ASSERT_TRUE(comfoair::isValidPort(1883));
    TEST_ASSERT_FALSE(comfoair::isValidPort(0));
    TEST_ASSERT_FALSE(comfoair::isValidPort(70000));

    float eta = 0.0f;
    TEST_ASSERT_TRUE(comfoair::computeHeatRecoveryEfficiency(21.0f, 1.0f, 3.0f, eta));
    TEST_ASSERT_FLOAT_WITHIN(0.2f, 90.0f, eta);
    TEST_ASSERT_FALSE(comfoair::computeHeatRecoveryEfficiency(21.0f, 20.0f, 20.5f, eta));
}

void test_paul_novus_protocol_decode(void) {
    // Positive & negative temp examples from lbaey/ha-paul-novus
    const uint8_t t_pos[4] = {130, 0, 246, 0};
    const uint8_t t_neg[4] = {130, 0, 246, 255};
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 24.6f, comfoair::novusDecodeTemp(t_pos));
    TEST_ASSERT_FLOAT_WITHIN(0.05f, -1.0f, comfoair::novusDecodeTemp(t_neg));

    // Duration: 30 min, 2 hours, 10 days, 1 year
    const uint8_t dur[5] = {30, 2, 10, 0, 1};
    TEST_ASSERT_EQUAL_INT(375, comfoair::novusDecodeDurationDays(dur));
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 375.0f * 24.0f + 2.5f, comfoair::novusDecodeDurationHours(dur));

    // Valid 25-byte temperature frame (cmd 0x85, len 19+0x80=0x93, sub 0x44)
    uint8_t frame[25] = {
        0x00, 0x01, 0x85, 0x93, 0x00, 0x00, 0x44, 0x00, 0x00,
        130, 0, 200, 0,   // supply  20.0 C
        130, 0, 50,  0,   // outdoor  5.0 C
        130, 0, 215, 0,   // extract 21.5 C
        130, 0, 70,  0    // exhaust  7.0 C
    };
    uint8_t crc_in[23];
    memcpy(crc_in, frame, 4);
    memcpy(crc_in + 4, frame + 6, 19);
    uint16_t crc = comfoair::novusCrc16(crc_in, sizeof(crc_in));
    frame[4] = (uint8_t)(crc & 0xFF);
    frame[5] = (uint8_t)((crc >> 8) & 0xFF);

    TEST_ASSERT_TRUE(comfoair::novusCrcOk(frame, sizeof(frame)));
    comfoair::NovusDecoded decoded;
    TEST_ASSERT_TRUE(comfoair::novusDecodeFrame(frame, sizeof(frame), decoded));
    TEST_ASSERT_EQUAL(comfoair::NOVUS_FRAME_TEMPS, decoded.type);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 20.0f, decoded.supply_temp);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 5.0f,  decoded.outdoor_temp);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 21.5f, decoded.extract_temp);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 7.0f,  decoded.exhaust_temp);

    // Corrupted byte must fail CRC
    frame[10] ^= 0x01;
    TEST_ASSERT_FALSE(comfoair::novusCrcOk(frame, sizeof(frame)));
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
    RUN_TEST(test_mqtt_and_config_validation);
    RUN_TEST(test_paul_novus_protocol_decode);
    return UNITY_END();
}
