#pragma once

#include <Arduino.h>
#include <vector>
#include <array>
#include "config.h"

class CrealityCfsParser {
public:
    CrealityCfsParser();
    ~CrealityCfsParser();
    
    // Haupt-Parsing-Methode
    bool parseTag(const std::vector<uint8_t>& uid, 
                   const std::vector<uint8_t>& data,
                   SpoolInfo& info);
    
    // Helper für UID-Konvertierung
    static String uidToHex(const std::vector<uint8_t>& uid);
    static String bytesToHex(const std::vector<uint8_t>& data);
    
    // Schreib-Layout (Sektor 1, Block 4-6, 48 Byte) aus SpoolInfo erzeugen.
    // Provisorisches Format "CFS1", siehe docs/TAG_FORMAT.md
    static constexpr size_t TAG_FIRST_BLOCK = 4;
    static constexpr size_t TAG_BLOCKS = 3;
    static bool encodeTag(const SpoolInfo& info, uint8_t out[48]);

    // Feature-Flags für zukünftige Formate
    void addKnownFormat(const String& format_id);
    
private:
    std::vector<String> _knownFormats;
    std::vector<std::array<uint8_t, 6>> _defaultKeys;
    
    // Interne Parsing-Methoden
    bool isCrealityCfsFormat(const std::vector<uint8_t>& data);
    bool parseCrealityCfs(const std::vector<uint8_t>& data, SpoolInfo& info);
    
    // Helper für String-Extraktion
    bool extractString(const std::vector<uint8_t>& data, 
                       size_t offset, 
                       size_t max_len,
                       String& result);
    
    bool extractColorHex(const std::vector<uint8_t>& data,
                         size_t offset,
                         String& result);
};
