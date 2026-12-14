# Smart Filament Scale

Ein intelligentes Wägesystem für 3D-Druck-Filament mit NFC-Tag-Erkennung und MQTT-Integration.
Die Waage ist zugleich NFC-Client: Über die eingebaute Web-Oberfläche lassen sich Spulen-Tags
lesen, beschreiben und verwalten – ohne separaten PC-Dienst (ersetzt das frühere Repo `cfs-nfc-tools`).

## Features

- ⚖️ **Präzise Wägung** mit HX711 und 5kg Load Cell
- 📡 **NFC-Tag-Erkennung** (PN532, MIFARE Classic): erkannte Spule setzt automatisch das Leergewicht
- ✍️ **Tag-Editor im Browser**: Tags lesen, schreiben, Hex-Dump, Parser, Tag-Datenbank (LittleFS)
- 🌐 **MQTT-Integration** für Smart-Home-Systeme
- 🏠 **Home Assistant Discovery** (automatisch)
- 💾 **Persistente Kalibrierung** (NVS)
- 🔄 **Auto-Reconnect** für WLAN und MQTT
- 📊 **Stabilitätserkennung** für genaue Messungen

## Hardware

### Komponenten

- ESP32 DevKit oder ESP32-S3
- HX711 Wägezellen-ADC
- 5kg Load Cell (Wägezelle)
- PN532 NFC-Reader (I2C-Modus)
- Optional: Taster, LED/WS2812B

### Verdrahtung

#### ESP32 DevKit

| Komponente | Pin | GPIO |
|------------|-----|------|
| HX711 DOUT | Daten | GPIO 26 |
| HX711 SCK | Takt | GPIO 27 |
| PN532 SDA | I2C Data | GPIO 21 |
| PN532 SCL | I2C Clock | GPIO 22 |
| Button | Tara | GPIO 0 |
| LED | Status | GPIO 2 |

#### ESP32-S3

| Komponente | Pin | GPIO |
|------------|-----|------|
| HX711 DOUT | Daten | GPIO 4 |
| HX711 SCK | Takt | GPIO 5 |
| PN532 SDA | I2C Data | GPIO 8 |
| PN532 SCL | I2C Clock | GPIO 9 |
| Button | Tara | GPIO 0 |
| LED | Status | GPIO 2 |

## Installation

### 1. Repository klonen

```bash
git clone https://github.com/KaramellPraline/filament-scale.git
cd filament-scale
```

### 2. Konfiguration

```bash
# Secrets-Datei erstellen
cp include/secrets.h.example include/secrets.h
nano include/secrets.h
```

Fügen Sie Ihre Zugangsdaten ein:
```c
#define WIFI_SSID       "Ihr_WLAN_Name"
#define WIFI_PASSWORD   "Ihr_WLAN_Passwort"
#define MQTT_SERVER     "192.168.1.100"  // Ihre MQTT-Server-IP
#define MQTT_USER       "mqtt_benutzer"
#define MQTT_PASSWORD   "mqtt_passwort"
#define DEVICE_ID       "filament_scale_01"
```

### 3. Kompilieren und Hochladen

```bash
# Für ESP32 DevKit
pio run -e esp32dev -t upload

# Für ESP32-S3
pio run -e esp32-s3 -t upload

# Serial Monitor
pio device monitor
```

## Web-Oberfläche (Tag-Editor)

Nach dem Start ist die Waage unter `http://<IP der Waage>/` erreichbar (IP im Serial-Monitor).

- **Waage:** Netto-/Brutto-Gewicht, Stabilität, erkannter Tag, Tara
- **Tag lesen:** Tag auflegen → Typ, Farbe, Hersteller, Leergewicht, UID und Hex-Dump; Werte landen im Formular
- **Tag schreiben:** Formular ausfüllen → auf aufgelegten Tag schreiben (Format: [docs/TAG_FORMAT.md](docs/TAG_FORMAT.md))
- **Tag-Datenbank:** Einträge speichern/laden/löschen (`/tags.json` im Flash)
- **Parser:** Hex-Dump einfügen und dekodieren

Die UI hat **keine Authentifizierung** – nur im vertrauenswürdigen Heimnetz betreiben.

### HTTP-API

| Methode | Pfad | Zweck |
|---|---|---|
| GET | `/api/status` | Gewicht, Tag-Status, aktuelle Spule |
| POST | `/api/nfc/read` | Tag komplett lesen (Hex-Dump + Parser) |
| POST | `/api/nfc/write` | JSON `{filament_type,color_hex,vendor,spool_empty_g}` auf Tag schreiben |
| POST | `/api/parse` | JSON `{hex}` dekodieren |
| GET/POST/DELETE | `/api/tags` | Tag-Datenbank (`?uid=` beim Löschen) |
| POST | `/api/scale/tare` | Tara |

## Konfiguration

### Pin-Belegung anpassen

Bearbeiten Sie `include/pins.h` für Ihre Hardware:

```c
#define PIN_HX711_DOUT    26  // GPIO für HX711 Daten
#define PIN_HX711_SCK     27  // GPIO für HX711 Takt
#define PIN_NFC_SDA       21  // I2C SDA
#define PIN_NFC_SCL       22  // I2C SCL
```

### Feature-Flags

In `include/pins.h`:

```c
#define ENABLE_BUTTON_TARE   1   // Hardware-Taster aktivieren
#define ENABLE_STATUS_LED    1   // Status-LED aktivieren
#define ENABLE_WS2812B       0   // WS2812B statt Onboard-LED
```

## Verwendung

### Kalibrierung

1. **Tara (Nullabgleich):**
   - Leere Waage
   - Sende MQTT-Befehl: `{"action": "tare"}`
   - Oder: Drücke Taster (falls aktiviert)

2. **Kalibrierung:**
   - Lege bekanntes Gewicht auf die Waage (z.B. 500g)
   - Sende MQTT-Befehl: `{"action": "calibrate", "known_weight_g": 500.0}`

3. **Spulen-Leergewicht setzen:**
   - Sende MQTT-Befehl: `{"action": "set_spool_weight", "weight_g": 200.0}`

### MQTT-Befehle

**Tara:**
```json
{"action": "tare"}
```

**Kalibrierung:**
```json
{"action": "calibrate", "known_weight_g": 500.0}
```

**Spulen-Leergewicht:**
```json
{"action": "set_spool_weight", "weight_g": 195.0}
```

**Reboot:**
```json
{"action": "reboot"}
```

### MQTT-Topics

- **State:** `filament-scale/state`
- **Commands:** `filament-scale/cmd`
- **Status:** `filament-scale/status`

### State-Payload Beispiel

```json
{
  "weight_gross_g": 842.5,
  "weight_net_g": 642.5,
  "spool_empty_g": 200.0,
  "filament_type": "PLA",
  "color_hex": "#FF0000",
  "vendor": "Creality",
  "tag_uid": "04A1B2C3D4",
  "spool_present": true,
  "stable": true
}
```

## Home Assistant Integration

Nach dem ersten Verbinden werden automatisch Discovery-Configs gesendet:

- **Sensor:** Filament Weight (Gross)
- **Sensor:** Filament Type
- **Binary Sensor:** Spool Present
- **Sensor:** Weight (Net)

Die Sensoren erscheinen automatisch in Home Assistant.

## Unit-Tests

```bash
# Alle Tests ausführen
pio test -e native

# Spezifischen Test
pio test -e native -f test_cfs_parser
```

## Architektur

Siehe [ARCHITECTURE.md](ARCHITECTURE.md) für detaillierte Informationen.

## Troubleshooting

### Waage zeigt keine Werte

1. Pin-Belegung prüfen (`include/pins.h`)
2. HX711 Verkabelung kontrollieren
3. Kalibrierung durchführen

### NFC wird nicht erkannt

1. I2C-Adresse prüfen (Standard: 0x24)
2. PN532-DIP-Schalter auf I2C stellen
3. I2C-Scanner Sketch verwenden
4. Verkabelung kontrollieren (SDA/SCL nicht vertauscht?)

### MQTT-Verbindung schlägt fehl

1. Broker-IP und Port in `secrets.h` prüfen
2. Firewall-Regeln kontrollieren
3. MQTT-Broker-Logs prüfen

### WLAN-Verbindung instabil

1. WLAN-Stärke prüfen (RSSI im Serial-Monitor)
2. Kanal-Konfiguration am Router
3. Stromversorgung prüfen (ESP32 kann viel Strom ziehen)

## Lizenz

MIT License - siehe LICENSE Datei

## Contributing

Pull Requests sind willkommen! Für größere Änderungen bitte zuerst ein Issue öffnen.

## Support

Bei Fragen oder Problemen:
- GitHub Issues: [Repository Issues](https://github.com/KaramellPraline/filament-scale/issues)
- Diskussionen: [GitHub Discussions](https://github.com/KaramellPraline/filament-scale/discussions)

## Acknowledgments

- [PlatformIO](https://platformio.org/) - Platform
- [ArduinoJson](https://arduinojson.org/) - JSON Library
- [HX711 Library](https://github.com/bogde/HX711) - Load Cell Support
- [PubSubClient](https://github.com/knolleary/pubsubclient) - MQTT Client
