// ════════════════════════════════════════════════════════════════
//  UI_ELEMENTS.CPP — GPS + IMU + HEALTH TRACKER v4.6
//  Author: MD IBRAHIM
//  Low-level drawing helpers, composite widgets, and format utils.
//  Functions that render into the body sprite use GFX-> (which
//  is redirected to &spr in sprite context, else &tft).
//  drawBattIcon(), drawSplash(), drawMasterMenu() write directly
//  to tft. because they are always called outside the sprite context.
// ════════════════════════════════════════════════════════════════

#include "UI_Elements.h"
#include "Compass.h"

// ════════════════════════════════════════════════════════════════
//  PRIMITIVE DRAW HELPERS
// ════════════════════════════════════════════════════════════════

void dCard(int x, int y, int w, int h, uint16_t bg) {
  GFX->fillRoundRect(x, y, w, h, 5, bg);
  GFX->drawRoundRect(x, y, w, h, 5, C_BORDER);
}

void dRow(int x, int& y, int w, int rh,
          const char* lbl, const char* val, uint16_t vc) {
  dCard(x, y, w, rh);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->setTextSize(1);
  GFX->drawString(lbl, x + 6, y + rh / 2);
  GFX->setTextDatum(MR_DATUM);
  GFX->setTextColor(vc, C_CARD);
  GFX->drawString(val, x + w - 6, y + rh / 2);
  y += rh + 2;
}

void dHBar(int x, int y, int w, int h,
           float pct, uint16_t col, uint16_t bg) {
  GFX->drawRect(x, y, w, h, C_BORDER);
  int f = (int)(pct * (w - 2));
  GFX->fillRect(x + 1, y + 1, w - 2, h - 2, bg);
  if (f > 0) GFX->fillRect(x + 1, y + 1, f, h - 2, col);
}

void dTitle(const char* t, int& y, uint16_t col) {
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(col, C_BG);
  GFX->setTextSize(1);
  GFX->drawString(t, SCR_W / 2, y + 6);
  GFX->drawFastHLine(4, y + 13, SCR_W - 8, col);
  y += 18;
}

void dAxis(int x, int y, int w, int h,
           float val, float mx, uint16_t col, const char* lbl) {
  dCard(x, y, w, h);
  int mid = x + 28, bw = w - 60, by = y + 6, bh = h - 12, cX = mid + bw / 2;
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(col, C_CARD);
  GFX->setTextSize(1);
  GFX->drawString(lbl, x + 6, y + h / 2);
  GFX->fillRect(mid + 1, by + 1, bw - 2, bh - 2, C_CARD2);
  GFX->drawFastVLine(cX, by, bh, C_BORDER);
  GFX->drawRect(mid, by, bw, bh, C_BORDER);
  float pct  = constrain(val / mx, -1, 1);
  int   fill = (int)(pct * (bw / 2));
  if      (fill > 0) GFX->fillRect(cX,        by + 1,  fill, bh - 2, col);
  else if (fill < 0) GFX->fillRect(cX + fill, by + 1, -fill, bh - 2, col);
  char nb[12]; sprintf(nb, "%.2f", val);
  GFX->setTextDatum(MR_DATUM);
  GFX->setTextColor(col, C_CARD);
  GFX->drawString(nb, x + w - 4, y + h / 2);
}

void dArc(int cx, int cy, int r, int tk,
          float pct, uint16_t fg, uint16_t bg) {
  for (int i = 0; i < tk; i++) GFX->drawCircle(cx, cy, r - i, bg);
  int end = (int)(pct * 360.0f);
  for (int deg = -90; deg < end - 90; deg += 2) {
    float rad = deg * DEG_TO_RAD;
    for (int rr = r - tk + 1; rr <= r; rr++)
      GFX->drawPixel(cx + (int)(rr * cos(rad)),
                     cy + (int)(rr * sin(rad)), fg);
  }
}

// ════════════════════════════════════════════════════════════════
//  BATTERY ICON  (always writes to tft.)
// ════════════════════════════════════════════════════════════════

void drawBattIcon(int rx, int cy, uint16_t bg) {
  int bw = 20, bh = 10, bx = rx - bw - 2;
  tft.drawRect(bx, cy - bh / 2, bw, bh, C_DIM);
  tft.fillRect(bx + bw, cy - 2, 2, 4, C_DIM);
  uint16_t fc = batt.pct > 50 ? C_GREEN : batt.pct > 20 ? C_YELLOW : C_RED;
  int fill = constrain((int)(batt.pct * (bw - 2) / 100), 0, bw - 2);
  tft.fillRect(bx + 1, cy - bh / 2 + 1, bw - 2, bh - 2, C_DARKER);
  if (fill > 0) tft.fillRect(bx + 1, cy - bh / 2 + 1, fill, bh - 2, fc);
}

// ════════════════════════════════════════════════════════════════
//  COMPASS  (uses GFX->)
// ════════════════════════════════════════════════════════════════

void drawCompass(int cx, int cy, int r, double hdg, bool valid) {
  GFX->fillCircle(cx, cy, r + 4, C_CARD);
  GFX->drawCircle(cx, cy, r + 4, C_GPS_ACC);
  GFX->drawCircle(cx, cy, r + 3, C_BORDER);
  GFX->fillCircle(cx, cy, r,     C_CARD);

  for (int d = 0; d < 360; d += 30) {
    float rad = (d - 90) * DEG_TO_RAD;
    int   len = (d % 90 == 0) ? 6 : 3;
    GFX->drawLine(cx + (r - len) * cos(rad), cy + (r - len) * sin(rad),
                  cx + r        * cos(rad), cy + r        * sin(rad),
                  (d % 90 == 0) ? C_DIM : C_BORDER);
  }

  struct { const char* t; int a; uint16_t c; } ds[] = {
    {"N", 0, C_RED}, {"E", 90, C_DIM}, {"S", 180, C_DIM}, {"W", 270, C_DIM}
  };
  for (auto& d : ds) {
    float rad = (d.a - 90) * DEG_TO_RAD;
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(d.c, C_CARD);
    GFX->setTextSize(1);
    GFX->drawString(d.t,
                    cx + (r - 9) * cos(rad),
                    cy + (r - 9) * sin(rad));
  }

  if (!valid) { GFX->fillCircle(cx, cy, 3, C_DIM); return; }

  float rad = (hdg - 90) * DEG_TO_RAD;
  int   nx  = cx + (r - 10) * cos(rad);
  int   ny  = cy + (r - 10) * sin(rad);
  int   bx  = cx - (r / 3)  * cos(rad);
  int   by2 = cy - (r / 3)  * sin(rad);

  GFX->drawLine(cx - 1, cy, nx, ny, C_RED);
  GFX->drawLine(cx + 1, cy, nx, ny, C_RED);
  GFX->fillCircle(nx, ny, 3, C_RED);
  GFX->drawLine(cx, cy, bx, by2, C_GPS_ACC);
  GFX->fillCircle(cx, cy, 4, C_WHITE);
  GFX->fillCircle(cx, cy, 2, C_BG);
}

// ════════════════════════════════════════════════════════════════
//  SPLASH SCREEN v4.6  (always writes to tft. — called before sprites)
// ════════════════════════════════════════════════════════════════

void drawSplash() {
  tft.fillScreen(C_BG);

  // ── Top decorative scanline strips ──────────────────────────
  for (int i = 0; i < 4; i++) {
    tft.drawFastHLine(0, 4 + i * 2, SCR_W, (i % 2 == 0) ? C_GPS_ACC : C_BORDER);
  }
  for (int i = 0; i < 4; i++) {
    tft.drawFastHLine(0, SCR_H - 5 + i, SCR_W, (i % 2 == 0) ? C_GPS_ACC : C_BORDER);
  }

  // ── Main card ────────────────────────────────────────────────
  tft.fillRoundRect(6, 16, SCR_W - 12, 168, 14, C_CARD);
  tft.drawRoundRect(6, 16, SCR_W - 12, 168, 14, C_GPS_ACC);
  tft.drawRoundRect(8, 18, SCR_W - 16, 164, 12, C_BORDER);

  // ── Corner accent dots ───────────────────────────────────────
  tft.fillCircle(14, 24, 3, C_GPS_ACC);
  tft.fillCircle(SCR_W - 14, 24, 3, C_GPS_ACC);
  tft.fillCircle(14, 176, 3, C_GPS_ACC);
  tft.fillCircle(SCR_W - 14, 176, 3, C_GPS_ACC);

  // ── Hexagon "chip" icon ──────────────────────────────────────
  int hcx = SCR_W / 2, hcy = 58, hr = 20;
  for (int angle = 0; angle < 360; angle += 60) {
    float a1 = (angle - 30) * DEG_TO_RAD;
    float a2 = (angle + 30) * DEG_TO_RAD;
    tft.fillTriangle(
      hcx, hcy,
      hcx + (int)(hr * cos(a1)), hcy + (int)(hr * sin(a1)),
      hcx + (int)(hr * cos(a2)), hcy + (int)(hr * sin(a2)),
      (angle / 60 % 2 == 0) ? C_GPS_ACC : 0x0378
    );
  }
  tft.fillCircle(hcx, hcy, 10, C_CARD);
  tft.drawCircle(hcx, hcy, 10, C_GPS_ACC);
  // ESP32 label inside hex
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(C_WHITE, C_CARD);
  tft.setTextSize(1);
  tft.drawString("S3", hcx, hcy);

  // ── Connector lines from hex ─────────────────────────────────
  tft.drawFastVLine(hcx, hcy + 10, 8, C_GPS_ACC);
  tft.drawFastHLine(hcx - 16, hcy, 6, C_GPS_ACC);
  tft.drawFastHLine(hcx + 10, hcy, 6, C_GPS_ACC);

  // ── Title ────────────────────────────────────────────────────
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(C_GPS_ACC, C_CARD);
  tft.setTextSize(2);
  tft.drawString("MULTITRACKER", SCR_W / 2, 90);

  // ── Version badge ────────────────────────────────────────────
  tft.fillRoundRect(SCR_W / 2 - 32, 103, 64, 18, 9, C_GPS_ACC);
  tft.setTextColor(C_BG, C_GPS_ACC);
  tft.setTextSize(1);
  tft.drawString("VERSION  4.6", SCR_W / 2, 112);

  // ── Divider ──────────────────────────────────────────────────
  tft.drawFastHLine(20, 127, SCR_W - 40, C_BORDER);

  // ── Hardware tags ────────────────────────────────────────────
  tft.setTextColor(C_IMU_ACC, C_CARD);
  tft.setTextSize(1);
  tft.drawString("ESP32-S3 N16R8  |  ST7789 240x280", SCR_W / 2, 138);
  tft.setTextColor(C_DIM, C_CARD);
  tft.drawString("ATGM336H  BMI160  MAX30100  BMP280", SCR_W / 2, 151);

  // ── Author label ─────────────────────────────────────────────
  tft.setTextDatum(MC_DATUM);
  // Author frame
  tft.drawRoundRect(SCR_W / 2 - 70, 158, 140, 18, 5, C_BORDER);
  tft.setTextColor(C_HLT_ACC, C_CARD);
  tft.setTextSize(1);
  tft.drawString("Author  MD IBRAHIM", SCR_W / 2, 167);

  // ── Progress bar (tri-color) ──────────────────────────────────
  int bMax = SCR_W - 56;
  tft.drawRoundRect(24, 188, bMax + 8, 14, 7, C_BORDER);
  tft.fillRoundRect(25, 189, bMax + 6, 12, 6, C_DARKER);
  int third = bMax / 3;
  for (int x = 0; x <= bMax; x += 2) {
    uint16_t c = x < third         ? C_GPS_ACC  :
                 x < 2 * third     ? C_IMU_ACC  : C_HLT_ACC;
    tft.fillRoundRect(26, 190, x, 10, 5, c);
    if (x % 20 == 0) delay(4);
  }

  // ── Status line ───────────────────────────────────────────────
  tft.setTextColor(C_GREEN, C_BG);
  tft.setTextSize(1);
  tft.drawString("Initializing sensors...", SCR_W / 2, 215);

  // ── Hint bar ─────────────────────────────────────────────────
  tft.fillRoundRect(10, 228, SCR_W - 20, 22, 6, C_CARD);
  tft.drawRoundRect(10, 228, SCR_W - 20, 22, 6, C_BORDER);
  tft.setTextColor(C_DIM, C_CARD);
  tft.drawString("ROTATE=nav  PRESS=menu  HOLD=back", SCR_W / 2, 239);
}

// ════════════════════════════════════════════════════════════════
//  MASTER MENU  (smartwatch-style icon grid, writes to tft.)
//  sel = currently highlighted icon index (0-5)
//  Icons: 0=GPS  1=BMI  2=HR  3=Compass  4=BMP  5=SD
// ════════════════════════════════════════════════════════════════

struct MenuItem {
  const char* label;
  const char* sym;
  uint16_t    acc;
};

const MenuItem menuItems[9] = {
  { "GPS",     "GP", C_GPS_ACC  },
  { "BMI",     "IM", C_IMU_ACC  },
  { "HR",      "HR", C_HLT_ACC  },
  { "COMPASS", "CO", C_CMP_ACC  },
  { "BMP",     "BP", C_BMP_ACC  },
  { "SD",      "SD", C_SD_ACC   },
  { "TEMP/HUM","TH", C_TH_ACC   },
  { "THERMAL", "IR", C_MLX_ACC  },
  { "AUDIO",   "AU", C_AUDIO_ACC}
};

void drawMasterMenu(uint8_t sel) {
  tft.fillScreen(C_BG);

  // ── Top bar ───────────────────────────────────────────────────
  tft.fillRect(0, 0, SCR_W, 26, 0x0820);
  tft.drawFastHLine(0, 26, SCR_W, C_GPS_ACC);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(C_GPS_ACC, 0x0820);
  tft.setTextSize(1);
  tft.drawString("MENU", 8, 13);
  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(C_DIM, 0x0820);
  tft.drawString("ROTATE=select  PRESS=open", SCR_W - 6, 13);
  // ── Grid: 3 columns × 3 rows (7 items — last row has 1+2 empty) ─────
  const int COLS   = 3;
  const int ICON_W = 68;
  const int ICON_H = 58;   // slightly shorter to fit 3 rows
  const int PAD_X  = (SCR_W - COLS * ICON_W) / 2;
  const int PAD_Y  = 30;
  const int GAP    = 4;

  for (int i = 0; i < 9; i++) {
    int col = i % COLS;
    int row = i / COLS;

    int ix = PAD_X + col * (ICON_W + GAP);
    int iy = PAD_Y + row * (ICON_H + GAP);

    bool isSel = (i == sel);

    uint16_t cardBg = isSel ? menuItems[i].acc : C_CARD;
    uint16_t cardBd = isSel ? C_WHITE      : menuItems[i].acc;
    tft.fillRoundRect(ix, iy, ICON_W, ICON_H, 8, cardBg);
    tft.drawRoundRect(ix, iy, ICON_W, ICON_H, 8, cardBd);
    if (isSel) {
      tft.drawRoundRect(ix - 1, iy - 1, ICON_W + 2, ICON_H + 2, 9, menuItems[i].acc);
    }

    // Symbol circle
    int cx = ix + ICON_W / 2;
    int cy = iy + ICON_H / 2 - 6;
    uint16_t circleBg  = isSel ? 0x0820 : menuItems[i].acc;
    uint16_t circleRim = isSel ? menuItems[i].acc : C_CARD;
    tft.fillCircle(cx, cy, 16, circleBg);
    tft.drawCircle(cx, cy, 16, circleRim);
    tft.drawCircle(cx, cy, 15, isSel ? menuItems[i].acc : C_BORDER);

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(isSel ? menuItems[i].acc : C_BG, circleBg);
    tft.setTextSize(1);
    tft.drawString(menuItems[i].sym, cx, cy);

    // Label
    tft.setTextColor(isSel ? C_BG : C_WHITE, cardBg);
    tft.setTextSize(1);
    tft.drawString(menuItems[i].label, cx, iy + ICON_H - 11);
  }

  // ── Scroll dots — page 1 of 4 ─────────────────────────────────
  int dotY = PAD_Y + 3 * (ICON_H + GAP) + 4;
  int d1x = SCR_W / 2 - 15;
  int d2x = SCR_W / 2 - 5;
  int d3x = SCR_W / 2 + 5;
  int d4x = SCR_W / 2 + 15;
  tft.fillCircle(d1x, dotY, 4, C_WHITE);      // menu 1 active
  tft.drawCircle(d2x, dotY, 3, C_BORDER);     // menu 2 inactive
  tft.drawCircle(d3x, dotY, 3, C_BORDER);     // menu 3 inactive
  tft.drawCircle(d4x, dotY, 3, C_BORDER);     // menu 4 inactive

  // ── Bottom hint ───────────────────────────────────────────────
  int hintY = SCR_H - 18;
  tft.fillRect(0, hintY - 2, SCR_W, 20, C_CARD);
  tft.drawFastHLine(0, hintY - 2, SCR_W, C_BORDER);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(C_DIM, C_CARD);
  tft.setTextSize(1);
  tft.drawString("LONG PRESS = back to clock", SCR_W / 2, hintY + 7);
}

// ════════════════════════════════════════════════════════════════
//  MASTER MENU 2  — second page with OTG + BLE icons
// ════════════════════════════════════════════════════════════════

void drawMasterMenu2(uint8_t sel) {
  tft.fillScreen(C_BG);

  // ── Top bar ───────────────────────────────────────────────────
  uint16_t topAcc = (sel == 9)  ? C_OTG_ACC        :
                    (sel == 10) ? C_BLE_STREAM_ACC  :
                                  C_BLE_MOUSE_ACC;
  tft.fillRect(0, 0, SCR_W, 26, 0x0820);
  tft.drawFastHLine(0, 26, SCR_W, topAcc);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(topAcc, 0x0820);
  tft.setTextSize(1);
  tft.drawString("MENU 2", 8, 13);
  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(C_DIM, 0x0820);
  tft.drawString("PRESS=open", SCR_W - 6, 13);

  const int COLS   = 3;
  const int ICON_W = 68;
  const int ICON_H = 58;
  const int PAD_X  = (SCR_W - COLS * ICON_W) / 2;
  const int PAD_Y  = 30;
  const int GAP    = 4;

  // Helper lambda-style struct for icon data
  struct M2Icon { int col; int row; bool isSel; uint16_t acc; const char* sym; const char* label; };
  M2Icon icons[3] = {
    { 0, 0, (sel == 9),  C_OTG_ACC,        "OT", "OTG"      },
    { 1, 0, (sel == 10), C_BLE_STREAM_ACC,  "BS", "BLE STR"  },
    { 2, 0, (sel == 11), C_BLE_MOUSE_ACC,   "BM", "BLE MOU"  },
  };

  for (int n = 0; n < 3; n++) {
    M2Icon& ic = icons[n];
    int ix = PAD_X + ic.col * (ICON_W + GAP);
    int iy = PAD_Y + ic.row * (ICON_H + GAP);

    uint16_t cardBg = ic.isSel ? ic.acc  : C_CARD;
    uint16_t cardBd = ic.isSel ? C_WHITE : ic.acc;
    tft.fillRoundRect(ix, iy, ICON_W, ICON_H, 8, cardBg);
    tft.drawRoundRect(ix, iy, ICON_W, ICON_H, 8, cardBd);
    if (ic.isSel) {
      tft.drawRoundRect(ix - 1, iy - 1, ICON_W + 2, ICON_H + 2, 9, ic.acc);
    }

    int cx = ix + ICON_W / 2;
    int cy = iy + ICON_H / 2 - 6;
    uint16_t circleBg  = ic.isSel ? 0x0820  : ic.acc;
    uint16_t circleRim = ic.isSel ? ic.acc  : C_CARD;
    tft.fillCircle(cx, cy, 16, circleBg);
    tft.drawCircle(cx, cy, 16, circleRim);
    tft.drawCircle(cx, cy, 15, ic.isSel ? ic.acc : C_BORDER);

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ic.isSel ? ic.acc : C_BG, circleBg);
    tft.setTextSize(1);
    tft.drawString(ic.sym, cx, cy);

    tft.setTextColor(ic.isSel ? C_BG : C_WHITE, cardBg);
    tft.drawString(ic.label, cx, iy + ICON_H - 11);
  }

  // ── Scroll dots — page 2 of 4 ─────────────────────────────────
  int dotY = PAD_Y + 3 * (ICON_H + GAP) + 4;
  int d1x = SCR_W / 2 - 15;
  int d2x = SCR_W / 2 - 5;
  int d3x = SCR_W / 2 + 5;
  int d4x = SCR_W / 2 + 15;
  tft.drawCircle(d1x, dotY, 3, C_BORDER);
  tft.fillCircle(d2x, dotY, 4, C_WHITE);
  tft.drawCircle(d3x, dotY, 3, C_BORDER);
  tft.drawCircle(d4x, dotY, 3, C_BORDER);

  // ── Bottom hint ───────────────────────────────────────────────
  int hintY = SCR_H - 18;
  tft.fillRect(0, hintY - 2, SCR_W, 20, C_CARD);
  tft.drawFastHLine(0, hintY - 2, SCR_W, C_BORDER);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(C_DIM, C_CARD);
  tft.setTextSize(1);
  tft.drawString("LONG PRESS = back to clock", SCR_W / 2, hintY + 7);
}



// ════════════════════════════════════════════════════════════════
//  MASTER MENU 3  — ESP-NOW File Transfer
// ════════════════════════════════════════════════════════════════

void drawMasterMenu3(uint8_t sel) {
  tft.fillScreen(C_BG);

  // ── Top bar ───────────────────────────────────────────────────
  tft.fillRect(0, 0, SCR_W, 26, 0x0820);
  tft.drawFastHLine(0, 26, SCR_W, C_ENW_ACC);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(C_ENW_ACC, 0x0820);
  tft.setTextSize(1);
  tft.drawString("MENU 3", 8, 13);
  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(C_DIM, 0x0820);
  tft.drawString("PRESS=open", SCR_W - 6, 13);

  const int COLS   = 3;
  const int ICON_W = 68;
  const int ICON_H = 58;
  const int PAD_X  = (SCR_W - COLS * ICON_W) / 2;
  const int PAD_Y  = 30;
  const int GAP    = 4;

  // Single icon — ESP-NOW Transfer
  bool isSel = (sel == 12);
  int ix = PAD_X + 0 * (ICON_W + GAP);
  int iy = PAD_Y + 0 * (ICON_H + GAP);

  uint16_t cardBg = isSel ? C_ENW_ACC : C_CARD;
  uint16_t cardBd = isSel ? C_WHITE   : C_ENW_ACC;
  tft.fillRoundRect(ix, iy, ICON_W, ICON_H, 8, cardBg);
  tft.drawRoundRect(ix, iy, ICON_W, ICON_H, 8, cardBd);
  if (isSel) {
    tft.drawRoundRect(ix - 1, iy - 1, ICON_W + 2, ICON_H + 2, 9, C_ENW_ACC);
  }
  int cx = ix + ICON_W / 2;
  int cy = iy + ICON_H / 2 - 6;
  uint16_t circleBg  = isSel ? 0x0820     : C_ENW_ACC;
  uint16_t circleRim = isSel ? C_ENW_ACC  : C_CARD;
  tft.fillCircle(cx, cy, 16, circleBg);
  tft.drawCircle(cx, cy, 16, circleRim);
  tft.drawCircle(cx, cy, 15, isSel ? C_ENW_ACC : C_BORDER);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(isSel ? C_ENW_ACC : C_BG, circleBg);
  tft.setTextSize(1);
  tft.drawString("EN", cx, cy);
  tft.setTextColor(isSel ? C_BG : C_WHITE, cardBg);
  tft.drawString("ESPNOW", cx, iy + ICON_H - 11);

  // ── Scroll dots — page 3 of 4 ─────────────────────────────────
  int dotY = PAD_Y + 3 * (ICON_H + GAP) + 4;
  int d1x = SCR_W / 2 - 15;
  int d2x = SCR_W / 2 - 5;
  int d3x = SCR_W / 2 + 5;
  int d4x = SCR_W / 2 + 15;
  tft.drawCircle(d1x, dotY, 3, C_BORDER);
  tft.drawCircle(d2x, dotY, 3, C_BORDER);
  tft.fillCircle(d3x, dotY, 4, C_WHITE);
  tft.drawCircle(d4x, dotY, 3, C_BORDER);

  // ── Bottom hint ───────────────────────────────────────────────
  int hintY = SCR_H - 18;
  tft.fillRect(0, hintY - 2, SCR_W, 20, C_CARD);
  tft.drawFastHLine(0, hintY - 2, SCR_W, C_BORDER);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(C_DIM, C_CARD);
  tft.setTextSize(1);
  tft.drawString("LONG PRESS = back to clock", SCR_W / 2, hintY + 7);
}

// ════════════════════════════════════════════════════════════════
//  MASTER MENU 4  — USB Microphone
// ════════════════════════════════════════════════════════════════
void drawMasterMenu4(uint8_t sel) {
  tft.fillScreen(C_BG);

  tft.fillRect(0, 0, SCR_W, 26, 0x0820);
  tft.drawFastHLine(0, 26, SCR_W, C_USBMIC_ACC);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(C_USBMIC_ACC, 0x0820);
  tft.setTextSize(1);
  tft.drawString("MENU 4", 8, 13);
  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(C_DIM, 0x0820);
  tft.drawString("PRESS=open", SCR_W - 6, 13);

  const int COLS   = 3;
  const int ICON_W = 68;
  const int ICON_H = 58;
  const int PAD_X  = (SCR_W - COLS * ICON_W) / 2;
  const int PAD_Y  = 30;
  const int GAP    = 4;

  // Single icon — USB Microphone
  bool isSel = (sel == 13);
  int ix = PAD_X + 0 * (ICON_W + GAP);
  int iy = PAD_Y + 0 * (ICON_H + GAP);

  uint16_t cardBg = isSel ? C_USBMIC_ACC : C_CARD;
  uint16_t cardBd = isSel ? C_WHITE      : C_USBMIC_ACC;
  tft.fillRoundRect(ix, iy, ICON_W, ICON_H, 8, cardBg);
  tft.drawRoundRect(ix, iy, ICON_W, ICON_H, 8, cardBd);
  if (isSel) {
    tft.drawRoundRect(ix - 1, iy - 1, ICON_W + 2, ICON_H + 2, 9, C_USBMIC_ACC);
  }
  int cx = ix + ICON_W / 2;
  int cy = iy + ICON_H / 2 - 6;
  uint16_t circleBg  = isSel ? 0x0820       : C_USBMIC_ACC;
  uint16_t circleRim = isSel ? C_USBMIC_ACC : C_CARD;
  tft.fillCircle(cx, cy, 16, circleBg);
  tft.drawCircle(cx, cy, 16, circleRim);
  tft.drawCircle(cx, cy, 15, isSel ? C_USBMIC_ACC : C_BORDER);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(isSel ? C_USBMIC_ACC : C_BG, circleBg);
  tft.setTextSize(1);
  tft.drawString("UM", cx, cy);          // Symbol: USB Mic
  tft.setTextColor(isSel ? C_BG : C_WHITE, cardBg);
  tft.drawString("USB MIC", cx, iy + ICON_H - 11);

  // Scroll dots — page 4 of 4
  int dotY = PAD_Y + 3 * (ICON_H + GAP) + 4;
  tft.drawCircle(SCR_W / 2 - 15, dotY, 3, C_BORDER);
  tft.drawCircle(SCR_W / 2 - 5,  dotY, 3, C_BORDER);
  tft.drawCircle(SCR_W / 2 + 5,  dotY, 3, C_BORDER);
  tft.fillCircle(SCR_W / 2 + 15, dotY, 4, C_WHITE);  // dot 4 active

  int hintY = SCR_H - 18;
  tft.fillRect(0, hintY - 2, SCR_W, 20, C_CARD);
  tft.drawFastHLine(0, hintY - 2, SCR_W, C_BORDER);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(C_DIM, C_CARD);
  tft.setTextSize(1);
  tft.drawString("LONG PRESS = back to clock", SCR_W / 2, hintY + 7);
}

String fmtDMS(double c, bool isLat) {
  if (!G.valid) return isLat ? "---\xB0--'N" : "----\xB0--'E";
  char dir = isLat ? (c >= 0 ? 'N' : 'S') : (c >= 0 ? 'E' : 'W');
  c = fabs(c);
  int    deg = (int)c;
  double mn  = (c - deg) * 60;
  int    mi  = (int)mn;
  double sec = (mn - mi) * 60;
  char b[24]; sprintf(b, "%d\xB0%02d'%04.1f\"%c", deg, mi, sec, dir);
  return String(b);
}

String fmtTime(uint8_t h, uint8_t m, uint8_t s) {
  char b[10]; sprintf(b, "%02d:%02d:%02d", h, m, s);
  return String(b);
}

String fmtDate(uint8_t d, uint8_t m, uint16_t y) {
  const char* ml[] = {
    "", "JAN","FEB","MAR","APR","MAY","JUN",
        "JUL","AUG","SEP","OCT","NOV","DEC"
  };
  char b[16];
  sprintf(b, "%02d %s %04d", d, (m >= 1 && m <= 12) ? ml[m] : "???", y);
  return String(b);
}

String fmtDist(double m) {
  char b[16];
  if (m < 1000) sprintf(b, "%.0f m",  m);
  else          sprintf(b, "%.2f km", m / 1000);
  return String(b);
}

const char* card(double c) {
  static const char* d[] = {
    "N","NNE","NE","ENE","E","ESE","SE","SSE",
    "S","SSW","SW","WSW","W","WNW","NW","NNW","N"
  };
  return d[(int)round(c / 22.5) % 16];
}

uint16_t spdColor(double s) {
  if (s > 60) return 0x07FF;
  if (s > 15) return C_GREEN;
  return C_YELLOW;

}

