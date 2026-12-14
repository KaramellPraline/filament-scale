#pragma once

// ============================================================================
// PIN-KONFIGURATION
// ============================================================================

// HX711 Wägezelle
#ifdef ENV_ESP32S3
  #define PIN_HX711_DOUT    4   // GPIO4 - Data Out
  #define PIN_HX711_SCK     5   // GPIO5 - Serial Clock
#else
  #define PIN_HX711_DOUT    26  // GPIO26 - Data Out
  #define PIN_HX711_SCK     27  // GPIO27 - Serial Clock
#endif

// PN532 NFC (I2C)
#ifdef ENV_ESP32S3
  #define PIN_NFC_SDA       8   // GPIO8 - I2C Data
  #define PIN_NFC_SCL       9   // GPIO9 - I2C Clock
#else
  #define PIN_NFC_SDA       21  // GPIO21 - I2C Data
  #define PIN_NFC_SCL       22  // GPIO22 - I2C Clock
#endif

// Optionale Peripherie
#define PIN_BUTTON_TARE      0   // GPIO0 - Taster für manuelles Tara
#define PIN_STATUS_LED       2   // GPIO2 - Onboard LED (oder WS2812B Data)

// I2C-Adressen
#define NFC_I2C_ADDRESS      0x24  // PN532 Standard-Adresse

// ============================================================================
// FEATURE-FLAGS
// ============================================================================

#define ENABLE_BUTTON_TARE   1   // Hardware-Taster für Tara
#define ENABLE_STATUS_LED    1   // Status-LED Feedback
#define ENABLE_WS2812B       0   // WS2812B statt Onboard-LED
