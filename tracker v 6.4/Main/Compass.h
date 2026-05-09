#ifndef COMPASS_H
#define COMPASS_H

// ════════════════════════════════════════════════════════════════
//  COMPASS.H — QMC5883L Magnetometer Module
//  GPS + IMU + HEALTH TRACKER v4.1 — Compass Extension
//
//  Sensor  : QMC5883L (3-axis magnetometer)
//  I2C Addr: 0x0D (Updated for QMC series)
//  Bus     : Shared I2C (SDA=8, SCL=9) — same as BMI160 & MAX30100
//
//  Provides:
//    compassInit()   — configure and verify QMC5883L
//    readCompass()   — read raw XYZ + compute heading
//    drawCompassPage()— full-screen compass UI page
// ════════════════════════════════════════════════════════════════

#include "GlobalDefs.h"

// ── QMC5883L I2C address ─────────────────────────────────────────
#define QMC_ADDR     0x0D

// ── QMC5883L Registers ───────────────────────────────────────────
// Note: QMC5883L uses a different register map than HMC5883L
#define QMC_DATA_X_L 0x00   // X LSB
#define QMC_DATA_X_H 0x01   // X MSB
#define QMC_DATA_Y_L 0x02   // Y LSB
#define QMC_DATA_Y_H 0x03   // Y MSB
#define QMC_DATA_Z_L 0x04   // Z LSB
#define QMC_DATA_Z_H 0x05   // Z MSB
#define QMC_STATUS   0x06   // Status register
#define QMC_TEMP_L   0x07   // Temperature LSB (optional)
#define QMC_TEMP_H   0x08   // Temperature MSB (optional)
#define QMC_CONF_1   0x09   // Control Register 1 (OSR, Range, ODR, Mode)
#define QMC_CONF_2   0x0A   // Control Register 2 (Soft Reset, Rollover, Interrupt)
#define QMC_PERIOD   0x0B   // SET/RESET Period Register
#define QMC_CHIP_ID  0x0D   // Should read 0xFF for QMC5883L

// ── Compass Color Palette ─────────────────────────────────────────
#define C_CMP_ACC    0x07FF   // Cyan — compass accent
#define C_CMP_HDR    0x0010   // Very dark cyan/navy — header bg
#define C_CMP_NEEDLE 0xF800   // Red — North needle
#define C_CMP_SOUTH  0xFFFF   // White — South needle
#define C_CMP_RING   0x2965   // Border gray — compass ring
#define C_CMP_TICK   0x5AEB   // Light blue-gray — minor ticks
#define C_CMP_CARD   0x10A3   // Card bg

// ── Mode / Page IDs ──────────────────────────────────────────────
#define MODE_CMP     4        // Added to existing IDs in GlobalDefs.h

// Compass sub-pages:
#define CMP_GRAPHIC  0        // Graphical dial + cardinal labels
#define CMP_RAW      1        // Raw XYZ + numeric readout
#define N_CMP        2

// ── Compass data struct ───────────────────────────────────────────
struct CompassData {
  int16_t  rawX = 0, rawY = 0, rawZ = 0;
  float    heading = 0.0f;      // 0–360°, 0=North (magnetic)
  bool     ok    = false;       // true if QMC5883L found
  bool     valid = false;       // true if reading is successful
};

// ── Extern declaration (defined in Compass.cpp) ──────────────────
extern CompassData C_sens;

// ── Function declarations ─────────────────────────────────────────
bool compassInit();
void readCompass();
void drawCompassPage();  // CMP_GRAPHIC
void drawCompassRaw();   // CMP_RAW

#endif // COMPASS_H