# Filament Scale - Quick Start Guide

## Schnellstart in 5 Minuten

### 1. Hardware vorbereiten

```
ESP32 DevKit
├── HX711 (GPIO 26, 27)
├── PN532 NFC (I2C: GPIO 21, 22)
└── Optional: Button (GPIO 0), LED (GPIO 2)
```

### 2. Konfiguration

```bash
# Secrets kopieren und bearbeiten
cp include/secrets.h.example include/secrets.h
nano include/secrets.h
```

Eintragen:
- `WIFI_SSID` - Ihr WLAN
- `WIFI_PASSWORD` - WLAN Passwort
- `MQTT_SERVER` - MQTT Broker IP
- `MQTT_USER` / `MQTT_PASSWORD` - MQTT Credentials
- `DEVICE_ID` - Eindeutige Geräte-ID

### 3. Kompilieren & Flashen

```bash
# ESP32 DevKit
pio run -e esp32dev -t upload

# ESP32-S3  
pio run -e esp32-s3 -t upload

# Serial Monitor
pio device monitor
```

### 4. Kalibrierung

Via MQTT oder Serial:

```bash
# Tara (leere Waage)
mosquitto_pub -h <broker> -t filament-scale/cmd -m '{"action":"tare"}'

# Kalibrierung (500g Gewicht)
mosquitto_pub -h <broker> -t filament-scale/cmd -m '{"action":"calibrate","known_weight_g":500.0}'
```

### 5. Testen

```bash
# MQTT subscribe
mosquitto_sub -h <broker> -t filament-scale/state -v

# Erwartete Ausgabe:
# {"weight_gross_g":0.0,"weight_net_g":-200.0,...}
```

## Home Assistant Integration

Nach dem Booten erscheinen die Sensoren automatisch:

- **Sensor:** Filament Weight (Gross)
- **Sensor:** Filament Type  
- **Binary Sensor:** Spool Present

## Troubleshooting

| Problem | Lösung |
|---------|--------|
| Waage zeigt 0 | Kalibrierung durchführen |
| NFC nicht erkannt | I2C-Adresse prüfen (0x24) |
| MQTT connect failed | Secrets.h prüfen |
| WLAN instabil | RSSI prüfen, Kanal wechseln |

## Weitere Informationen

- [ARCHITECTURE.md](ARCHITECTURE.md) - Technische Details
- [README.md](README.md) - Vollständige Dokumentation
