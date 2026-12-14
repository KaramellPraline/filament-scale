#include <unity.h>
#include "../../src/CrealityCfsParser.cpp"
#include <vector>

// Test-Helper
void setUp(void) {
    // Vor jedem Test
}

void tearDown(void) {
    // Nach jedem Test
}

// Test: UID-Konvertierung
void test_uid_to_hex() {
    std::vector<uint8_t> uid = {0x04, 0xA1, 0xB2, 0xC3, 0xD4, 0xE5};
    String result = CrealityCfsParser::uidToHex(uid);
    TEST_ASSERT_EQUAL_STRING("04A1B2C3D4E5", result.c_str());
}

// Test: Bytes zu Hex
void test_bytes_to_hex() {
    std::vector<uint8_t> data = {0x01, 0x02, 0x03, 0xFF};
    String result = CrealityCfsParser::bytesToHex(data);
    TEST_ASSERT_EQUAL_STRING("01 02 03 FF ", result.c_str());
}

// Test: Tag-Parsing mit leerem UID
void test_parse_empty_tag() {
    CrealityCfsParser parser;
    std::vector<uint8_t> uid = {};
    std::vector<uint8_t> data = {};
    SpoolInfo info;
    
    bool result = parser.parseTag(uid, data, info);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_EQUAL_STRING("unknown", info.filament_type.c_str());
}

// Test: Tag-Parsing mit nur UID
void test_parse_uid_only() {
    CrealityCfsParser parser;
    std::vector<uint8_t> uid = {0x04, 0xA1, 0xB2, 0xC3, 0xD4};
    std::vector<uint8_t> data = {};
    SpoolInfo info;
    
    bool result = parser.parseTag(uid, data, info);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_EQUAL_STRING("04A1B2C3D4", info.tag_uid.c_str());
    TEST_ASSERT_EQUAL_STRING("unknown", info.filament_type.c_str());
}

// Test: Tag-Parsing mit Daten (unbekanntes Format)
void test_parse_unknown_format() {
    CrealityCfsParser parser;
    std::vector<uint8_t> uid = {0x04, 0xA1, 0xB2, 0xC3};
    std::vector<uint8_t> data = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 
                                   0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C,
                                   0x0D, 0x0E, 0x0F, 0x10};
    SpoolInfo info;
    
    bool result = parser.parseTag(uid, data, info);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_EQUAL_STRING("unknown", info.filament_type.c_str());
    TEST_ASSERT_EQUAL_STRING("04A1B2C3", info.tag_uid.c_str());
}

// Test: String-Extraktion
void test_extract_string() {
    // Teste die interne String-Extraktion über öffentlichen Parser
    CrealityCfsParser parser;
    std::vector<uint8_t> uid = {0x01};
    std::vector<uint8_t> data = {0x50, 0x4C, 0x41, 0x00, 0xFF}; // "PLA\0"
    SpoolInfo info;
    
    bool result = parser.parseTag(uid, data, info);
    // Sollte nicht crashen
    TEST_ASSERT_TRUE(result);
}

// Test: Color-Hex-Extraktion
void test_extract_color() {
    CrealityCfsParser parser;
    std::vector<uint8_t> uid = {0x01};
    std::vector<uint8_t> data(32, 0x00);
    data[0] = 0xFF;
    data[1] = 0x00;
    data[2] = 0x00;
    SpoolInfo info;
    
    bool result = parser.parseTag(uid, data, info);
    TEST_ASSERT_TRUE(result);
}

// Test: Große Datenmenge
void test_large_data() {
    CrealityCfsParser parser;
    std::vector<uint8_t> uid(8, 0xAA);
    std::vector<uint8_t> data(256, 0x55);
    SpoolInfo info;
    
    bool result = parser.parseTag(uid, data, info);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_EQUAL_STRING("AAAAAAAAAAAAAAAA", info.tag_uid.c_str());
}

// Test: UID mit Sonderzeichen
void test_uid_special_chars() {
    CrealityCfsParser parser;
    std::vector<uint8_t> uid = {0x00, 0xFF, 0x0F, 0xF0, 0xAA, 0x55};
    std::vector<uint8_t> data = {};
    SpoolInfo info;
    
    bool result = parser.parseTag(uid, data, info);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_EQUAL_STRING("00FF0FF0AA55", info.tag_uid.c_str());
}

// Test: encode -> parse Roundtrip
void test_encode_parse_roundtrip() {
    SpoolInfo in;
    in.filament_type = "PETG"; in.color_hex = "#12AB9F";
    in.vendor = "Creality"; in.spool_empty_g = 215;
    uint8_t blocks[48];
    TEST_ASSERT_TRUE(CrealityCfsParser::encodeTag(in, blocks));
    std::vector<uint8_t> dump(1024, 0);
    memcpy(&dump[64], blocks, 48);
    CrealityCfsParser parser;
    SpoolInfo out;
    TEST_ASSERT_TRUE(parser.parseTag({0x04, 0x01}, dump, out));
    TEST_ASSERT_EQUAL_STRING("PETG", out.filament_type.c_str());
    TEST_ASSERT_EQUAL_STRING("#12AB9F", out.color_hex.c_str());
    TEST_ASSERT_EQUAL_STRING("Creality", out.vendor.c_str());
    TEST_ASSERT_EQUAL_FLOAT(215, out.spool_empty_g);
}

int main(int argc, char **argv) {
    UNITY_BEGIN();
    
    RUN_TEST(test_uid_to_hex);
    RUN_TEST(test_bytes_to_hex);
    RUN_TEST(test_parse_empty_tag);
    RUN_TEST(test_parse_uid_only);
    RUN_TEST(test_parse_unknown_format);
    RUN_TEST(test_extract_string);
    RUN_TEST(test_extract_color);
    RUN_TEST(test_large_data);
    RUN_TEST(test_uid_special_chars);
    RUN_TEST(test_encode_parse_roundtrip);
    
    return UNITY_END();
}
