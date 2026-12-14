#include "ScaleManager.h"
#include <algorithm>

ScaleManager::ScaleManager() {
    // Filter-Buffer initialisieren
    memset(_filterBuffer, 0, sizeof(_filterBuffer));
    memset(_stableWindow, 0, sizeof(_stableWindow));
}

ScaleManager::~ScaleManager() {
    saveToNVS();
}

bool ScaleManager::begin() {
    // HX711 initialisieren
    _scale.begin(PIN_HX711_DOUT, PIN_HX711_SCK);
    
    // Aus NVS laden
    loadFromNVS();
    
    // Kalibrierung anwenden
    _scale.set_scale(_calibrationFactor);
    _scale.tare(_tareOffset);
    
    Serial.println("[ScaleManager] Initialisiert");
    Serial.printf("[ScaleManager] Kalibrierungsfaktor: %.4f\n", _calibrationFactor);
    Serial.printf("[ScaleManager] Tara-Offset: %.2f\n", _tareOffset);
    
    return true;
}

void ScaleManager::update() {
    // Async Tara-Request verarbeiten
    processTareRequest();
    
    // Warten bis Daten verfügbar
    if (!_scale.is_ready()) {
        return;
    }
    
    // Rohwert lesen
    float raw_value = _scale.get_units(1);
    
    // Filter anwenden
    addToFilter(raw_value);
    float filtered = getFilteredValue();
    
    // Gewicht berechnen
    float gross_g = filtered;
    float net_g = gross_g - _spoolEmptyWeight;
    
    // Stabilität aktualisieren
    updateStability(filtered);
    
    // Daten aktualisieren
    _weightData.gross_g = gross_g;
    _weightData.net_g = net_g;
    _weightData.spool_present = (gross_g > SPOOL_PRESENT_THRESHOLD_G);
}

void ScaleManager::tare() {
    _tareOffset = _scale.get_offset();
    _scale.tare();
    saveToNVS();
    Serial.println("[ScaleManager] Tara gesetzt");
}

void ScaleManager::tareAsync() {
    _tareRequested = true;
}

void ScaleManager::processTareRequest() {
    if (_tareRequested) {
        tare();
        _tareRequested = false;
    }
}

void ScaleManager::calibrate(float known_weight_g) {
    if (known_weight_g <= 0) {
        Serial.println("[ScaleManager] Ungültiges Kalibrierungsgewicht!");
        return;
    }
    
    // aktuellen Rohwert lesen
    float raw = _scale.get_units(10);
    
    // Neuen Kalibrierungsfaktor berechnen
    float current_reading = _scale.get_units(1);
    if (abs(current_reading) > 0.1f) {
        _calibrationFactor = (_calibrationFactor * current_reading) / known_weight_g;
        _scale.set_scale(_calibrationFactor);
        saveToNVS();
        Serial.printf("[ScaleManager] Kalibriert auf %.4f\n", _calibrationFactor);
    }
}

void ScaleManager::setCalibrationFactor(float factor) {
    _calibrationFactor = factor;
    _scale.set_scale(_calibrationFactor);
    saveToNVS();
    Serial.printf("[ScaleManager] Kalibrierungsfaktor gesetzt: %.4f\n", factor);
}

void ScaleManager::setSpoolEmptyWeight(float weight_g) {
    _spoolEmptyWeight = weight_g;
    saveToNVS();
    Serial.printf("[ScaleManager] Spulen-Leergewicht gesetzt: %.1f g\n", weight_g);
}

void ScaleManager::addToFilter(float value) {
    _filterBuffer[_filterIndex] = value;
    _filterIndex = (_filterIndex + 1) % FILTER_SIZE;
    if (_filterCount < FILTER_SIZE) {
        _filterCount++;
    }
}

float ScaleManager::getFilteredValue() {
    if (_filterCount == 0) {
        return 0.0f;
    }
    
    // Median berechnen (robuster gegen Ausreißer)
    float sorted[FILTER_SIZE];
    memcpy(sorted, _filterBuffer, _filterCount * sizeof(float));
    std::sort(sorted, sorted + _filterCount);
    
    return sorted[_filterCount / 2];
}

void ScaleManager::updateStability(float value) {
    // Wert ins Stabilitätsfenster hinzufügen
    _stableWindow[_stableIndex] = value;
    _stableIndex = (_stableIndex + 1) % FILTER_SIZE;
    if (_stableCount < FILTER_SIZE) {
        _stableCount++;
    }
    
    // Prüfen wir das Zeitfenster?
    unsigned long now = millis();
    if (now - _lastStableCheck >= SCALE_STABLE_WINDOW_MS) {
        _lastStableCheck = now;
        
        if (_stableCount >= FILTER_SIZE) {
            // Min/Max im Fenster berechnen
            float min_val = _stableWindow[0];
            float max_val = _stableWindow[0];
            
            for (size_t i = 1; i < _stableCount; i++) {
                min_val = min(min_val, _stableWindow[i]);
                max_val = max(max_val, _stableWindow[i]);
            }
            
            float range = max_val - min_val;
            _weightData.stable = (range < SCALE_STABLE_THRESHOLD_G);
        } else {
            _weightData.stable = false;
        }
    }
}

void ScaleManager::saveToNVS() {
    _prefs.begin(NVS_NAMESPACE, false);
    _prefs.putFloat(NVS_KEY_CALIBRATION, _calibrationFactor);
    _prefs.putFloat(NVS_KEY_TARE_OFFSET, _tareOffset);
    _prefs.putFloat(NVS_KEY_SPOOL_WEIGHT, _spoolEmptyWeight);
    _prefs.end();
    
    Serial.println("[ScaleManager] In NVS gespeichert");
}

void ScaleManager::loadFromNVS() {
    _prefs.begin(NVS_NAMESPACE, true);
    
    if (_prefs.isKey(NVS_KEY_CALIBRATION)) {
        _calibrationFactor = _prefs.getFloat(NVS_KEY_CALIBRATION, DEFAULT_CALIBRATION_FACTOR);
    }
    
    if (_prefs.isKey(NVS_KEY_TARE_OFFSET)) {
        _tareOffset = _prefs.getFloat(NVS_KEY_TARE_OFFSET, 0.0f);
    }
    
    if (_prefs.isKey(NVS_KEY_SPOOL_WEIGHT)) {
        _spoolEmptyWeight = _prefs.getFloat(NVS_KEY_SPOOL_WEIGHT, DEFAULT_SPOOL_EMPTY_G);
    }
    
    _prefs.end();
    
    Serial.println("[ScaleManager] Aus NVS geladen");
}
