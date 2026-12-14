#include "CrealityCfsParser.h"
#include <cstring>
#include <cstdio>

CrealityCfsParser::CrealityCfsParser() {
    // Standard-Keys für MIFARE Classic
    _defaultKeys = {
        {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},  // Key A (Standard)
        {0xD3, 0xF7, 0xD3, 0xF7, 0xD3, 0xF7},  // Key B (Madkey)
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00}   // Key A (Null)
    };
}

CrealityCfsParser::~CrealityCfsParser() {
}

bool CrealityCfsParser::parseTag(const std::vector<uint8_t>& uid, 
                                   const std::vector<uint8_t>& data,
                                   SpoolInfo& info) {
    // Initialisiere mit Defaults
    info = SpoolInfo();
    info.valid = false;
    
    // UID extrahieren
    info.tag_uid = uidToHex(uid);
    
    // Wenn keine Daten vorhanden sind, nur UID zurückgeben
    if (data.empty()) {
        info.filament_type = "unknown";
        info.valid = true; // Mindestens UID ist gültig
        return true;
    }
    
    // Versuche bekanntes Format zu erkennen
    if (isCrealityCfsFormat(data)) {
        return parseCrealityCfs(data, info);
    }
    
    // Unbekanntes Format - Fallback
    Serial.println("[CrealityCfsParser] Unbekanntes Tag-Format");
    info.filament_type = "unknown";
    info.valid = true; // UID ist gültig, auch wenn Format unbekannt
    
#ifdef DEBUG_ENABLE_RAW_NFC
    // Raw-Dump für Debugging
    Serial.println("[CrealityCfsParser] Raw-Daten:");
    Serial.println(bytesToHex(data));
#endif
    
    return true;
}

// Layout (ab Block 4 = Offset 64 im 1K-Dump):
//  Block 4: "CFS1" + Filament-Typ (12 Byte, ASCII, 0-aufgefüllt)
//  Block 5: Farbe RGB (3) + Leergewicht g (uint16 BE) + 11 Byte reserviert
//  Block 6: Hersteller (16 Byte, ASCII, 0-aufgefüllt)
static const size_t OFF = CrealityCfsParser::TAG_FIRST_BLOCK * 16;

bool CrealityCfsParser::isCrealityCfsFormat(const std::vector<uint8_t>& data) {
    return data.size() >= OFF + 48 && memcmp(&data[OFF], "CFS1", 4) == 0;
}

bool CrealityCfsParser::parseCrealityCfs(const std::vector<uint8_t>& data, SpoolInfo& info) {
    String type, vendor, color;
    extractString(data, OFF + 4, 12, type);
    extractColorHex(data, OFF + 16, color);
    extractString(data, OFF + 32, 16, vendor);
    info.filament_type = type.length() ? type : String("unknown");
    info.color_hex = color;
    info.vendor = vendor.length() ? vendor : String("unknown");
    info.spool_empty_g = (data[OFF + 19] << 8) | data[OFF + 20];
    info.valid = true;
    return true;
}

bool CrealityCfsParser::encodeTag(const SpoolInfo& info, uint8_t out[48]) {
    memset(out, 0, 48);
    memcpy(out, "CFS1", 4);
    strncpy((char*)out + 4, info.filament_type.c_str(), 12);
    if (info.color_hex.length() != 7 || info.color_hex[0] != '#') return false;
    unsigned rgb = strtoul(info.color_hex.c_str() + 1, nullptr, 16);
    out[16] = rgb >> 16; out[17] = rgb >> 8; out[18] = rgb;
    uint16_t w = (uint16_t)constrain((int)info.spool_empty_g, 0, 65535);
    out[19] = w >> 8; out[20] = w & 0xFF;
    strncpy((char*)out + 32, info.vendor.c_str(), 16);
    return true;
}

String CrealityCfsParser::uidToHex(const std::vector<uint8_t>& uid) {
    String result = "";
    result.reserve(uid.size() * 2);
    
    for (uint8_t byte : uid) {
        char hex[3];
        snprintf(hex, sizeof(hex), "%02X", byte);
        result += hex;
    }
    
    return result;
}

String CrealityCfsParser::bytesToHex(const std::vector<uint8_t>& data) {
    String result = "";
    result.reserve(data.size() * 3);
    
    for (size_t i = 0; i < data.size(); i++) {
        char hex[4];
        snprintf(hex, sizeof(hex), "%02X ", data[i]);
        result += hex;
        
        // Neue Zeile nach 16 Bytes
        if ((i + 1) % 16 == 0) {
            result += "\n";
        }
    }
    
    return result;
}

bool CrealityCfsParser::extractString(const std::vector<uint8_t>& data, 
                                       size_t offset, 
                                       size_t max_len,
                                       String& result) {
    if (offset >= data.size()) {
        return false;
    }
    
    result = "";
    size_t end = min(offset + max_len, data.size());
    
    for (size_t i = offset; i < end; i++) {
        char c = static_cast<char>(data[i]);
        if (c == 0x00 || c == 0xFF) {
            break; // String-Ende
        }
        result += c;
    }
    
    return result.length() > 0;
}

bool CrealityCfsParser::extractColorHex(const std::vector<uint8_t>& data,
                                         size_t offset,
                                         String& result) {
    if (offset + 3 > data.size()) {
        return false;
    }
    
    char hex[8];
    snprintf(hex, sizeof(hex), "#%02X%02X%02X", 
             data[offset], data[offset + 1], data[offset + 2]);
    result = String(hex);
    
    return true;
}
