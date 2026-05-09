#ifndef SENSORS_H
#define SENSORS_H

// ════════════════════════════════════════════════════════════════
//  SENSORS.H — GPS + IMU + HEALTH TRACKER v4.1
//  Declarations for all sensor I/O functions:
//    BMI160 (I2C helpers + init + readIMU)
//    MAX30100 (I2C helpers + init + maxProcessSample + readMAX)
//    GPS  (parseGPS, updateTrip)
//    Battery ADC (readBattery)
//    Math utility (haversine) used by updateTrip
// ════════════════════════════════════════════════════════════════

#include "GlobalDefs.h"

// ── BMI160 I2C helpers ───────────────────────────────────────────
void    bmiW(uint8_t r, uint8_t v);
uint8_t bmiR8(uint8_t r);
void    bmiRN(uint8_t r, uint8_t* b, uint8_t n);
int16_t bmi16(uint8_t lo, uint8_t hi);

// ── BMI160 init + read ───────────────────────────────────────────
bool bmiInit();
void readIMU();

// ── MAX30100 I2C helpers ─────────────────────────────────────────
void    maxW(uint8_t r, uint8_t v);
uint8_t maxR8(uint8_t r);

// ── MAX30100 init + read + sample processor ──────────────────────
bool maxInit();
bool bmp280Init();
void readBMP280();
void maxProcessSample(uint16_t ir, uint16_t red);
void readMAX();

// ── GPS ──────────────────────────────────────────────────────────
void parseGPS();
uint8_t getGPSUpdateRate();
void updateTrip();

// ── Battery ADC ──────────────────────────────────────────────────
void readBattery();

// ── Math utility ─────────────────────────────────────────────────
double haversine(double a1, double o1, double a2, double o2);

#endif // SENSORS_H
