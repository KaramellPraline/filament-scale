#include "Pn532Manager.h"
#include "pins.h"
#include <Wire.h>

static const uint8_t KEYS[][6] = {
    {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
    {0xD3, 0xF7, 0xD3, 0xF7, 0xD3, 0xF7},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5},
};
static const size_t KEY_COUNT = sizeof(KEYS) / sizeof(KEYS[0]);

Pn532Manager::Pn532Manager() : _nfc(-1, -1, &Wire) {}

bool Pn532Manager::begin() {
    Wire.begin(PIN_NFC_SDA, PIN_NFC_SCL);
    _nfc.begin();
    uint32_t ver = _nfc.getFirmwareVersion();
    if (!ver) {
        Serial.println("[NFC] PN532 nicht gefunden (I2C-Modus/Verkabelung prüfen)");
        return _ok = false;
    }
    Serial.printf("[NFC] PN532 FW %u.%u\n", (ver >> 16) & 0xFF, (ver >> 8) & 0xFF);
    _nfc.SAMConfig();
    return _ok = true;
}

void Pn532Manager::update() {
    if (!_ok) return;
    uint8_t uid[7];
    uint8_t len = 0;
    if (_nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &len, 30)) {
        _uid.assign(uid, uid + len);
        _present = true;
        _misses = 0;
    } else if (_present && ++_misses >= 3) {
        _present = false;
        _uid.clear();
    }
}

bool Pn532Manager::authenticate(uint8_t block, bool keyB, const uint8_t* key) {
    if (!_ok || _uid.empty()) return false;
    return _nfc.mifareclassic_AuthenticateBlock(_uid.data(), _uid.size(), block,
                                                keyB ? 1 : 0, const_cast<uint8_t*>(key));
}

bool Pn532Manager::readBlock(uint8_t block, uint8_t* data) {
    return _ok && _nfc.mifareclassic_ReadDataBlock(block, data);
}

bool Pn532Manager::writeBlock(uint8_t block, const uint8_t* data) {
    // Block 0 (Hersteller) und Sector-Trailer nie beschreiben
    if (!_ok || block == 0 || (block % 4) == 3) return false;
    return _nfc.mifareclassic_WriteDataBlock(block, const_cast<uint8_t*>(data));
}

// Auth wird nach fehlgeschlagenem Versuch ungültig: Tag neu selektieren
bool Pn532Manager::authSector(uint8_t sector) {
    uint8_t block = sector * 4;
    for (size_t k = 0; k < KEY_COUNT; k++) {
        if (authenticate(block, false, KEYS[k])) return true;
        // Neu selektieren, sonst schlagen Folgeversuche fehl
        uint8_t uid[7], len = 0;
        if (!_nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &len, 50)) return false;
    }
    return false;
}

bool Pn532Manager::dump(std::vector<uint8_t>& out, std::array<bool, 16>& sectorOk) {
    out.assign(1024, 0);
    sectorOk.fill(false);
    if (!_ok || !_present) return false;
    bool any = false;
    for (uint8_t s = 0; s < 16; s++) {
        if (!authSector(s)) continue;
        bool ok = true;
        for (uint8_t b = 0; b < 3 && ok; b++) {
            ok = readBlock(s * 4 + b, &out[(s * 4 + b) * 16]);
        }
        sectorOk[s] = ok;
        any = any || ok;
    }
    return any;
}
