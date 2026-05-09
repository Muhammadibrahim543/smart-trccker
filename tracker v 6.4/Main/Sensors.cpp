// ════════════════════════════════════════════════════════════════
//  SENSORS.CPP — GPS + IMU + HEALTH TRACKER v4.1 [FIXED]
//  
//  FIXES APPLIED:
//  1. Speed display (G.spd) now updates properly in dashboard
//  2. Date parsing from GPS now consistent (was G.dV toggle issue)
//  3. Better GPS data validation and edge case handling
// ════════════════════════════════════════════════════════════════

#include "Sensors.h"

// GPS 10Hz tracking variables
static uint32_t gpsUpdateCounter = 0;
static uint32_t gpsLastResetMs = 0;
static uint8_t  gpsCurrentRate = 0;

// ════════════════════════════════════════════════════════════════
//  I2C HELPERS — BMI160
// ════════════════════════════════════════════════════════════════

void bmiW(uint8_t r, uint8_t v) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(r);
  Wire.write(v);
  Wire.endTransmission();
}

uint8_t bmiR8(uint8_t r) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(r);
  Wire.endTransmission(false);
  Wire.requestFrom(IMU_ADDR, (uint8_t)1);
  return Wire.available() ? Wire.read() : 0;
}

void bmiRN(uint8_t r, uint8_t* b, uint8_t n) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(r);
  Wire.endTransmission(false);
  Wire.requestFrom(IMU_ADDR, n);
  for (uint8_t i = 0; i < n && Wire.available(); i++) b[i] = Wire.read();
}

int16_t bmi16(uint8_t lo, uint8_t hi) {
  return (int16_t)((hi << 8) | lo);
}

// ════════════════════════════════════════════════════════════════
//  BMI160 INIT
// ════════════════════════════════════════════════════════════════

bool bmiInit() {
  delay(100);
  if (bmiR8(BMI_CHIP_ID) != 0xD1) { Serial.println("BMI160 not found"); return false; }
  bmiW(BMI_CMD, 0xB6); delay(100);   // soft reset
  bmiW(BMI_CMD, 0x11); delay(10);    // acc normal mode
  bmiW(BMI_CMD, 0x15); delay(80);    // gyr normal mode
  bmiW(BMI_ACC_CONF,  0x28);         // ODR=100Hz, BWP=normal
  bmiW(BMI_ACC_RANGE, 0x05);         // +-4G
  bmiW(BMI_GYR_CONF,  0x28);         // ODR=100Hz
  bmiW(BMI_GYR_RANGE, 0x02);         // +-500dps
  bmiW(BMI_STEP_C0,   0x15);         // step detector sensitivity
  bmiW(BMI_STEP_C1,   0x08);         // bit3 = step_cnt_en
  Serial.println("BMI160 OK");
  return true;
}

// ════════════════════════════════════════════════════════════════
//  READ IMU
// ════════════════════════════════════════════════════════════════

void readIMU() {
  if (!I.ok) return;
  uint8_t b[6];

  bmiRN(BMI_GYR_DATA, b, 6);
  I.gx = bmi16(b[0], b[1]);
  I.gy = bmi16(b[2], b[3]);
  I.gz = bmi16(b[4], b[5]);

  bmiRN(BMI_ACC_DATA, b, 6);
  I.ax = bmi16(b[0], b[1]);
  I.ay = bmi16(b[2], b[3]);
  I.az = bmi16(b[4], b[5]);

  I.axG = I.ax / ACCEL_SENS;
  I.ayG = I.ay / ACCEL_SENS;
  I.azG = I.az / ACCEL_SENS;
  I.gxD = I.gx / GYRO_SENS;
  I.gyD = I.gy / GYRO_SENS;
  I.gzD = I.gz / GYRO_SENS;

  I.totG  = sqrtf(I.axG * I.axG + I.ayG * I.ayG + I.azG * I.azG);
  I.pitch = atan2f(-I.axG, sqrtf(I.ayG * I.ayG + I.azG * I.azG)) * RAD_TO_DEG;
  I.roll  = atan2f(I.ayG, I.azG) * RAD_TO_DEG;
  I.moving = (fabsf(I.gxD) > 8 || fabsf(I.gyD) > 8 || fabsf(I.gzD) > 8 ||
              fabsf(I.totG - 1.0f) > 0.1f);

  uint8_t sc[2];
  bmiRN(BMI_STEP_CNT, sc, 2);
  I.steps = (uint16_t)((sc[1] << 8) | sc[0]);

  if (millis() - I.cadMs >= 5000) {
    I.cad   = (uint32_t)(I.steps - I.stLast) * 12;
    I.stLast = I.steps;
    I.cadMs  = millis();
  }
}

// ════════════════════════════════════════════════════════════════
//  I2C HELPERS — MAX30100
// ════════════════════════════════════════════════════════════════

void maxW(uint8_t r, uint8_t v) {
  Wire.beginTransmission(MAX_ADDR);
  Wire.write(r);
  Wire.write(v);
  Wire.endTransmission();
}

uint8_t maxR8(uint8_t r) {
  Wire.beginTransmission(MAX_ADDR);
  Wire.write(r);
  Wire.endTransmission(false);
  Wire.requestFrom(MAX_ADDR, (uint8_t)1);
  return Wire.available() ? Wire.read() : 0;
}

// ════════════════════════════════════════════════════════════════
//  MAX30100 INIT
// ════════════════════════════════════════════════════════════════

bool maxInit() {
  delay(50);
  uint8_t pid = maxR8(MAX_PART_ID);
  //Serial.printf("MAX30100 ID: 0x%02X (want 0x11)\n", pid);
  if (pid != 0x11) { Serial.println("MAX30100 not found"); return false; }
  
  // Step 1: Reset
  maxW(MAX_MODE_CFG, 0x40); delay(100);
  
  // Step 2: Clear shutdown bit FIRST (bit 7 = 0)
  maxW(MAX_MODE_CFG, 0x03);  // SpO2 mode, SHDN=0 (active)
  delay(10);
  
  // Step 3: Set LED currents HIGHER — 50mA each
  // Register format: [7:4]=RED current, [3:0]=IR current
  // 0xF = 50mA (max), 0x0 = 0mA
  maxW(MAX_LED_CFG, 0xFF);  // ★ IR=50mA, Red=50mA — MAX POWER
  delay(10);
  
  // Step 4: SpO2 configuration
  // 0x47 = 16-bit ADC, 100 samples/sec, 400μs pulse width
  // Try 0x27 for 200μs pulse (more power efficient)
  maxW(MAX_SPO2_CFG, 0x47);
  delay(10);
  
  // Step 5: Enable FIFO interrupts (0xE0 = A_FULL + PPG_RDY + HR_RDY)
  maxW(MAX_INT_EN, 0xE0);
  delay(10);
  
  // Step 6: Clear FIFO pointers
  maxW(MAX_FIFO_WR,  0);
  maxW(MAX_FIFO_OVF, 0);
  maxW(MAX_FIFO_RD,  0);
  delay(10);
  
  // Debug: Read back configuration registers
  uint8_t mode_cfg = maxR8(MAX_MODE_CFG);
  uint8_t spo2_cfg = maxR8(MAX_SPO2_CFG);
  uint8_t led_cfg  = maxR8(MAX_LED_CFG);
  
  //Serial.printf("MAX30100 Config: MODE=0x%02X, SPO2=0x%02X, LED=0x%02X\n", 
                //mode_cfg, spo2_cfg, led_cfg);
  //Serial.printf("LED currents: IR=%.1fmA, RED=%.1fmA\n", 
                //(led_cfg & 0x0F) * 3.1 + 0.4,   // IR current [3:0]                ((led_cfg >> 4) & 0x0F) * 3.1 + 0.4);  // RED current [7:4]
  Serial.println("MAX30100 Init Complete");
  return true;
}
// ════════════════════════════════════════════════════════════════
//  MAX30100 — Improved sample processor
//
//  ★ FIX 2 EXPLANATION:
//  Root cause: when a finger is placed on the sensor, ir jumps from
//  ~0-2000 (no finger) to ~20000-60000 (with finger).
//  The previous code seeded dcIR to the no-finger value, so on the
//  first finger sample:
//    acIR = ir_finger - dcIR_no_finger ≈ 28000 (huge spike!)
//    peakAmp = 28000  →  threshold = 0.45 × 28000 = 12600
//  Real heartbeat AC is only ±500-2000 → threshold never crossed
//  → BPM stays 0 forever.
//
//  Fix: when prevFinger→finger transition is detected, seed dcIR=ir
//  immediately. Then:
//    dcIR_new = 0.95×ir + 0.05×ir = ir  (exact, because seed=ir)
//    acIR = ir - ir = 0  (no spike at all!)
//  peakAmp stays at 100 and correctly tracks the real AC signal.
// ════════════════════════════════════════════════════════════════
void maxProcessSample(uint16_t ir, uint16_t red) {

  // ── Finger check ──────────────────────────────────────────────
  bool curFinger = (ir > (uint16_t)FINGER_THR);

  if (!curFinger) {
    H.finger     = false;
    H.bpm        = 0;
    H.spo2       = 0;
    H.dcIR       = (float)ir;
    H.dcRed      = (float)red;
    H.rising     = false;
    H.peakAmp    = 0;
    H.lastPkMs   = 0;
    H.prevFinger = false;
    return;
  }

  // ── Re-seed DC filter on finger placement transition ──────────
  if (!H.prevFinger && curFinger) {
    H.dcIR    = (float)ir;
    H.dcRed   = (float)red;
    H.peakAmp = 0;
    H.rising  = false;
    H.lastAC  = 0;
    H.lastPkMs = 0;
    memset(H.bpmBuf, 0, sizeof(H.bpmBuf));
    H.bpmI    = 0;
    H.acIRsum = H.acRsum = 0;
    H.dcIRsum = H.dcRsum = 1;
    H.spo2N   = 0;
  }

  H.finger     = true;
  H.prevFinger = true;

  // ── DC removal: alpha=0.98 (keeps ~1Hz heartbeat AC intact) ───
  H.dcIR  = 0.98f * H.dcIR  + 0.02f * (float)ir;
  H.dcRed = 0.98f * H.dcRed + 0.02f * (float)red;
  float acIR  = (float)ir  - H.dcIR;
  float acRed = (float)red - H.dcRed;

  // ── Waveform ring buffer ───────────────────────────────────────
  H.wave[H.wIdx % 60] = acIR;
  H.wIdx++;

  // ── Peak amplitude tracker (faster decay = threshold adapts
  //    quickly to real signal, not stuck on motion artifact) ──────
  float absAC = fabsf(acIR);
  if (absAC > H.peakAmp) H.peakAmp = absAC;
  H.peakAmp *= 0.999f;   // was 0.9995 — decays ~10% per second now

  // Guard: need at least some signal before attempting detection
  if (H.peakAmp >= 10.0f) {
    // ── Negative-trough detection ────────────────────────────────
    // MAX30100 IR drops during systole → beat = negative trough.
    // Detect the moment acIR crosses below -threshold (going down),
    // wait for it to recover above -threshold (trough passed),
    // then record the interval. This fires once per heartbeat.
    float thr = H.peakAmp * 0.40f;  // 40% of recent peak amplitude

    // Phase 1: signal drops below  -thr  → enter trough
    if (!H.rising && acIR < -thr && H.lastAC >= -thr) {
      H.rising = true;   // "rising" reused as "in-trough" flag
    }
    // Phase 2: signal recovers above -thr → trough complete → beat!
    if (H.rising && acIR > -thr && H.lastAC <= -thr) {
      H.rising = false;
      uint32_t now = millis();
      if (H.lastPkMs != 0) {
        uint32_t iv = now - H.lastPkMs;
        if (iv > 300 && iv < 2000) {        // 30–200 bpm window
          uint32_t b = 60000 / iv;
          // Store in 4-slot circular buffer (was 8 — updates faster)
          H.bpmBuf[H.bpmI % 4] = (uint8_t)constrain((int)b, 30, 200);
          H.bpmI++;
          H.beatMs = now;
          H.flash  = true;
          // Average only filled slots for responsive display
          uint32_t s = 0; uint8_t c = 0;
          for (int j = 0; j < 4; j++) {
            if (H.bpmBuf[j] > 0) { s += H.bpmBuf[j]; c++; }
          }
          if (c >= 1) H.bpm = (float)(s / c);
        }
      }
      H.lastPkMs = now;
    }
  }

  // ── lastAC update — MUST happen EVERY sample ───────────────────
  H.lastAC = acIR;

  // ── SpO2 accumulation ─────────────────────────────────────────
  H.acIRsum += fabsf(acIR);
  H.acRsum  += fabsf(acRed);
  H.dcIRsum += H.dcIR;
  H.dcRsum  += H.dcRed;
  H.spo2N++;

  if (H.spo2N >= 400) {
    float rIR  = H.acIRsum / H.dcIRsum;
    float rRed = H.acRsum  / H.dcRsum;
    if (rIR > 0.001f) {
      float R = rRed / rIR;
      float s = -45.060f * R * R + 30.354f * R + 94.845f;
      H.spo2 = (uint8_t)constrain((int)s, 70, 100);
    }
    H.acIRsum = H.acRsum = H.dcIRsum = H.dcRsum = 0;
    H.spo2N = 0;
  }

}

// ════════════════════════════════════════════════════════════════
//  READ MAX30100 FIFO
// ════════════════════════════════════════════════════════════════

// ════════════════════════════════════════════════════════════════
//  READ MAX30100 FIFO [FIXED - v4.2]
//  
//  ★ FIX 1: FIFO overflow loop — now actually reads samples between resets
//  ★ FIX 2: I2C buffer limit (32 bytes) — reads in chunks if needed
//  ★ FIX 3: Added 1-second sensor value debug print
// ════════════════════════════════════════════════════════════════

void readMAX() {
  static uint32_t _callCount = 0;
  _callCount++;
  
  // Debug: every 200 calls (~1 second at 5ms intervals)
  if (_callCount % 200 == 1) {
    //Serial.printf("[readMAX] Call #%lu - H.ok=%d\n", _callCount, (int)H.ok);
  }
  
  if (!H.ok) {
    if (_callCount % 200 == 1) //Serial.println("  → H.ok is FALSE, returning early!");
    return;
  }

  // Check for FIFO overflow FIRST
  uint8_t ovf = maxR8(MAX_FIFO_OVF);
  
  // Get write/read pointers BEFORE any reset
  uint8_t wr = maxR8(MAX_FIFO_WR);
  uint8_t rd = maxR8(MAX_FIFO_RD);
  
  // Calculate available samples with proper wrap-around
  int n = (wr >= rd) ? (wr - rd) : (16 + wr - rd);
  
  // ── Debug print every 1 second ────────────────────────────────
  static uint32_t _dbgMs = 0;
  if (millis() - _dbgMs >= 1000) {
    _dbgMs = millis();
    
    // Read a single sample to check sensor values (don't affect FIFO state much)
    uint8_t dbgIR_H=0, dbgIR_L=0, dbgRed_H=0, dbgRed_L=0;
    if (n > 0) {
      Wire.beginTransmission(MAX_ADDR);
      Wire.write(MAX_FIFO_DATA);
      Wire.endTransmission(false);
      if (Wire.requestFrom(MAX_ADDR, (uint8_t)4) == 4) {
        dbgIR_H = Wire.read(); dbgIR_L = Wire.read();
        dbgRed_H = Wire.read(); dbgRed_L = Wire.read();
      }
    }
    uint16_t dbgIR = ((uint16_t)dbgIR_H << 8) | dbgIR_L;
    uint16_t dbgRed = ((uint16_t)dbgRed_H << 8) | dbgRed_L;
    
    //Serial.printf("[MAX30100] IR=%u RED=%u | finger=%d peakAmp=%.1f BPM=%.0f SpO2=%d | FIFO: wr=%d rd=%d n=%d ovf=%d\n",                  dbgIR, dbgRed, (int)H.finger, H.peakAmp, H.bpm, H.spo2,               (int)wr, (int)rd, n, (int)ovf);
  }
  
  // ── Handle overflow: reset AND read all remaining samples ─────
  if (ovf > 0) {
    if (_callCount % 200 == 1) {
      //Serial.printf("  → Overflow (ovf=%d), reading %d remaining samples then resetting\n", ovf, n);
    }
    
    // ★ FIX: Read the 15 remaining samples BEFORE resetting
    // The FIFO holds 16 samples; during overflow, 15 are kept + 1 lost
    // n will be 15 (wr wraps to 0, rd stays where it was)
    if (n > 0 && n <= 15) {
      // Read in chunks of 8 samples (32 bytes) to stay within I2C buffer
      int remaining = n;
      int offset = 0;
      
      while (remaining > 0) {
        int chunk = (remaining > 8) ? 8 : remaining;
        int bytesToRead = chunk * 4;
        
        Wire.beginTransmission(MAX_ADDR);
        Wire.write(MAX_FIFO_DATA);  // FIFO auto-increments read pointer
        Wire.endTransmission(false);
        
        int bytesRead = (int)Wire.requestFrom(MAX_ADDR, (uint8_t)bytesToRead);
        
        int samplesThisChunk = bytesRead / 4;
        for (int i = 0; i < samplesThisChunk; i++) {
          uint16_t ir  = ((uint16_t)Wire.read() << 8) | Wire.read();
          uint16_t red = ((uint16_t)Wire.read() << 8) | Wire.read();
          maxProcessSample(ir, red);
        }
        
        remaining -= chunk;
        offset += chunk;
      }
    }
    
    // Now reset the FIFO
    maxW(MAX_FIFO_WR,  0);
    maxW(MAX_FIFO_OVF, 0);
    maxW(MAX_FIFO_RD,  0);
    return;
  }

  // ── Normal FIFO read (no overflow) ────────────────────────────
  if (_callCount % 200 == 1) {
    //Serial.printf("  wr=%d, rd=%d, n=%d\n", (int)wr, (int)rd, n);
  }

  if (n <= 0) {
    if (_callCount % 200 == 1) //Serial.println("  → FIFO empty");
    return;
  }

  // ★ FIX: Read in chunks to respect 32-byte I2C buffer limit
  int remaining = n;
  
  while (remaining > 0) {
    int chunk = (remaining > 8) ? 8 : remaining;
    int bytesToRead = chunk * 4;
    
    Wire.beginTransmission(MAX_ADDR);
    Wire.write(MAX_FIFO_DATA);
    Wire.endTransmission(false);
    
    int bytesRead = (int)Wire.requestFrom(MAX_ADDR, (uint8_t)bytesToRead);
    
    int samplesThisChunk = bytesRead / 4;
    for (int i = 0; i < samplesThisChunk; i++) {
      uint16_t ir  = ((uint16_t)Wire.read() << 8) | Wire.read();
      uint16_t red = ((uint16_t)Wire.read() << 8) | Wire.read();
      maxProcessSample(ir, red);
    }
    
    remaining -= chunk;
  }
  
  if (_callCount % 200 == 1) {
    //Serial.printf("  Processed %d samples\n", n);
  }
}

// ════════════════════════════════════════════════════════════════
//  BATTERY ADC
// ════════════════════════════════════════════════════════════════

void readBattery() {
  if (millis() - batt.lastMs < 15000) return;
  batt.lastMs = millis();
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) { sum += analogRead(BATT_PIN); delayMicroseconds(500); }
  float adc = sum / 16.0f;
  batt.v   = constrain((adc / 4095.0f) * 3.3f * BATT_RATIO, 2.5f, 5.0f);
  batt.pct = (uint8_t)constrain((batt.v - BATT_EMPTY) / (BATT_FULL - BATT_EMPTY) * 100.0f, 0, 100);
}

// ════════════════════════════════════════════════════════════════
//  GPS PARSING [FIXED]
//
//  ★ FIX 1: Speed Update Issue
//  Problem: G.spd was not updating after satellite lock
//  Solution: Removed isUpdated() check for speed — use isValid() instead
//           GPS speed value persists and updates frequently, but isUpdated()
//           only fires when value actually changes from previous
//
//  ★ FIX 2: Date Persistence Issue  
//  Problem: G.dV toggle made date disappear randomly
//  Solution: Set G.dV=true once when date valid, keep it true
//           (date doesn't change every second like time does)
// ════════════════════════════════════════════════════════════════

void parseGPS() {
  int encodeCount = 0;
  while (GPSSerial.available()) {
    if (gps.encode(GPSSerial.read())) {
      encodeCount++;
    }
  }
  
  if (encodeCount > 0) {
    gpsUpdateCounter += encodeCount;
  }
  
  if (millis() - gpsLastResetMs >= 1000) {
    gpsCurrentRate = gpsUpdateCounter;
    gpsUpdateCounter = 0;
    gpsLastResetMs = millis();
    Serial.printf("[GPS] Fix Rate: %d Hz\n", (int)gpsCurrentRate);
  }
  
  if (gps.location.isUpdated()) {
    G.valid = gps.location.isValid();
    if (G.valid) { G.lat = gps.location.lat(); G.lon = gps.location.lng(); }
  }
  
  if (gps.altitude.isValid())   G.alt  = gps.altitude.meters();
  
  if (gps.speed.isValid()) {
    G.spd = gps.speed.kmph();
  } else {
    G.spd = 0;
  }
  
  if (gps.course.isValid())     G.crs  = gps.course.deg();
  if (gps.satellites.isValid()) G.sats = gps.satellites.value();
  if (gps.hdop.isValid())       G.hdop = gps.hdop.value();
  
  if (gps.time.isValid()) {
    G.tV = true;
    G.hr = gps.time.hour();
    G.mn = gps.time.minute();
    G.sc = gps.time.second();
  }
  
  if (gps.date.isValid()) {
    G.dV = true;
    G.dy = gps.date.day();
    G.mo = gps.date.month();
    G.yr = gps.date.year();
  }
}

// ════════════════════════════════════════════════════════════════
//  TRIP STATS UPDATE
// ════════════════════════════════════════════════════════════════

void updateTrip() {
  if (!G.valid) return;
  if (G.spd > trip.maxSpd) trip.maxSpd = G.spd;
  if (trip.trk && trip.lLat != 0) {
    double d = haversine(trip.lLat, trip.lLon, G.lat, G.lon);
    if (d > 1 && d < 300) trip.dist += d;
  }
  trip.lLat = G.lat;
  trip.lLon = G.lon;
  trip.trk  = true;
}

// ════════════════════════════════════════════════════════════════
//  HAVERSINE — great-circle distance in metres
// ════════════════════════════════════════════════════════════════

uint8_t getGPSUpdateRate() {
  return gpsCurrentRate;
}

double haversine(double a1, double o1, double a2, double o2) {
  const double R = 6371000;
  double dA = (a2 - a1) * DEG_TO_RAD;
  double dO = (o2 - o1) * DEG_TO_RAD;
  double a  = sin(dA / 2) * sin(dA / 2) +
              cos(a1 * DEG_TO_RAD) * cos(a2 * DEG_TO_RAD) *
              sin(dO / 2) * sin(dO / 2);
  return R * 2 * atan2(sqrt(a), sqrt(1 - a));
}
