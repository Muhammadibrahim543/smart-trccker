// ════════════════════════════════════════════════════════════════
//  AHT20.CPP — Temperature & Humidity Sensor Driver
//  AHT20 I2C sensor  (Address: 0x38)
//  Protocol: trigger measurement → wait 80ms → read 6 bytes
// ════════════════════════════════════════════════════════════════

#include "AHT20.h"

AHT20Data TH;
uint8_t   thPage  = 0;
uint32_t  tAHT20  = 0;

// ── Low-level: send command bytes ────────────────────────────────
static void aht20Cmd(uint8_t cmd, uint8_t b1, uint8_t b2) {
  Wire.beginTransmission(AHT20_ADDR);
  Wire.write(cmd);
  Wire.write(b1);
  Wire.write(b2);
  Wire.endTransmission();
}

// ── Check status byte: bit7=busy, bit3=calibrated ────────────────
static uint8_t aht20Status() {
  Wire.requestFrom((uint8_t)AHT20_ADDR, (uint8_t)1);
  if (Wire.available()) return Wire.read();
  return 0xFF;  // error
}

// ════════════════════════════════════════════════════════════════
//  aht20Init — call once in setup()
// ════════════════════════════════════════════════════════════════
bool aht20Init() {
  // Check device presence
  Wire.beginTransmission(AHT20_ADDR);
  if (Wire.endTransmission() != 0) {
    Serial.println("[AHT20] Not found at 0x38");
    TH.ok = false;
    return false;
  }

  delay(40);  // Power-on delay

  // Send initialization command
  aht20Cmd(AHT20_CMD_INIT, 0x08, 0x00);
  delay(10);

  uint8_t status = aht20Status();
  if (status & 0x08) {  // calibration bit set = OK
    TH.ok = true;
    Serial.println("[AHT20] Init OK");
  } else {
    // Try soft reset
    Wire.beginTransmission(AHT20_ADDR);
    Wire.write(AHT20_CMD_RESET);
    Wire.endTransmission();
    delay(20);
    aht20Cmd(AHT20_CMD_INIT, 0x08, 0x00);
    delay(10);
    status = aht20Status();
    TH.ok = (bool)(status & 0x08);
    Serial.printf("[AHT20] After reset: status=0x%02X ok=%d\n", status, TH.ok);
  }

  return TH.ok;
}

// ════════════════════════════════════════════════════════════════
//  readAHT20 — call every 500ms minimum (sensor takes ~80ms/meas)
//  Non-blocking: trigger on odd calls, read on even calls
// ════════════════════════════════════════════════════════════════
void readAHT20() {
  if (!TH.ok) return;

  static bool triggered  = false;
  static uint32_t trigMs = 0;

  uint32_t now = millis();

  if (!triggered) {
    // Trigger measurement
    aht20Cmd(AHT20_CMD_TRIGGER, 0x33, 0x00);
    triggered = true;
    trigMs    = now;
    return;
  }

  // Wait at least 80ms after trigger
  if (now - trigMs < 85) return;

  // Read 6 bytes: status + 20-bit humidity + 20-bit temperature
  Wire.requestFrom((uint8_t)AHT20_ADDR, (uint8_t)6);
  if (Wire.available() < 6) {
    triggered = false;
    TH.valid  = false;
    return;
  }

  uint8_t b[6];
  for (int i = 0; i < 6; i++) b[i] = Wire.read();

  // Check busy bit (bit7 of status byte)
  if (b[0] & 0x80) {
    // Still busy — wait more next call
    return;
  }

  // ── Decode raw values ─────────────────────────────────────────
  uint32_t rawHum  = ((uint32_t)b[1] << 12) |
                     ((uint32_t)b[2] << 4)  |
                     (b[3] >> 4);

  uint32_t rawTemp = (((uint32_t)b[3] & 0x0F) << 16) |
                     ((uint32_t)b[4] << 8)  |
                     b[5];

  // ── Convert to physical values ────────────────────────────────
  TH.humidity = ((float)rawHum  / 1048576.0f) * 100.0f;
  TH.temp     = ((float)rawTemp / 1048576.0f) * 200.0f - 50.0f;

  // Clamp to realistic ranges
  TH.humidity = constrain(TH.humidity, 0.0f, 100.0f);
  TH.temp     = constrain(TH.temp, -40.0f, 85.0f);

  TH.valid   = true;
  TH.lastMs  = now;
  triggered  = false;   // Ready for next trigger cycle

  // Serial debug (comment out if not needed)
  // Serial.printf("[AHT20] T=%.2f°C  H=%.2f%%\n", TH.temp, TH.humidity);
}
