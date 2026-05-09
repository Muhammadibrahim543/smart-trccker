// ════════════════════════════════════════════════════════════════
//  BMP280.CPP — Temperature, Pressure, Altitude Sensor
//  Implementation for I2C address 0x76
// ════════════════════════════════════════════════════════════════

#include "BMP280.h"
#include "GlobalDefs.h"

// ── Calibration data (global) ────────────────────────────────────
static BMP280_Calib calib = {0};
static int32_t t_fine = 0;  // For temperature compensation

// ── Read single byte ────────────────────────────────────────────
static uint8_t bmp280Read8(uint8_t reg) {
  Wire.beginTransmission(BMP280_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(BMP280_ADDR, (uint8_t)1);
  return Wire.available() ? Wire.read() : 0;
}

// ── Write single byte ────────────────────────────────────────────
static void bmp280Write8(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(BMP280_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

// ── Read multiple bytes ──────────────────────────────────────────
static void bmp280ReadBurst(uint8_t reg, uint8_t* buf, uint8_t len) {
  Wire.beginTransmission(BMP280_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(BMP280_ADDR, len);
  for (uint8_t i = 0; i < len && Wire.available(); i++) {
    buf[i] = Wire.read();
  }
}

// ════════════════════════════════════════════════════════════════
//  INITIALIZE BMP280
// ════════════════════════════════════════════════════════════════
bool bmp280Init() {
  // Check chip ID
  uint8_t chipID = bmp280Read8(BMP280_CHIP_ID);
  Serial.printf("[BMP280] Chip ID: 0x%02X (want 0x58)\n", chipID);
  
  if (chipID != 0x58) {
    Serial.println("[BMP280] FAILED");
    return false;
  }

  // Read calibration data
  bmp280ReadCalib();

  // Configure sensor
  // osrs_t=101 (16x), osrs_p=101 (16x), mode=11 (normal)
  bmp280Write8(BMP280_CTRL_MEAS, 0xB7);
  
  // Config: t_sb=100 (1000ms), filter=100 (16x)
  bmp280Write8(BMP280_CONFIG, 0x9C);

  delay(100);
  
  // Read pressure multiple times to stabilize
  for (int i = 0; i < 5; i++) {
    bmp280ReadPress();
    delay(50);
  }
  
  Serial.println("[BMP280] OK");
  return true;
}

// ════════════════════════════════════════════════════════════════
//  READ CALIBRATION DATA
// ════════════════════════════════════════════════════════════════
void bmp280ReadCalib() {
  uint8_t calib_data[26] = {0};
  
  // Read first block (0x88–0x9F)
  bmp280ReadBurst(0x88, calib_data, 24);
  
  // Parse calibration coefficients
  calib.T1 = (uint16_t)calib_data[0] | ((uint16_t)calib_data[1] << 8);
  calib.T2 = (int16_t)calib_data[2] | ((int16_t)calib_data[3] << 8);
  calib.T3 = (int16_t)calib_data[4] | ((int16_t)calib_data[5] << 8);

  calib.P1 = (uint16_t)calib_data[6] | ((uint16_t)calib_data[7] << 8);
  calib.P2 = (int16_t)calib_data[8] | ((int16_t)calib_data[9] << 8);
  calib.P3 = (int16_t)calib_data[10] | ((int16_t)calib_data[11] << 8);
  calib.P4 = (int16_t)calib_data[12] | ((int16_t)calib_data[13] << 8);
  calib.P5 = (int16_t)calib_data[14] | ((int16_t)calib_data[15] << 8);
  calib.P6 = (int16_t)calib_data[16] | ((int16_t)calib_data[17] << 8);
  calib.P7 = (int16_t)calib_data[18] | ((int16_t)calib_data[19] << 8);
  calib.P8 = (int16_t)calib_data[20] | ((int16_t)calib_data[21] << 8);
  calib.P9 = (int16_t)calib_data[22] | ((int16_t)calib_data[23] << 8);
}

// ════════════════════════════════════════════════════════════════
//  READ RAW TEMPERATURE (ADC value)
// ════════════════════════════════════════════════════════════════
// ════════════════════════════════════════════════════════════════
// সংশোধিত READ TEMPERATURE (Floating Point)
// ════════════════════════════════════════════════════════════════
int32_t bmp280ReadTemp() {
    uint8_t data[3];
    bmp280ReadBurst(BMP280_TEMP_MSB, data, 3);
    
    int32_t adc_T = ((int32_t)data[0] << 12) | ((int32_t)data[1] << 4) | ((int32_t)data[2] >> 4);
    
    double var1, var2, T;
    var1 = (((double)adc_T) / 16384.0 - ((double)calib.T1) / 1024.0) * ((double)calib.T2);
    var2 = ((((double)adc_T) / 131072.0 - ((double)calib.T1) / 8192.0) *
            (((double)adc_T) / 131072.0 - ((double)calib.T1) / 8192.0)) * ((double)calib.T3);
    
    t_fine = (int32_t)(var1 + var2);
    T = (var1 + var2) / 5120.0;
    
    return (int32_t)(T * 100); // Returns Temp * 100 for display logic
}

// ════════════════════════════════════════════════════════════════
// সংশোধিত READ PRESSURE (Floating Point)
// ════════════════════════════════════════════════════════════════
uint32_t bmp280ReadPress() {
    uint8_t data[3];
    bmp280ReadBurst(BMP280_PRESS_MSB, data, 3);
    
    int32_t adc_P = ((int32_t)data[0] << 12) | ((int32_t)data[1] << 4) | ((int32_t)data[2] >> 4);
    
    double var1, var2, p;
    var1 = ((double)t_fine / 2.0) - 64000.0;
    var2 = var1 * var1 * ((double)calib.P6) / 32768.0;
    var2 = var2 + var1 * ((double)calib.P5) * 2.0;
    var2 = (var2 / 4.0) + (((double)calib.P4) * 65536.0);
    var1 = (((double)calib.P3) * var1 * var1 / 524288.0 + ((double)calib.P2) * var1) / 524288.0;
    var1 = (1.0 + var1 / 32768.0) * ((double)calib.P1);
    
    if (var1 == 0.0) return 0; // Avoid division by zero
    
    p = 1048576.0 - (double)adc_P;
    p = (p - (var2 / 4096.0)) * 6250.0 / var1;
    var1 = ((double)calib.P9) * p * p / 2147483648.0;
    var2 = p * ((double)calib.P8) / 32768.0;
    p = p + (var1 + var2 + ((double)calib.P7)) / 16.0;
    
    return (uint32_t)p; // Returns Pressure in Pascal (Pa)
}

// ════════════════════════════════════════════════════════════════
// সংশোধিত ALTITUDE CALCULATION
// ════════════════════════════════════════════════════════════════
float bmp280CalcAlt(float seaLevelHpa) {
    uint32_t pressPa = bmp280ReadPress();
    if (pressPa == 0) return 0;
    
    // Ensure sea level pressure is valid
    if (seaLevelHpa < 900 || seaLevelHpa > 1100) {
      seaLevelHpa = 1013.25f;
    }
    
    float pressHpa = (float)pressPa / 100.0f;
    if (pressHpa < 300) return 0;  // Invalid pressure reading
    
    // Standard Hypsometric Formula
    return 44330.0f * (1.0f - powf(pressHpa / seaLevelHpa, 0.1903f));
}
// ════════════════════════════════════════════════════════════════
//  READ BMP280 (called from Main.ino loop every 100ms)
//  Populates global B struct. Skips first 10 reads (1s warm-up)
//  so garbage values never reach display or BLE.
// ════════════════════════════════════════════════════════════════
void readBMP280() {
  static uint8_t warmup = 0;

  // Read temperature first — this sets t_fine for pressure calc
  int32_t rawTemp = bmp280ReadTemp();
  uint32_t rawPress = bmp280ReadPress();

  // Warm-up: discard first 10 readings (≈1 second)
  if (warmup < 10) {
    warmup++;
    B.ok    = false;
    B.temp  = 0;
    B.press = 0;
    B.alt   = 0;
    return;
  }

  // Sanity check — valid pressure range: 30000–110000 Pa
  if (rawPress < 30000 || rawPress > 110000) {
    B.ok = false;
    return;
  }

  const float seaLevelHpa = 1013.25f;
  float pressHpa = (float)rawPress / 100.0f;

  B.ok    = true;
  B.temp  = (float)rawTemp / 100.0f;
  B.press = rawPress;
  B.alt   = 44330.0f * (1.0f - powf(pressHpa / seaLevelHpa, 0.1903f));
}