#include "CrealityCfsParser.h"
#include <ArduinoJson.h>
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

bool CrealityCfsParser::isCrealityCfsFormat(const std::vector<uint8_t>& data) {
    // TODO: Echtes Creality CFS Format analysieren
    // Für jetzt: Prüfe auf Mindestgröße und bekannte Marker
    if (data.size() < 16) {
        return false;
    }
    
    // Suche nach "CFS" oder anderen Markern
    // Diese Logik muss später an das echte Format angepasst werden
    return false; // vorerst: alles als unbekannt behandeln
}

bool CrealityCfsParser::parseCrealityCfs(const std::vector<uint8_t>& data, SpoolInfo& info) {
    // TODO: Echtes Parsing einbauen wenn Format bekannt
    // Für jetzt: Fallback auf unbekannten Typ
    info.filament_type = "unknown";
    info.valid = true;
    return false;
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
    if (offset + 3 >= data.size()) {
        return false;
    }
    
    char hex[7];
    snprintf(hex, sizeof(hex), "#%02X%02X%02X", 
             data[offset], data[offset + 1], data[offset + 2]);
    result = String(hex);
    
    return true;
}
