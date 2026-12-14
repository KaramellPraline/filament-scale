#pragma once

#include <Arduino.h>
#include <vector>
#include "config.h"

// Abstraktes NFC-Interface (für PN532 oder RC522)
class NfcManager {
public:
    virtual ~NfcManager() = default;
    
    // Initialisierung
    virtual bool begin() = 0;
    
    // Haupt-Update-Methode (non-blocking)
    virtual void update() = 0;
    
    // Tag erkannt?
    virtual bool tagDetected() const = 0;
    virtual String getTagUID() const = 0;
    virtual std::vector<uint8_t> getTagData() const = 0;
    
    // Authentifizierung
    virtual bool authenticate(uint8_t key_num, const uint8_t* key) = 0;
    
    // Daten lesen
    virtual bool readBlock(uint8_t block_num, uint8_t* data, size_t len) = 0;
    virtual bool writeBlock(uint8_t block_num, const uint8_t* data, size_t len) = 0;
    
    // Reset
    virtual void reset() = 0;
};
