#pragma once

#include <Arduino.h>
#include <HX711.h>
#include <Preferences.h>
#include "config.h"
#include "pins.h"

class ScaleManager {
public:
    ScaleManager();
    ~ScaleManager();
    
    // Initialisierung
    bool begin();
    
    // Haupt-Update-Methode (non-blocking)
    void update();
    
    // Zugriff auf aktuelle Daten
    WeightData getWeightData() const { return _weightData; }
    float getGrossWeight() const { return _weightData.gross_g; }
    float getNetWeight() const { return _weightData.net_g; }
    bool isStable() const { return _weightData.stable; }
    bool isSpoolPresent() const { return _weightData.spool_present; }
    
    // Tara-Function
    void tare();
    void tareAsync(); // Non-blocking Variante
    
    // Kalibrierung
    void calibrate(float known_weight_g);
    void setCalibrationFactor(float factor);
    float getCalibrationFactor() const { return _calibrationFactor; }
    
    // Spulen-Leergewicht
    void setSpoolEmptyWeight(float weight_g);
    float getSpoolEmptyWeight() const { return _spoolEmptyWeight; }
    
    // Persistenz
    void saveToNVS();
    void loadFromNVS();
    
private:
    HX711 _scale;
    Preferences _prefs;
    
    WeightData _weightData;
    float _calibrationFactor = DEFAULT_CALIBRATION_FACTOR;
    float _tareOffset = 0.0f;
    float _spoolEmptyWeight = DEFAULT_SPOOL_EMPTY_G;
    
    // Filter
    static const size_t FILTER_SIZE = 10;
    float _filterBuffer[FILTER_SIZE];
    size_t _filterIndex = 0;
    size_t _filterCount = 0;
    
    // Stabilitätserkennung
    unsigned long _lastStableCheck = 0;
    float _stableWindow[FILTER_SIZE];
    size_t _stableIndex = 0;
    size_t _stableCount = 0;
    
    // Async Tara
    volatile bool _tareRequested = false;
    
    // Interne Methoden
    void addToFilter(float value);
    float getFilteredValue();
    void updateStability(float value);
    void processTareRequest();
};
