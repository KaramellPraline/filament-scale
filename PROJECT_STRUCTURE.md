# Filament Scale - Project Structure

```
filament-scale/
├── include/
│   ├── config.h              # System-Konfiguration
│   ├── pins.h                # Pin-Belegung
│   ├── web_ui.h              # Web-Oberfläche (HTML in PROGMEM)
│   └── secrets.h.example     # Secrets Template
├── docs/
│   ├── TAG_FORMAT.md         # Tag-Layout CFS1
│   └── TAG_FORMAT_RESEARCH.md # Recherche zum Original-Format
├── src/
│   ├── main.cpp              # Hauptprogramm & State-Machine
│   ├── ScaleManager.h/cpp    # Wägelogik
│   ├── NfcManager.h          # NFC Interface (abstrakt)
│   ├── Pn532Manager.h/cpp    # PN532-Treiber (I2C, MIFARE Classic)
│   ├── WebUi.h/cpp           # Web-Server + HTTP-API (Tag-Editor)
│   ├── CrealityCfsParser.h/cpp # NFC Tag Parsing
│   └── MqttManager.h/cpp     # MQTT & WiFi
├── test/
│   └── test_cfs_parser/
│       └── test_main.cpp     # Unit-Tests
├── platformio.ini             # PlatformIO Konfiguration
├── .gitignore                # Git Ignore Rules
├── LICENSE                   # MIT License
├── README.md                 # Hauptdokumentation
├── ARCHITECTURE.md           # Technische Architektur
└── QUICKSTART.md             # Schnellstart-Anleitung
```

## Module-Übersicht

### Core Modules

| Modul | Dateien | Verantwortung |
|-------|---------|---------------|
| **ScaleManager** | ScaleManager.h/cpp | HX711 Wägung, Filter, Kalibrierung |
| **NfcManager** | NfcManager.h | Abstraktes NFC-Interface |
| **CrealityCfsParser** | CrealityCfsParser.h/cpp | NFC Tag Daten-Parsing |
| **MqttManager** | MqttManager.h/cpp | MQTT, WiFi, Home Assistant |
| **main** | main.cpp | State-Machine, Orchestrierung |

### Konfiguration

| Datei | Zweck |
|-------|-------|
| config.h | System-Parameter, Topics, Schwellwerte |
| pins.h | GPIO-Zuweisung, Feature-Flags |
| secrets.h | WLAN/MQTT Credentials (nicht im Git!) |
| platformio.ini | Build-Environments, Libraries |

## Datenfluss

```
HX711 ──→ ScaleManager ──→ main.cpp ──→ MqttManager ──→ MQTT Broker
              ↓                              ↓
         NVS Storage              Home Assistant
              
NFC Reader ──→ NfcManager ──→ CrealityCfsParser ──→ SpoolInfo
```

## Build-Environments

| Environment | Board | Verwendung |
|-------------|-------|-----------|
| esp32dev | ESP32 DevKit | Standard ESP32 |
| esp32-s3 | ESP32-S3 | Neuere ESP32-Variante |
| native | - | Unit-Tests (keine Hardware) |

## Dependencies

```ini
bogde/HX711@^0.7.5           # Wägezellen-ADC
bblanchon/ArduinoJson@^7.0.0  # JSON Parsing
knolleary/PubSubClient@^2.8   # MQTT Client
miguelbalboa/MFRC522@^1.4.10  # RC522 NFC (optional)
adafruit/Adafruit PN532@^1.2.4 # PN532 NFC
adafruit/Adafruit NeoPixel@^1.12.0 # WS2812B LED
```

## Development Workflow

1. **Konfiguration anpassen**
   - `include/secrets.h` erstellen
   - `include/pins.h` prüfen

2. **Kompilieren**
   ```bash
   pio run -e esp32dev
   ```

3. **Flashen**
   ```bash
   pio run -e esp32dev -t upload
   ```

4. **Monitor**
   ```bash
   pio device monitor
   ```

5. **Tests**
   ```bash
   pio test -e native
   ```

## Extension Points

### Weiteren NFC-Reader (z. B. RC522) ergänzen

Neue Klasse von `NfcManager` ableiten (siehe `Pn532Manager`) und in `main.cpp`/`WebUi` einsetzen.

### Custom Parser

```cpp
// In CrealityCfsParser::parseTag()
if (isMyCustomFormat(data)) {
    return parseMyCustomFormat(data, info);
}
```

## Testing

```bash
# Alle Tests
pio test -e native

# Spezifischer Test
pio test -e native -f test_cfs_parser

#Verbose
pio test -e native -v
```

## Performance

- **Sample Rate:** ~10 Hz (konfigurierbar)
- **Filter:** Median (10 Samples)
- **Stabilität:** 1.5s Fenster
- **NFC Scan:** 500ms Intervall
- **MQTT Keepalive:** 30s

## Security Notes

⚠️ **Wichtig:**
- `secrets.h` niemals ins Git committen
- `.gitignore` enthält `secrets.h`
- MQTT mit Username/Password absichern
- Optional: TLS für MQTT verwenden

## License

MIT License - siehe LICENSE Datei
