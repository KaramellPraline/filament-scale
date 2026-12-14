# Architecture: Smart Filament Scale

## Systemübersicht

Die Filament-Wiegeeinheit misst das Gewicht von Filamentspulen und liest NFC-Tags aus, um Filament-Informationen zu identifizieren. Alle Daten werden via MQTT an Home Assistant oder andere Smart-Home-Systeme publiziert.

## Hardware-Komponenten

- **MCU:** ESP32 (DevKit oder S3)
- **Wägezelle:** 5kg Load Cell mit HX711 ADC
- **NFC-Reader:** PN532 (I2C)
- **Optionale Peripherie:** Taster, LED/WS2812B

## Pin-Belegung

### ESP32 DevKit (Standard)
| Funktion | GPIO | Bemerkung |
|----------|------|-----------|
| HX711 DOUT | 26 | Datenleitung Wägezelle |
| HX711 SCK | 27 | Taktleitung Wägezelle |
| NFC SDA | 21 | I2C Daten (PN532) |
| NFC SCL | 22 | I2C Takt (PN532) |
| Button Tara | 0 | Taster zu GND |
| Status LED | 2 | Onboard LED |

### ESP32-S3
| Funktion | GPIO | Bemerkung |
|----------|------|-----------|
| HX711 DOUT | 4 | Datenleitung Wägezelle |
| HX711 SCK | 5 | Taktleitung Wägezelle |
| NFC SDA | 8 | I2C Daten (PN532) |
| NFC SCL | 9 | I2C Takt (PN532) |
| Button Tara | 0 | Taster zu GND |
| Status LED | 2 | Onboard LED |

## Software-Architektur

### Module

1. **ScaleManager** (`src/ScaleManager.{h,cpp}`)
   - Wägezell-Initialisierung (HX711)
   - Gleitender Median-/Mittelwertfilter
   - Stabilitätserkennung
   - Tara & Kalibrierung (NVS-persistiert)
   - Spule-Erkennung

2. **NfcManager** (`src/NfcManager.{h,cpp}`)
   - NFC-Hardware-Abstraktion (`NfcManager`, konkret `Pn532Manager`)
   - Tag-Erkennung (ISO14443A)
   - Authentifizierung
   - Datenblock-Lesen

3. **CrealityCfsParser** (`src/CrealityCfsParser.{h,cpp}`)
   - Reines Byte-Parsing (hardwareunabhängig)
   - Extraktion von Filament-Informationen
   - Fallback für unbekannte Tags
   - Unit-testbar

4. **MqttManager** (`src/MqttManager.{h,cpp}`)
   - MQTT-Verbindung mit Auto-Reconnect
   - LWT (Last Will and Testament)
   - State-Publishing
   - Command-Handling
   - Home Assistant Discovery

5. **main.cpp**
   - Schlanke State-Machine
   - Non-blocking Loop
   - Koordination aller Module

### Datenfluss

```
┌─────────────┐
│   HX711     │
└──────┬──────┘
       │ raw ADC
       ▼
┌─────────────┐
│ScaleManager │◄──── NVS (Kalibrierung, Tara)
└──────┬──────┘
       │ WeightData
       ▼
┌─────────────┐
│  main.cpp   │
└──────┬──────┘
       │
       ├──────────────┐
       ▼              ▼
┌─────────────┐  ┌─────────────┐
│ NfcManager  │  │MqttManager  │
└──────┬──────┘  └──────┬──────┘
       │                 │
       ▼                 ▼
┌──────────────────┐  ┌─────────────┐
│CrealityCfsParser│  │MQTT Broker  │
└──────────────────┘  └─────────────┘
```

## MQTT-Topics

### Publishing
- `<base>/state` - State-JSON bei Änderung
- `<base>/status` - Online/Offline (LWT)
- `homeassistant/...` - Discovery-Configs

### Subscribing
- `<base>/cmd` - Kommandos (tare, calibrate, etc.)

## State-Machine

```
BOOTING
  ↓
WIFI_CONNECTING ──→ ERROR
  ↓
MQTT_CONNECTING ──→ ERROR
  ↓
IDLE ←──────────────┐
  ↓                 │
SPOOL_DETECTED ─────┘
```

## Kalibrierungsablauf

1. **Tara:** Leere Waage → Taster oder MQTT-Command
2. **Kalibrierung:** Bekanntes Gewicht auflegen → MQTT-Command
3. **Speicherung:** Automatisch in NVS

## NFC-Datenformat (Creality CFS)

Das Original-Format ist nicht verifiziert. Der Parser unterstützt:
- Tag-UID (immer verfügbar)
- Eigenes Layout "CFS1" (Sektor 1, Block 4–6), les- und schreibbar, siehe [docs/TAG_FORMAT.md](docs/TAG_FORMAT.md)
- Fallback: Raw-Hex-Dump für Analyse

## Web-UI / NFC-Client

`Pn532Manager` (Adafruit PN532, I2C) erkennt Tags in `loop()`. Neuer Tag → Sektor 1 lesen →
`CrealityCfsParser` → `currentSpool` (MQTT-State, Leergewicht). `WebUi` (Arduino `WebServer`, Port 80,
HTML in `include/web_ui.h`) bietet Lesen/Schreiben/Datenbank/Parser; Schreibzugriffe auf Block 0 und
Sector-Trailer sind im Treiber gesperrt.

## Build & Flash

```bash
# ESP32 DevKit
pio run -e esp32dev -t upload

# ESP32-S3
pio run -e esp32-s3 -t upload

# Unit-Tests
pio test -e native
```

## Konfiguration

1. `include/secrets.h.example` → `include/secrets.h` kopieren
2. WLAN- und MQTT-Zugangsdaten eintragen
3. Ggf. Pin-Belegung in `include/pins.h` anpassen
4. Feature-Flags in `include/pins.h` aktivieren/deaktivieren
