#include "MqttManager.h"
#include <ArduinoJson.h>
#include "secrets.h"

MqttManager::MqttManager() 
    : _baseTopic(MQTT_BASE_TOPIC)
    , _stateTopic(MQTT_STATE_TOPIC)
    , _cmdTopic(MQTT_CMD_TOPIC)
    , _statusTopic(MQTT_STATUS_TOPIC) {
}

MqttManager::~MqttManager() {
    disconnectMQTT();
    disconnectWiFi();
}

bool MqttManager::begin(const char* server, uint16_t port, 
                        const char* user, const char* pass) {
    _user = user ? user : "";
    _pass = pass ? pass : "";
    _mqttClient.setClient(_wifiClient);
    _mqttClient.setServer(server, port);
    _mqttClient.setCallback([this](char* topic, byte* payload, unsigned int length) {
        handleMqttMessage(topic, payload, length);
    });
    _mqttClient.setBufferSize(MQTT_BUFFER_SIZE);
    _mqttClient.setKeepAlive(MQTT_KEEPALIVE_S);
    
    Serial.println("[MqttManager] Initialisiert");
    return true;
}

void MqttManager::update() {
    // MQTT-Loop处理 (non-blocking)
    if (_mqttClient.connected()) {
        _mqttClient.loop();
    }
}

bool MqttManager::isConnected() const {
    return _mqttClient.connected();
}

bool MqttManager::isWifiConnected() const {
    return (WiFi.status() == WL_CONNECTED);
}

bool MqttManager::connectWiFi(const char* ssid, const char* password) {
    Serial.printf("[MqttManager] Verbinde mit WLAN: %s\n", ssid);
    
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > WIFI_CONNECT_TIMEOUT_MS) {
            Serial.println("[MqttManager] WLAN-Timeout!");
            return false;
        }
        delay(100);
    }
    
    Serial.println("[MqttManager] WLAN verbunden");
    Serial.printf("[MqttManager] IP: %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("[MqttManager] RSSI: %d dBm\n", WiFi.RSSI());
    
    return true;
}

void MqttManager::disconnectWiFi() {
    WiFi.disconnect();
    Serial.println("[MqttManager] WLAN getrennt");
}

bool MqttManager::connectMQTT() {
    if (_mqttClient.connected()) {
        return true;
    }
    
    Serial.println("[MqttManager] Verbinde mit MQTT...");
    
    // Verbindung mit Credentials versuchen
    bool connected = false;
    
    const char* user = _user.length() ? _user.c_str() : nullptr;
    const char* pass = _user.length() ? _pass.c_str() : nullptr;
    if (_mqttClient.connect(DEVICE_ID, user, pass, _statusTopic.c_str(), 0, true, "offline")) {
        connected = true;
    }
    
    if (connected) {
        Serial.println("[MqttManager] MQTT verbunden");
        
        // Online-Status publizieren
        publishStatus(true);
        
        // Command-Topic abonnieren
        _mqttClient.subscribe(_cmdTopic.c_str());
        
        // Discovery publizieren
        publishDiscovery();
        
        return true;
    } else {
        Serial.printf("[MqttManager] MQTT-Verbindung fehlgeschlagen, state=%d\n", 
                      _mqttClient.state());
        return false;
    }
}

void MqttManager::disconnectMQTT() {
    if (_mqttClient.connected()) {
        publishStatus(false);
        _mqttClient.disconnect();
    }
    Serial.println("[MqttManager] MQTT getrennt");
}

void MqttManager::setWill(const char* topic, const char* payload, bool retained) {
    // PubSubClient setzt das LWT nur in connect(); Status-Topic wird dort verwendet
    (void)topic; (void)payload; (void)retained;
}

bool MqttManager::publishState(const WeightData& weight, const SpoolInfo& spool) {
    if (!_mqttClient.connected()) {
        return false;
    }
    
    // JSON erstellen
    JsonDocument doc;
    doc["weight_gross_g"] = weight.gross_g;
    doc["weight_net_g"] = weight.net_g;
    doc["spool_empty_g"] = spool.spool_empty_g;
    doc["filament_type"] = spool.filament_type;
    doc["color_hex"] = spool.color_hex;
    doc["vendor"] = spool.vendor;
    doc["tag_uid"] = spool.tag_uid;
    doc["spool_present"] = weight.spool_present;
    doc["stable"] = weight.stable;
    
    String payload;
    serializeJson(doc, payload);
    
    bool success = _mqttClient.publish(_stateTopic.c_str(), payload.c_str(), true);
    
    if (success) {
        Serial.println("[MqttManager] State publiziert");
    } else {
        Serial.println("[MqttManager] State-Publish fehlgeschlagen");
    }
    
    return success;
}

bool MqttManager::publishStatus(bool online) {
    if (!_mqttClient.connected()) {
        return false;
    }
    
    bool success = _mqttClient.publish(_statusTopic.c_str(), 
                                        online ? "online" : "offline", 
                                        true);
    
    if (success) {
        Serial.printf("[MqttManager] Status: %s\n", online ? "online" : "offline");
    }
    
    return success;
}

bool MqttManager::publishDiscovery() {
    if (!_mqttClient.connected()) {
        return false;
    }
    
    // Home Assistant Discovery für Sensoren
    // Beispiel: Gewicht (Brutto)
    {
        String discovery_topic = String(MQTT_DISCOVERY_PREFIX "/sensor/" DEVICE_ID "/weight_gross/config");
        
        JsonDocument doc;
        doc["name"] = "Filament Weight (Gross)";
        doc["unique_id"] = String(DEVICE_ID "_weight_gross");
        doc["state_topic"] = _stateTopic;
        doc["value_template"] = "{{ value_json.weight_gross_g }}";
        doc["unit_of_measurement"] = "g";
        doc["device_class"] = "weight";
        doc["icon"] = "mdi:scale";
        
        String payload;
        serializeJson(doc, payload);
        
        _mqttClient.publish(discovery_topic.c_str(), payload.c_str(), true);
        Serial.printf("[MqttManager] Discovery: %s\n", discovery_topic.c_str());
    }
    
    // Beispiel: Filament-Typ (Sensor)
    {
        String discovery_topic = String(MQTT_DISCOVERY_PREFIX "/sensor/" DEVICE_ID "/filament_type/config");
        
        JsonDocument doc;
        doc["name"] = "Filament Type";
        doc["unique_id"] = String(DEVICE_ID "_filament_type");
        doc["state_topic"] = _stateTopic;
        doc["value_template"] = "{{ value_json.filament_type }}";
        doc["icon"] = "mdi:palette";
        
        String payload;
        serializeJson(doc, payload);
        
        _mqttClient.publish(discovery_topic.c_str(), payload.c_str(), true);
        Serial.printf("[MqttManager] Discovery: %s\n", discovery_topic.c_str());
    }
    
    Serial.println("[MqttManager] Discovery completed");
    return true;
}

void MqttManager::handleMqttMessage(char* topic, byte* payload, unsigned int length) {
    Serial.printf("[MqttManager] Message empfangen: %s\n", topic);
    
    if (_commandCallback) {
        _commandCallback(topic, payload, length);
    }
}

bool MqttManager::ensureConnected() {
    // WLAN-Verbindung prüfen
    if (WiFi.status() != WL_CONNECTED) {
        unsigned long now = millis();
        if (now - _lastWifiReconnect > WIFI_RETRY_DELAY_MS) {
            _lastWifiReconnect = now;
            Serial.println("[MqttManager] WLAN-Reconnect...");
            // TODO: Reconnect-Logik
        }
        return false;
    }
    
    // MQTT-Verbindung prüfen
    if (!_mqttClient.connected()) {
        unsigned long now = millis();
        if (now - _lastMqttReconnect > MQTT_RECONNECT_DELAY_MS) {
            _lastMqttReconnect = now;
            return connectMQTT();
        }
        return false;
    }
    
    return true;
}
