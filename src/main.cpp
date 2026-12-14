#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "pins.h"
#include "secrets.h"
#include "ScaleManager.h"
#include "NfcManager.h"
#include "CrealityCfsParser.h"
#include "MqttManager.h"
#include "Pn532Manager.h"
#include "WebUi.h"

// Globale Objekte
ScaleManager scaleManager;
CrealityCfsParser cfsParser;
MqttManager mqttManager;

// State-Machine
SystemState currentState = SystemState::BOOTING;
unsigned long lastStateChange = 0;
unsigned long lastScaleUpdate = 0;
unsigned long lastNfcUpdate = 0;

Pn532Manager nfc;
SpoolInfo currentSpool;          // zuletzt gelesene Spule (leer = kein Tag)
WebUi webUi(scaleManager, nfc, cfsParser, currentSpool);
String lastTagUid;

// Forward declarations
void handleMqttCommand(const char* topic, const uint8_t* payload, unsigned int length);
void updateStateMachine();
void publishStateIfChanged();

void setup() {
    // Serial initialisieren
    Serial.begin(DEBUG_SERIAL_BAUD);
    delay(1000);
    
    Serial.println("\n");
    Serial.println("==========================================");
    Serial.println("  Smart Filament Scale");
    Serial.println("  ESP32 + HX711 + NFC + MQTT");
    Serial.println("==========================================\n");
    
    // State-Machine starten
    currentState = SystemState::BOOTING;
    lastStateChange = millis();
    
    // ScaleManager initialisieren
    if (!scaleManager.begin()) {
        Serial.println("[ERROR] ScaleManager initialisierung fehlgeschlagen!");
        currentState = SystemState::ERROR;
        return;
    }
    
    if (!nfc.begin()) {
        Serial.println("[WARN] NFC nicht verfügbar - Waage läuft ohne Tag-Funktionen");
    }

    // WLAN verbinden
    currentState = SystemState::WIFI_CONNECTING;
    if (!mqttManager.connectWiFi(WIFI_SSID, WIFI_PASSWORD)) {
        Serial.println("[ERROR] WLAN-Verbindung fehlgeschlagen!");
        currentState = SystemState::ERROR;
        return;
    }
    
    mqttManager.begin(MQTT_SERVER, MQTT_PORT, MQTT_USER, MQTT_PASSWORD);
    mqttManager.setCommandCallback(handleMqttCommand);
    webUi.begin();
    Serial.printf("[WEB] http://%s/\n", WiFi.localIP().toString().c_str());

    // MQTT verbinden
    currentState = SystemState::MQTT_CONNECTING;
    if (!mqttManager.connectMQTT()) {
        Serial.println("[WARN] MQTT-Verbindung fehlgeschlagen, starte Reconnect...");
        // Wir fahren trotzdem fort und versuchen später erneut
    }
    
    currentState = SystemState::IDLE;
    Serial.println("[INFO] Setup abgeschlossen\n");
}

void loop() {
    unsigned long now = millis();
    
    // State-Machine aktualisieren
    updateStateMachine();
    
    // Scale-Updates (non-blocking)
    if (now - lastScaleUpdate >= SCALE_READ_INTERVAL_MS) {
        lastScaleUpdate = now;
        scaleManager.update();
        
        // State publizieren wenn sich etwas geändert hat
        publishStateIfChanged();
    }
    
    // NFC-Updates: neuen Tag erkennen, CFS-Block (Sektor 1) lesen
    if (nfc.available() && now - lastNfcUpdate >= NFC_READ_INTERVAL_MS) {
        lastNfcUpdate = now;
        nfc.update();
        if (nfc.tagDetected()) {
            String uid = CrealityCfsParser::uidToHex(nfc.getUid());
            if (uid != lastTagUid) {
                lastTagUid = uid;
                std::vector<uint8_t> data(1024, 0);
                uint8_t sector = CrealityCfsParser::TAG_FIRST_BLOCK / 4;
                if (nfc.authSector(sector)) {
                    for (size_t b = 0; b < CrealityCfsParser::TAG_BLOCKS; b++) {
                        size_t blk = CrealityCfsParser::TAG_FIRST_BLOCK + b;
                        nfc.readBlock(blk, &data[blk * 16]);
                    }
                }
                cfsParser.parseTag(nfc.getUid(), data, currentSpool);
                Serial.printf("[NFC] Tag %s: %s\n", uid.c_str(), currentSpool.filament_type.c_str());
                if (currentSpool.filament_type != "unknown") {
                    scaleManager.setSpoolEmptyWeight(currentSpool.spool_empty_g);
                }
                currentState = SystemState::SPOOL_DETECTED;
                lastStateChange = now;
            }
        } else if (lastTagUid.length()) {
            lastTagUid = "";
            currentSpool = SpoolInfo();
        }
    }

    // MQTT-Updates
    mqttManager.update();
    webUi.update();
    
    // Kleine Pause um CPU-Last zu reduzieren
    delay(10);
}

void updateStateMachine() {
    unsigned long now = millis();
    
    switch (currentState) {
        case SystemState::BOOTING:
            // Bereits in setup() behandelt
            break;
            
        case SystemState::WIFI_CONNECTING:
            if (mqttManager.isWifiConnected()) {
                currentState = SystemState::MQTT_CONNECTING;
                lastStateChange = now;
            }
            break;
            
        case SystemState::MQTT_CONNECTING:
            if (mqttManager.isConnected()) {
                currentState = SystemState::IDLE;
                lastStateChange = now;
                Serial.println("[STATE] -> IDLE");
            }
            break;
            
        case SystemState::IDLE:
            // Auf Events warten
            break;
            
        case SystemState::SPOOL_DETECTED:
            // Nach einer Weile zurück zu IDLE
            if (now - lastStateChange > 5000) {
                currentState = SystemState::IDLE;
                lastStateChange = now;
            }
            break;
            
        case SystemState::ERROR:
            // Fehler-Zustand: könnte Retry-Logik enthalten
            break;
    }
}

void publishStateIfChanged() {
    static WeightData lastWeightData;
    static SpoolInfo lastSpoolInfo;
    
    WeightData currentWeight = scaleManager.getWeightData();
    
    // Prüfen ob sich etwas geändert hat
    bool weightChanged = (abs(currentWeight.gross_g - lastWeightData.gross_g) > 0.5f);
    bool stableChanged = (currentWeight.stable != lastWeightData.stable);
    bool spoolChanged = (currentWeight.spool_present != lastWeightData.spool_present);
    
    if (weightChanged || stableChanged || spoolChanged) {
        SpoolInfo spoolInfo = currentSpool;
        spoolInfo.spool_empty_g = scaleManager.getSpoolEmptyWeight();
        
        mqttManager.publishState(currentWeight, spoolInfo);
        
        lastWeightData = currentWeight;
    }
}

void handleMqttCommand(const char* topic, const uint8_t* payload, unsigned int length) {
    Serial.printf("[CMD] Topic: %s\n", topic);
    
    // JSON parsen
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload, length);
    
    if (error) {
        Serial.println("[CMD] JSON-Parsing fehlgeschlagen!");
        return;
    }
    
    const char* action = doc["action"];
    
    if (!action) {
        Serial.println("[CMD] Keine Action angegeben!");
        return;
    }
    
    Serial.printf("[CMD] Action: %s\n", action);
    
    if (strcmp(action, "tare") == 0) {
        scaleManager.tare();
        Serial.println("[CMD] Tara ausgeführt");
        
    } else if (strcmp(action, "calibrate") == 0) {
        float known_weight = doc["known_weight_g"] | 0.0f;
        if (known_weight > 0) {
            scaleManager.calibrate(known_weight);
            Serial.println("[CMD] Kalibrierung ausgeführt");
        }
        
    } else if (strcmp(action, "set_spool_weight") == 0) {
        float weight = doc["weight_g"] | 0.0f;
        if (weight > 0) {
            scaleManager.setSpoolEmptyWeight(weight);
            Serial.println("[CMD] Spulen-Leergewicht gesetzt");
        }
        
    } else if (strcmp(action, "reboot") == 0) {
        Serial.println("[CMD] Reboot...");
        delay(1000);
        ESP.restart();
        
    } else {
        Serial.printf("[CMD] Unbekannte Action: %s\n", action);
    }
}
