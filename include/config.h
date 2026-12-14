#pragma once

#include <Arduino.h>

// ============================================================================
// SYSTEM-KONFIGURATION
// ============================================================================

// MQTT-Topics
#define MQTT_BASE_TOPIC          "filament-scale"
#define MQTT_STATE_TOPIC         MQTT_BASE_TOPIC "/state"
#define MQTT_CMD_TOPIC           MQTT_BASE_TOPIC "/cmd"
#define MQTT_STATUS_TOPIC        MQTT_BASE_TOPIC "/status"
#define MQTT_DISCOVERY_PREFIX    "homeassistant"

// WLAN-Einstellungen
#define WIFI_CONNECT_TIMEOUT_MS  15000
#define WIFI_RETRY_DELAY_MS      5000

// MQTT-Einstellungen
#define MQTT_RECONNECT_DELAY_MS  5000
#define MQTT_KEEPALIVE_S         30
#define MQTT_BUFFER_SIZE         1024

// Wägelogik
#define SCALE_READ_INTERVAL_MS   100   // Intervall zwischen Wäge-Messungen
#define SCALE_STABLE_WINDOW_MS   1500  // Zeitfenster für Stabilitätserkennung
#define SCALE_STABLE_THRESHOLD_G 1.0   // Schwellwert für stabile Gewichtsanzeige (g)
#define SPOOL_PRESENT_THRESHOLD_G 50.0 // Ab wann eine Spule als "aufgelegt" gilt

// NFC/Einstellungen
#define NFC_READ_INTERVAL_MS     500   // Intervall für NFC-Tag-Scans
#define NFC_MAX_KEY_ATTEMPTS     3     // Maximale Anzahl Key-Versuche

// Standard-Werte
#define DEFAULT_SPOOL_EMPTY_G    200.0 // Standard-Leergewicht einer Spule
#define DEFAULT_CALIBRATION_FACTOR 1.0 // Standard-Kalibrierungsfaktor

// Debug-Ausgaben
#define DEBUG_SERIAL_BAUD        115200
#define DEBUG_ENABLE_RAW_NFC     1   // Raw-Hex-Dump bei unbekannten Tags

// ============================================================================
// NVS (Non-Volatile Storage) KEY-PRÄFIXE
// ============================================================================

#define NVS_NAMESPACE        "filament_scale"
#define NVS_KEY_CALIBRATION  "cal_factor"
#define NVS_KEY_TARE_OFFSET  "tare_offset"
#define NVS_KEY_SPOOL_WEIGHT "spool_empty"

// ============================================================================
// DATENTYPEN
// ============================================================================

enum class SystemState {
    BOOTING,
    WIFI_CONNECTING,
    MQTT_CONNECTING,
    IDLE,
    SPOOL_DETECTED,
    ERROR
};

enum class ScaleState {
    EMPTY,
    STABLE,
    UNSTABLE
};

struct SpoolInfo {
    String filament_type = "unknown";
    String color_hex = "#FFFFFF";
    String vendor = "unknown";
    String tag_uid = "";
    float spool_empty_g = DEFAULT_SPOOL_EMPTY_G;
    bool valid = false;
};

struct WeightData {
    float gross_g = 0.0f;
    float net_g = 0.0f;
    bool stable = false;
    bool spool_present = false;
};
