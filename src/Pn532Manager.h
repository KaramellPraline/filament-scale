#pragma once

#include <Adafruit_PN532.h>
#include <array>
#include <vector>
#include "NfcManager.h"

// PN532 per I2C, MIFARE Classic 1K
class Pn532Manager : public NfcManager {
public:
    Pn532Manager();
    bool begin() override;
    void update() override;
    bool tagDetected() const override { return _present; }
    const std::vector<uint8_t>& getUid() const override { return _uid; }
    bool authenticate(uint8_t block, bool keyB, const uint8_t* key) override;
    bool readBlock(uint8_t block, uint8_t* data) override;
    bool writeBlock(uint8_t block, const uint8_t* data) override;

    bool available() const { return _ok; }

    // Liest alle Datenblöcke (Trailer = 0x00) in 1024 Byte. Pro Sektor wird jeder
    // Standard-Key probiert. sectorOk[s] zeigt, ob Sektor s lesbar war.
    bool dump(std::vector<uint8_t>& out, std::array<bool, 16>& sectorOk);

    // Sektor mit einem der Standard-Keys authentifizieren
    bool authSector(uint8_t sector);

private:
    Adafruit_PN532 _nfc;
    bool _ok = false;
    bool _present = false;
    uint8_t _misses = 0;
    std::vector<uint8_t> _uid;

};
