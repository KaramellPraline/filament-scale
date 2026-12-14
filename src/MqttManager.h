#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include "config.h"

class MqttManager {
public:
    MqttManager();
    ~MqttManager();
    
    // Initialisierung
    bool begin(const char* server, uint16_t port, 
               const char* user, const char* pass);
    
    // Haupt-Update-Methode (non-blocking)
    void update();
    
    // Verbindung status
    bool isConnected() const;
    bool isWifiConnected() const;
    
    // Publishing
    bool publishState(const WeightData& weight, const SpoolInfo& spool);
    bool publishStatus(bool online);
    bool publishDiscovery();
    
    // Command-Handling
    typedef std::function<void(const char* topic, const uint8_t* payload, unsigned int length)> CommandCallback;
    void setCommandCallback(CommandCallback callback) { _commandCallback = callback; }
    
    // WLAN-Verbindung
    bool connectWiFi(const char* ssid, const char* password);
    void disconnectWiFi();
    
    // MQTT-Verbindung
    bool connectMQTT();
    void disconnectMQTT();
    
    // LWT setzen
    void setWill(const char* topic, const char* payload, bool retained = true);
    
private:
    WiFiClient _wifiClient;
    mutable PubSubClient _mqttClient;
    String _user, _pass;
    
    String _baseTopic;
    String _stateTopic;
    String _cmdTopic;
    String _statusTopic;
    
    CommandCallback _commandCallback;
    
    // Reconnect-Logik
    unsigned long _lastMqttReconnect = 0;
    unsigned long _lastWifiReconnect = 0;
    
    // Interne Methoden
    void handleMqttMessage(char* topic, byte* payload, unsigned int length);
    bool ensureConnected();
};
