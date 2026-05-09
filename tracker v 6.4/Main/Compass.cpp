// ════════════════════════════════════════════════════════════════
//  COMPASS.CPP — QMC5883L Magnetometer
//  Screen: 240×280 | Body sprite: 240×226 (origin 0,0)
//  All drawing via GFX pointer (sprite context, no flicker)
// ════════════════════════════════════════════════════════════════

#include "Compass.h"
#include "UI_Elements.h"

#define QMC_ADDR     0x0D
#define QMC_DATA_X_L 0x00
#define QMC_STATUS   0x06
#define QMC_CONF_1   0x09
#define QMC_CONF_2   0x0A
#define QMC_PERIOD   0x0B
#define QMC_CHIP_ID  0x0D

CompassData C_sens;

// ── I2C helpers ──────────────────────────────────────────────────
static void qmcW(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(QMC_ADDR);
  Wire.write(reg); Wire.write(val);
  Wire.endTransmission();
}
static uint8_t qmcR8(uint8_t reg) {
  Wire.beginTransmission(QMC_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(QMC_ADDR, (uint8_t)1);
  return Wire.available() ? Wire.read() : 0;
}

// ════════════════════════════════════════════════════════════════
//  INIT
// ════════════════════════════════════════════════════════════════
bool compassInit() {
  delay(10);
  uint8_t id = qmcR8(QMC_CHIP_ID);
  Serial.printf("QMC5883L ID: 0x%02X\n", id);
  if (id == 0x00 || id == 0x1E) { C_sens.ok = false; return false; }
  qmcW(QMC_CONF_2, 0x80);  // Soft reset
  qmcW(QMC_PERIOD, 0x01);
  qmcW(QMC_CONF_1, 0x0D);  // OSR:512 Range:8G ODR:10Hz Continuous
  delay(10);
  C_sens.ok = true;
  Serial.println("QMC5883L OK");
  return true;
}

// ════════════════════════════════════════════════════════════════
//  READ
// ════════════════════════════════════════════════════════════════
void readCompass() {
  if (!C_sens.ok) return;
  uint8_t status = qmcR8(QMC_STATUS);
  if (!(status & 0x01)) {
    static uint32_t lastDebug = 0;
    if (millis() - lastDebug > 1000) {
      lastDebug = millis();
      Serial.printf("[Compass] Status register 0x%02X - no data ready\n", status);
    }
    return;
  }

  Wire.beginTransmission(QMC_ADDR);
  Wire.write(QMC_DATA_X_L);
  if (Wire.endTransmission(false) != 0) {
    static uint32_t lastDebug2 = 0;
    if (millis() - lastDebug2 > 1000) {
      lastDebug2 = millis();
      Serial.println("[Compass] I2C transmission failed");
    }
    C_sens.valid = false;
    return;
  }
  Wire.requestFrom(QMC_ADDR, (uint8_t)6);
  if (Wire.available() < 6) {
    static uint32_t lastDebug3 = 0;
    if (millis() - lastDebug3 > 1000) {
      lastDebug3 = millis();
      Serial.printf("[Compass] Wanted 6 bytes, got %d\n", Wire.available());
    }
    C_sens.valid = false;
    return;
  }

  uint8_t buf[6];
  for (int i = 0; i < 6; i++) buf[i] = Wire.read();
  C_sens.rawX = (int16_t)((buf[1] << 8) | buf[0]);
  C_sens.rawY = (int16_t)((buf[3] << 8) | buf[2]);
  C_sens.rawZ = (int16_t)((buf[5] << 8) | buf[4]);

  float hdg = atan2f((float)C_sens.rawY, (float)C_sens.rawX) * RAD_TO_DEG - 90.0f;
  if (hdg < 0.0f)    hdg += 360.0f;
  if (hdg >= 360.0f) hdg -= 360.0f;

  // Shortest-path smoothing
  float diff = hdg - C_sens.heading;
  if (diff >  180.0f) diff -= 360.0f;
  if (diff < -180.0f) diff += 360.0f;
  C_sens.heading += 0.2f * diff;
  if (C_sens.heading < 0.0f)    C_sens.heading += 360.0f;
  if (C_sens.heading >= 360.0f) C_sens.heading -= 360.0f;

  C_sens.valid = true;
  static uint32_t lastGood = 0;
  if (millis() - lastGood > 2000) {
    lastGood = millis();
    Serial.printf("[Compass] ✅ X=%6d Y=%6d Z=%6d Heading=%6.1f°\n", C_sens.rawX, C_sens.rawY, C_sens.rawZ, C_sens.heading);
  }
}

// ════════════════════════════════════════════════════════════════
//  HELPERS
// ════════════════════════════════════════════════════════════════
static const char* cardinalDir(float h) {
  const char* d[] = {"N","NE","E","SE","S","SW","W","NW"};
  return d[(int)((h + 22.5f) / 45.0f) % 8];
}

// RGB565 helper
static uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// ── Color palette ─────────────────────────────────────────────
#define COL_RING      rgb( 30,180,210)   // Cyan ring
#define COL_RING2     rgb( 10, 80,100)   // Inner ring dim
#define COL_NORTH     rgb(230, 40, 40)   // Red — North
#define COL_SOUTH     rgb(220,220,220)   // White — South
#define COL_PIVOT     rgb(200,200,200)   // Pivot circle
#define COL_TICK_MAJ  rgb( 30,180,210)   // Major tick cyan
#define COL_TICK_MED  rgb( 80,120,130)   // Medium tick
#define COL_TICK_MIN  rgb( 40, 70, 80)   // Minor tick
#define COL_CARD_N    rgb(230, 40, 40)   // N label red
#define COL_CARD_ESW  rgb( 30,180,210)   // E/S/W label cyan
#define COL_INTER     rgb( 90,130,140)   // NE/SE etc label
#define COL_HDG_VAL   rgb(255,255,255)   // Heading number white
#define COL_HDG_DEG   rgb(100,180,200)   // "°" symbol
#define COL_DIR_BG    rgb(  8, 40, 55)   // Direction badge bg
#define COL_DIR_TXT   rgb( 30,210,240)   // Direction badge text
#define COL_INFO_BG   rgb(  6, 28, 38)   // Info row bg
#define COL_INFO_LBL  rgb( 70,110,120)   // Info label dim
#define COL_INFO_VAL  rgb(180,220,230)   // Info value
#define COL_ERR       rgb(220, 60, 60)   // Error red

// ════════════════════════════════════════════════════════════════
//  DRAW COMPASS ROSE DIAL
//  cx,cy = center in sprite coords   r = outer radius
//  heading = current magnetic heading (degrees, 0=North)
// ════════════════════════════════════════════════════════════════
static void drawRose(int cx, int cy, int r, float heading) {

  // ── Outer glow rings ──────────────────────────────────────────
  GFX->drawCircle(cx, cy, r + 2, COL_RING2);
  GFX->drawCircle(cx, cy, r + 1, COL_RING2);
  GFX->drawCircle(cx, cy, r,     COL_RING);
  GFX->drawCircle(cx, cy, r - 1, COL_RING);

  // ── Inner background fill ─────────────────────────────────────
  GFX->fillCircle(cx, cy, r - 2, C_BG);

  // ── Inner ring guide ──────────────────────────────────────────
  GFX->drawCircle(cx, cy, r - 8, COL_RING2);

  // ── Tick marks & cardinal labels ─────────────────────────────
  // Rose rotates with heading — tick at angle (deg - heading)
  for (int deg = 0; deg < 360; deg += 5) {
    float rad   = (deg - heading) * DEG_TO_RAD;
    float sinR  = sinf(rad);
    float cosR  = cosf(rad);

    bool isCard   = (deg % 90 == 0);   // N E S W
    bool isInter  = (deg % 45 == 0);   // NE SE SW NW
    bool isMaj    = (deg % 30 == 0);   // 30° marks
    bool isMed    = (deg % 10 == 0);   // 10° marks

    int outer = r - 2;
    int inner;
    uint16_t col;

    if (isCard || isInter) {
      inner = r - 14;
      col   = isCard ? COL_TICK_MAJ : COL_TICK_MED;
    } else if (isMaj) {
      inner = r - 10;
      col   = COL_TICK_MED;
    } else if (isMed) {
      inner = r - 7;
      col   = COL_TICK_MIN;
    } else {
      inner = r - 4;
      col   = COL_TICK_MIN;
    }

    int x1 = cx + (int)(outer * sinR);
    int y1 = cy - (int)(outer * cosR);
    int x2 = cx + (int)(inner * sinR);
    int y2 = cy - (int)(inner * cosR);
    GFX->drawLine(x1, y1, x2, y2, col);

    // Cardinal & intercardinal labels
    if (isCard || isInter) {
      const char* cardLabels[] = {"N","NE","E","SE","S","SW","W","NW"};
      int idx = deg / 45;
      int lx = cx + (int)((r - 22) * sinR);
      int ly = cy - (int)((r - 22) * cosR);
      GFX->setTextDatum(MC_DATUM);
      GFX->setTextSize(1);
      if (isCard) {
        GFX->setTextColor(deg == 0 ? COL_CARD_N : COL_CARD_ESW, C_BG);
      } else {
        GFX->setTextColor(COL_INTER, C_BG);
      }
      GFX->drawString(cardLabels[idx], lx, ly);
    }
  }
}

// ── Draw the fixed North needle (always points up) ────────────
static void drawNeedle(int cx, int cy, int r) {
  int nLen = r - 26;   // North tip length
  int sLen = r - 52;   // South tail length (shorter)
  int nW   = 4;        // half-width at base

  // North half — red filled triangle
  for (int w = -nW; w <= nW; w++) {
    float taper = 1.0f - (float)abs(w) / (float)(nW + 1);
    int   tipX  = cx + (int)(w * 0.05f);
    GFX->drawLine(cx + w, cy, tipX, cy - (int)(nLen * taper + nLen * (1.0f - taper)), COL_NORTH);
  }
  // Solid north tip
  for (int w = -2; w <= 2; w++)
    GFX->drawLine(cx + w, cy - nLen / 2, cx, cy - nLen, COL_NORTH);

  // South half — white
  for (int w = -nW; w <= nW; w++) {
    float taper = 1.0f - (float)abs(w) / (float)(nW + 1);
    GFX->drawLine(cx + w, cy, cx + (int)(w * 0.15f), cy + (int)(sLen * taper), COL_SOUTH);
  }

  // Pivot circle
  GFX->fillCircle(cx, cy, nW + 3, COL_RING);
  GFX->fillCircle(cx, cy, nW + 1, COL_PIVOT);
  GFX->fillCircle(cx, cy, 2, C_BG);
}

// ════════════════════════════════════════════════════════════════
//  drawCompassPage  — full-screen compass rose UI
//  Sprite body area: 240 wide × 226 tall, coords (0,0)→(239,225)
// ════════════════════════════════════════════════════════════════
void drawCompassPage() {

  // ── Sensor not found ─────────────────────────────────────────
  if (!C_sens.ok) {
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(1);
    GFX->setTextColor(COL_ERR, C_BG);
    GFX->drawString("QMC5883L not found", SCR_W / 2, 90);
    GFX->setTextColor(COL_INFO_LBL, C_BG);
    GFX->drawString("Check I2C 0x0D", SCR_W / 2, 108);
    return;
  }

  // ── Layout constants ──────────────────────────────────────────
  // Body = 240×226. Compass rose centered horizontally,
  // placed in upper ~70% to leave room for info strip at bottom.
  const int CX   = 120;         // horizontal center
  const int R    = 96;          // rose radius — fits 240px wide (2*96+24 margin)
  const int CY   = R + 6;       // vertical center: 6px top margin + radius = 102

  // ── Draw rose (rotates with heading) ─────────────────────────
  if (C_sens.valid) {
    drawRose(CX, CY, R, C_sens.heading);
    drawNeedle(CX, CY, R);
  } else {
    // No valid reading — draw static ring with "--"
    GFX->drawCircle(CX, CY, R,     COL_RING2);
    GFX->drawCircle(CX, CY, R - 1, COL_RING2);
    GFX->fillCircle(CX, CY, R - 2, C_BG);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(COL_INFO_LBL, C_BG);
    GFX->setTextSize(2);
    GFX->drawString("--", CX, CY);
  }

  // ── Heading value inside rose (center) ───────────────────────
  if (C_sens.valid) {
    char hdgBuf[8];
    snprintf(hdgBuf, sizeof(hdgBuf), "%d", (int)C_sens.heading);

    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(2);
    GFX->setTextColor(COL_HDG_VAL, C_BG);
    GFX->drawString(hdgBuf, CX, CY - 10);

    GFX->setTextSize(1);
    GFX->setTextColor(COL_HDG_DEG, C_BG);
    GFX->drawString("degrees", CX, CY + 8);
  }

  // ── Bottom info strip ─────────────────────────────────────────
  // Starts below rose: CY + R + 8 = 102 + 96 + 8 = 206
  const int STRIP_Y = CY + R + 8;   // 206
  const int STRIP_H = 226 - STRIP_Y; // remaining pixels (~20)

  // Direction badge — centered
  if (C_sens.valid) {
    const char* dir = cardinalDir(C_sens.heading);
    // Badge bg
    GFX->fillRoundRect(CX - 38, STRIP_Y, 76, STRIP_H - 2, 5, COL_DIR_BG);
    GFX->drawRoundRect(CX - 38, STRIP_Y, 76, STRIP_H - 2, 5, COL_RING);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(2);
    GFX->setTextColor(COL_DIR_TXT, COL_DIR_BG);
    GFX->drawString(dir, CX, STRIP_Y + (STRIP_H - 2) / 2);

    // Left info: X field
    GFX->fillRoundRect(2, STRIP_Y, 54, STRIP_H - 2, 4, COL_INFO_BG);
    GFX->setTextSize(1);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(COL_INFO_LBL, COL_INFO_BG);
    GFX->drawString("Mag X", 29, STRIP_Y + 5);
    char xbuf[8]; snprintf(xbuf, sizeof(xbuf), "%d", (int)C_sens.rawX);
    GFX->setTextColor(COL_INFO_VAL, COL_INFO_BG);
    GFX->drawString(xbuf, 29, STRIP_Y + 14);

    // Right info: Y field
    GFX->fillRoundRect(184, STRIP_Y, 54, STRIP_H - 2, 4, COL_INFO_BG);
    GFX->setTextColor(COL_INFO_LBL, COL_INFO_BG);
    GFX->drawString("Mag Y", 211, STRIP_Y + 5);
    char ybuf[8]; snprintf(ybuf, sizeof(ybuf), "%d", (int)C_sens.rawY);
    GFX->setTextColor(COL_INFO_VAL, COL_INFO_BG);
    GFX->drawString(ybuf, 211, STRIP_Y + 14);
  }
}

// ════════════════════════════════════════════════════════════════
//  drawCompassRaw  — raw XYZ numeric page (unchanged logic)
// ════════════════════════════════════════════════════════════════
void drawCompassRaw() {
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextSize(1);

  if (!C_sens.ok) {
    GFX->setTextColor(COL_ERR, C_BG);
    GFX->drawString("QMC5883L not found", SCR_W / 2, BODY_H / 2);
    return;
  }

  // Card background
  int cardY = 4;
  GFX->fillRoundRect(4, cardY, SCR_W - 8, 152, 6, COL_INFO_BG);
  GFX->drawRoundRect(4, cardY, SCR_W - 8, 152, 6, COL_RING);

  // Accent bar
  GFX->fillRoundRect(4, cardY, 4, 152, 3, COL_TICK_MAJ);

  // Title
  GFX->setTextColor(COL_DIR_TXT, COL_INFO_BG);
  GFX->drawString("RAW MAGNETOMETER DATA", SCR_W / 2, cardY + 12);

  // Divider
  GFX->drawFastHLine(14, cardY + 22, SCR_W - 28, COL_RING2);

  auto rawRow = [&](const char* label, int16_t val, uint16_t col, int yPos) {
    // Row bg stripe (alternating)
    GFX->setTextDatum(ML_DATUM);
    GFX->setTextColor(COL_INFO_LBL, COL_INFO_BG);
    GFX->drawString(label, 18, yPos);
    char buf[10]; snprintf(buf, sizeof(buf), "%d", (int)val);
    GFX->setTextDatum(MR_DATUM);
    GFX->setTextColor(col, COL_INFO_BG);
    GFX->drawString(buf, SCR_W - 18, yPos);
  };

  if (C_sens.valid) {
    int ry = cardY + 36;
    rawRow("Mag X", C_sens.rawX, rgb(230,80,80),  ry);       ry += 32;
    rawRow("Mag Y", C_sens.rawY, rgb(80,210,80),  ry);       ry += 32;
    rawRow("Mag Z", C_sens.rawZ, rgb(80,130,240), ry);       ry += 32;
    rawRow("Heading", (int16_t)C_sens.heading, COL_HDG_VAL, ry);
  } else {
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(COL_INFO_LBL, COL_INFO_BG);
    GFX->drawString("Waiting for data...", SCR_W / 2, cardY + 76);
  }

  // Status bar
  int stY = 162;
  GFX->fillRoundRect(4, stY, SCR_W - 8, 40, 6, COL_DIR_BG);
  GFX->drawRoundRect(4, stY, SCR_W - 8, 40, 6, COL_RING);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextSize(1);
  GFX->setTextColor(COL_INFO_LBL, COL_DIR_BG);
  GFX->drawString("I2C Addr : 0x0D", 14, stY + 10);
  GFX->drawString("Sensor   :", 14, stY + 24);
  GFX->setTextColor(C_sens.ok ? rgb(60,220,60) : COL_ERR, COL_DIR_BG);
  GFX->drawString(C_sens.ok ? "QMC5883L OK" : "NOT FOUND", 90, stY + 24);
}