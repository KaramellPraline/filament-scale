#pragma once

#include <Arduino.h>
#include <vector>
#include "config.h"

// Abstraktes NFC-Interface (konkret: Pn532Manager)
class NfcManager {
public:
    virtual ~NfcManager() = default;

    virtual bool begin() = 0;

    // Non-blocking: sucht Tag, aktualisiert tagDetected()/getUid()
    virtual void update() = 0;

    virtual bool tagDetected() const = 0;
    virtual const std::vector<uint8_t>& getUid() const = 0;

    // MIFARE Classic: Auth + Block lesen/schreiben (Tag muss anliegen)
    virtual bool authenticate(uint8_t block, bool keyB, const uint8_t* key) = 0;
    virtual bool readBlock(uint8_t block, uint8_t* data) = 0;
    virtual bool writeBlock(uint8_t block, const uint8_t* data) = 0;
};
