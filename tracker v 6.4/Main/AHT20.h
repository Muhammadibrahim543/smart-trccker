#ifndef AHT20_H
#define AHT20_H

// ════════════════════════════════════════════════════════════════
//  AHT20.H — Temperature & Humidity Sensor (I2C)
//  AHT20 sensor driver header
//  I2C Address: 0x38
//  Uses shared Wire bus (I2C_SDA=8, I2C_SCL=9)
// ════════════════════════════════════════════════════════════════

#include "GlobalDefs.h"

#define AHT20_ADDR        0x38
#define AHT20_CMD_INIT    0xBE
#define AHT20_CMD_TRIGGER 0xAC
#define AHT20_CMD_RESET   0xBA

// ── AHT20 Data Struct ────────────────────────────────────────────
struct AHT20Data {
  float    temp     = 0.0f;   // Temperature in °C
  float    humidity = 0.0f;   // Relative Humidity in %
  bool     ok       = false;  // Sensor found & initialized
  bool     valid    = false;  // Last reading valid
  uint32_t lastMs   = 0;      // Timestamp of last read
};

extern AHT20Data TH;           // Global TH data (Temp+Humidity)
extern uint8_t   thPage;       // Current sub-page (0=combined)

// ── Function declarations ────────────────────────────────────────
bool aht20Init();
void readAHT20();

// ── SD log timing ────────────────────────────────────────────────
extern uint32_t tAHT20;

#endif // AHT20_H
