#include "MLX90614.h"

// Private - dedicated bus for MLX only
static Adafruit_MLX90614 mlx;
static TwoWire *mlxBus = nullptr;

float mlxObjTemp = 0;
float mlxAmbTemp = 0;
uint32_t mlxReadTime = 0;
bool mlxInitialized = false;

void mlxInit(TwoWire &wireBus) {
  Serial.println("\n=== MLX90614 INIT (Dedicated Bus) ===");
  Serial.printf("I2C Pins: SDA=%d, SCL=%d @ %dHz\n", 
                I2C1_SDA, I2C1_SCL, I2C1_SPEED);

  mlxBus = &wireBus;
  
  // I2C Scanner on dedicated bus
  Serial.println("Scanning MLX bus...");
  uint8_t count = 0;
  for(uint8_t addr = 1; addr < 127; addr++) {
    mlxBus->beginTransmission(addr);
    if(mlxBus->endTransmission() == 0) {
      Serial.printf("  Found: 0x%02X", addr);
      if(addr == 0x5A) Serial.print(" ← MLX90614");
      Serial.println();
      count++;
    }
  }
  
  if(count == 0) {
    Serial.println("ERROR: No device on MLX bus!");
    mlxInitialized = false;
    return;
  }

  // Init with dedicated bus
  delay(100);
  if (!mlx.begin(MLX_ADDR, mlxBus)) {
    Serial.println("ERROR: MLX90614 begin() failed!");
    mlxInitialized = false;
    return;
  }

  mlxInitialized = true;
  Serial.println("MLX90614 OK on dedicated bus!");
  
  // First reading
  mlxObjTemp = mlx.readObjectTempC();
  mlxAmbTemp = mlx.readAmbientTempC();
  mlxReadTime = millis();
  
  Serial.printf("Object: %.2f°C, Ambient: %.2f°C\n", mlxObjTemp, mlxAmbTemp);
  Serial.println("===============================\n");
}

void mlxReadTemps() {
  if (!mlxInitialized || mlxBus == nullptr) return;
  
  // Quick check
  mlxBus->beginTransmission(MLX_ADDR);
  if (mlxBus->endTransmission() != 0) {
    Serial.println("MLX: Lost connection!");
    mlxInitialized = false;
    return;
  }
  
  mlxObjTemp = mlx.readObjectTempC();
  mlxAmbTemp = mlx.readAmbientTempC();
  mlxReadTime = millis();
}

bool isMLXDataFresh(uint32_t maxAgeMs) {
  return mlxInitialized && ((millis() - mlxReadTime) < maxAgeMs);
}

// ════════════════════════════════════════════════════════════════
//  MLX90614 — Anti-Aliased Professional Gauge
//  Rendering strategy:
//    • drawSmoothArc  → hardware AA arcs, zero jagged pixels
//    • Dedicated sprite (double-buffer) → zero flicker
//    • Dirty-flag guard → only redraw when value changes
//    • Exponential interpolation → smooth needle animation
// ════════════════════════════════════════════════════════════════

// ── Dedicated frame-buffer sprite ────────────────────────────────
static TFT_eSprite mlxSpr(&tft);
static bool        mlxSprReady  = false;

static void mlxSprInit() {
  if (mlxSprReady) return;
  mlxSprReady = (mlxSpr.createSprite(SCR_W, BODY_H) != nullptr);
  if (mlxSprReady) mlxSpr.setColorDepth(16);
}

// ── Interpolated display values ───────────────────────────────────
static float   mlxDispObj  = -999.0f;
static float   mlxDispAmb  = -999.0f;
static bool    mlxDispInit = false;

// Returns true when displayed value moved enough to warrant a redraw
static bool mlxInterpolate(bool fresh) {
  if (!fresh) return false;

  if (!mlxDispInit || mlxDispObj < -900.0f) {
    mlxDispObj  = mlxObjTemp;
    mlxDispAmb  = mlxAmbTemp;
    mlxDispInit = true;
    return true;
  }

  const float k     = 0.10f;          // ease factor (10 % per call)
  float newObj = mlxDispObj + (mlxObjTemp - mlxDispObj) * k;
  float newAmb = mlxDispAmb + (mlxAmbTemp - mlxDispAmb) * k;

  // Only flag dirty if displayed value moved > 0.05 °C (avoids idle redraws)
  bool changed = (fabsf(newObj - mlxDispObj) > 0.05f ||
                  fabsf(newAmb - mlxDispAmb) > 0.05f);
  mlxDispObj = newObj;
  mlxDispAmb = newAmb;
  return changed;
}

// ── Dirty-state tracking (skip push when nothing changed) ─────────
static float   mlxLastPushedObj = -999.0f;
static float   mlxLastPushedAmb = -999.0f;
static bool    mlxLastFresh     = false;

// ── RGB565 helper ─────────────────────────────────────────────────
static inline uint16_t rgb565(uint8_t r5, uint8_t g6, uint8_t b5) {
  return ((uint16_t)r5 << 11) | ((uint16_t)g6 << 5) | b5;
}

// ── Multi-zone heat colour (smooth gradient) ──────────────────────
static uint16_t mlxHeatColor(float t) {
  t = constrain(t, 10.0f, 80.0f);
  float n = (t - 10.0f) / 70.0f;   // 0 → 1

  if (n < 0.20f) {                   // deep blue → blue
    uint8_t b = 20 + (uint8_t)(n / 0.20f * 11);
    return rgb565(0, 0, b);
  }
  if (n < 0.40f) {                   // blue → cyan
    float s = (n - 0.20f) / 0.20f;
    return rgb565(0, (uint8_t)(s * 50), 31);
  }
  if (n < 0.60f) {                   // cyan → green
    float s = (n - 0.40f) / 0.20f;
    return rgb565(0, (uint8_t)(50 + s * 13), (uint8_t)(31 - s * 31));
  }
  if (n < 0.80f) {                   // green → yellow
    float s = (n - 0.60f) / 0.20f;
    return rgb565((uint8_t)(s * 31), 63, 0);
  }
                                      // yellow → red
  float s = (n - 0.80f) / 0.20f;
  return rgb565(31, (uint8_t)(63 - s * 63), 0);
}

// ── Draw one AA arc segment (wraps drawSmoothArc) ─────────────────
//  drawSmoothArc(x,y, r, ir, startAngle, endAngle, fgCol, bgCol, smooth)
//  Angles: 0=top, clockwise. We remap from our math convention.
//  Our A0=145° (math, CCW from right) → TFT: 145-90=55° from top CW ... 
//  Simpler: use fillArc equivalent via two drawSmoothArc calls with bg.
//
//  TFT_eSPI drawSmoothArc convention:
//    angle 0   = 12-o'clock (top), increases clockwise
//    inner radius = r - thickness
//
static void mlxSmArc(TFT_eSprite &sp,
                     int cx, int cy,
                     float r, float thickness,
                     float mathA0, float mathA1,   // math degrees (0=right,CCW)
                     uint16_t col, uint16_t bgCol) {
  // Convert math angle → TFT_eSPI angle (0=top, CW)
  // TFT_angle = 90 - math_angle   (then keep in 0..360)
  auto toTFT = [](float a) -> float {
    float t = 90.0f - a;
    while (t <   0.0f) t += 360.0f;
    while (t > 360.0f) t -= 360.0f;
    return t;
  };

  float t0 = toTFT(mathA1);   // note: A1 becomes start because CW flip
  float t1 = toTFT(mathA0);

  // Ensure t0 < t1 (modular)
  if (t1 < t0) t1 += 360.0f;

  int ir = (int)(r - thickness);
  if (ir < 1) ir = 1;

  sp.drawSmoothArc(cx, cy, (int)r, ir,
                   (uint32_t)t0, (uint32_t)t1,
                   col, bgCol, false);
}

// ── Draw the static background of the gauge (redrawn only once) ───
static void mlxDrawBackground(int cx, int gCY, int gR,
                               float A0, float SPAN) {
  // Outer subtle ring
  mlxSpr.drawSmoothCircle(cx, gCY, gR + 12, 0x2104, C_BG);
  mlxSpr.drawSmoothCircle(cx, gCY, gR + 11, 0x1082, C_BG);

  // Background track (full sweep, dark)
  mlxSmArc(mlxSpr, cx, gCY, gR, 10,
           A0, A0 + SPAN, 0x2104, C_BG);

  // Zone arc (colour gradient, full sweep)
  // Draw in 50 small steps for smooth gradient
  const int steps = 50;
  for (int i = 0; i < steps; i++) {
    float t0 = A0 + SPAN *  i      / steps;
    float t1 = A0 + SPAN * (i + 1) / steps;
    float tMid = A0 + SPAN * (i + 0.5f) / steps;
    float degC = 10.0f + (tMid - A0) / SPAN * 70.0f;
    // draw slightly outside → overlap prevents gaps
    mlxSmArc(mlxSpr, cx, gCY, gR, 10,
             t0 - 0.3f, t1 + 0.3f,
             mlxHeatColor(degC), C_BG);
  }

  // Inner face (clean circle over arc inner edge)
  mlxSpr.fillSmoothCircle(cx, gCY, gR - 11, C_BG, C_BG);
}

// ── Draw needle with shadow + glow ────────────────────────────────
static void mlxDrawNeedle(int cx, int gCY, float angleDeg, uint16_t nCol) {
  const int nLen  = 48;
  const int bHalf =  5;

  float rad = angleDeg * 0.01745329f;
  float cs  = cosf(rad), sn = sinf(rad);
  float prp = rad + 1.5707963f;    // perpendicular

  // tip
  int tx = cx + (int)(nLen * cs);
  int ty = gCY + (int)(nLen * sn);
  // base corners
  int bx1 = cx + (int)(bHalf * cosf(prp));
  int by1 = gCY + (int)(bHalf * sinf(prp));
  int bx2 = cx - (int)(bHalf * cosf(prp));
  int by2 = gCY - (int)(bHalf * sinf(prp));

  // shadow (+2,+2 offset, very dark)
  mlxSpr.fillTriangle(tx+2, ty+2, bx1+2, by1+2, bx2+2, by2+2, 0x0841);
  // needle body
  mlxSpr.fillTriangle(tx, ty, bx1, by1, bx2, by2, nCol);
  // edge highlight (1 px lighter line along needle)
  uint16_t hiCol = rgb565(
    ((nCol >> 11) & 0x1F) < 28 ? ((nCol >> 11) & 0x1F) + 4 : 31,
    ((nCol >>  5) & 0x3F) < 56 ? ((nCol >>  5) & 0x3F) + 8 : 63,
     (nCol        & 0x1F) < 28 ? ( nCol        & 0x1F) + 4 : 31);
  mlxSpr.drawLine(cx, gCY, tx, ty, hiCol);

  // Hub rings
  mlxSpr.fillSmoothCircle(cx, gCY, 10, 0x4208, C_BG);
  mlxSpr.fillSmoothCircle(cx, gCY,  7, nCol,   0x4208);
  mlxSpr.fillSmoothCircle(cx, gCY,  3, C_BG,   nCol);
}

// ── Main draw function ────────────────────────────────────────────
void drawMLXBody() {
  mlxSprInit();
  if (!mlxSprReady) return;

  bool fresh    = isMLXDataFresh(8000);
  bool changed  = mlxInterpolate(fresh);
  bool freshChg = (fresh != mlxLastFresh);

  // Skip push if nothing changed
  if (!changed && !freshChg) {
    mlxSpr.pushSprite(0, BODY_Y);   // still push (main loop already cleared)
    GFX = &spr;
    return;
  }
  mlxLastFresh = fresh;

  // ── Layout (fixed, integer-exact) ───────────────────────────────
  // cx=120 exactly (240/2). gCY chosen so arc fits in BODY_H=226.
  const int   cx   = 120;
  const int   gCY  = 86;
  const float gR   = 66.0f;       // float for precision
  const float A0   = 145.0f;      // start angle (math deg, 0=right CCW)
  const float SPAN = 250.0f;
  const float A1   = A0 + SPAN;

  float objT   = fresh ? mlxDispObj : 20.0f;
  float needA  = A0 + constrain((objT - 10.0f) / 70.0f, 0.0f, 1.0f) * SPAN;
  uint16_t nCol = fresh ? mlxHeatColor(objT) : C_DIM;

  // ── Clear sprite ─────────────────────────────────────────────────
  mlxSpr.fillSprite(C_BG);

  // ── Static gauge background ──────────────────────────────────────
  mlxDrawBackground(cx, gCY, (int)gR, A0, SPAN);

  // ── Dark overlay beyond needle (un-filled portion) ───────────────
  if (fresh && needA < A1 - 1.0f) {
    mlxSmArc(mlxSpr, cx, gCY, gR, 10,
             needA, A1, 0x1882, C_BG);
    // Re-clean inner face (overlay may bleed)
    mlxSpr.fillSmoothCircle(cx, gCY, (int)(gR - 11), C_BG, C_BG);
  }

  // ── Tick marks (using drawSmoothLine equivalent) ──────────────────
  const int rO = (int)(gR - 13), rI = (int)(gR - 22);
  for (int i = 0; i <= 10; i++) {
    float a  = (A0 + SPAN * i / 10.0f) * 0.01745329f;
    int x0 = cx + (int)(rO * cosf(a)), y0 = gCY + (int)(rO * sinf(a));
    int x1 = cx + (int)(rI * cosf(a)), y1 = gCY + (int)(rI * sinf(a));
    mlxSpr.drawWideLine(x0, y0, x1, y1, 1.5f, 0x528A, C_BG);
  }

  // ── Needle ───────────────────────────────────────────────────────
  if (fresh) mlxDrawNeedle(cx, gCY, needA, nCol);

  // ── Labels ───────────────────────────────────────────────────────
  mlxSpr.setTextDatum(MC_DATUM);
  mlxSpr.setTextSize(1);
  mlxSpr.setTextColor(C_MLX_ACC, C_BG);
  mlxSpr.drawString("OBJECT TEMP", cx, 6);

  // Temperature value (large)
  char objStr[10];
  if (!fresh) snprintf(objStr, sizeof(objStr), "--.-");
  else        snprintf(objStr, sizeof(objStr), "%.1f", mlxDispObj);

  mlxSpr.setTextSize(4);
  mlxSpr.setTextColor(fresh ? nCol : C_DIM, C_BG);
  mlxSpr.drawString(objStr, cx, gCY - 10);

  mlxSpr.setTextSize(1);
  mlxSpr.setTextColor(C_DIM, C_BG);
  mlxSpr.drawString("\xB0""C", cx, gCY + 20);

  // Arc range labels
  mlxSpr.setTextColor(0x4208, C_BG);
  mlxSpr.drawString("10", cx - (int)gR - 2, gCY + 32);
  mlxSpr.drawString("80", cx + (int)gR + 2, gCY + 32);

  // ── Divider ───────────────────────────────────────────────────────
  const int divY = 158;
  mlxSpr.drawFastHLine(20, divY, SCR_W - 40, 0x2104);

  // ── Ambient panel ─────────────────────────────────────────────────
  const int aY = divY + 8;
  mlxSpr.setTextDatum(ML_DATUM);
  mlxSpr.setTextSize(1);
  mlxSpr.setTextColor(C_DIM, C_BG);
  mlxSpr.drawString("AMBIENT", 18, aY + 4);

  char ambStr[12];
  if (!fresh) snprintf(ambStr, sizeof(ambStr), "--.-\xB0""C");
  else        snprintf(ambStr, sizeof(ambStr), "%.1f\xB0""C", mlxDispAmb);

  mlxSpr.setTextSize(2);
  mlxSpr.setTextColor(0xC618, C_BG);
  mlxSpr.drawString(ambStr, 18, aY + 17);

  // Ambient bar (smooth rounded rect)
  float aPct = fresh ? constrain((mlxDispAmb - 10.0f) / 50.0f, 0.0f, 1.0f) : 0.0f;
  const int bX = 132, bW = 84, bHb = 10, bYb = aY + 19;
  mlxSpr.fillSmoothRoundRect(bX, bYb, bW,  bHb, 5, 0x2104, C_BG);
  if (aPct > 0.01f) {
    int fw = max(10, (int)(bW * aPct));
    mlxSpr.fillSmoothRoundRect(bX, bYb, fw, bHb, 5,
                               mlxHeatColor(mlxDispAmb), 0x2104);
  }

  // ── Status dot ────────────────────────────────────────────────────
  mlxSpr.fillSmoothCircle(SCR_W - 10, 6, 5,
                          fresh ? C_GREEN : C_RED, C_BG);

  // ── Push to TFT ───────────────────────────────────────────────────
  mlxSpr.pushSprite(0, BODY_Y);
  GFX = &spr;
}