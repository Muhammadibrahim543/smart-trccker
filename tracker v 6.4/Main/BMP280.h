// ════════════════════════════════════════════════════════════════
//  BMP280.H — Temperature, Pressure, Altitude Sensor
//  I2C Address: 0x76 (shared with BMI160 + MAX30100)
// ════════════════════════════════════════════════════════════════

#ifndef BMP280_H
#define BMP280_H

#include <Wire.h>
#include <stdint.h>

// ── BMP280 I2C ADDRESS ──────────────────────────────────────────
#define BMP280_ADDR 0x76

// ── REGISTER ADDRESSES ──────────────────────────────────────────
#define BMP280_CHIP_ID       0xD0
#define BMP280_CALIB_25_41   0x88   // Calibration data
#define BMP280_CALIB_41_A1   0xA1   // Calibration data
#define BMP280_STATUS        0xF3
#define BMP280_CTRL_MEAS     0xF4
#define BMP280_CONFIG        0xF5
#define BMP280_PRESS_MSB     0xF7
#define BMP280_PRESS_LSB     0xF8
#define BMP280_PRESS_XLSB    0xF9
#define BMP280_TEMP_MSB      0xFA
#define BMP280_TEMP_LSB      0xFB
#define BMP280_TEMP_XLSB     0xFC

// ════════════════════════════════════════════════════════════════
//  CALIBRATION DATA STRUCT
// ════════════════════════════════════════════════════════════════
struct BMP280_Calib {
  uint16_t T1;
  int16_t  T2, T3;
  uint16_t P1;
  int16_t  P2, P3, P4, P5, P6, P7, P8, P9;
};

// ════════════════════════════════════════════════════════════════
//  FUNCTION DECLARATIONS
// ════════════════════════════════════════════════════════════════
bool bmp280Init();
void readBMP280();
void bmp280ReadCalib();
int32_t bmp280ReadTemp();
uint32_t bmp280ReadPress();
float bmp280CalcAlt(float seaLevelPa);

#endif // BMP280_H
