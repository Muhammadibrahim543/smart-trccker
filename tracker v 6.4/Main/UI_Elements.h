#ifndef UI_ELEMENTS_H
#define UI_ELEMENTS_H

// ════════════════════════════════════════════════════════════════
//  UI_ELEMENTS.H — GPS + IMU + HEALTH TRACKER v4.6
//  Author: MD IBRAHIM
//  Declarations for all low-level drawing helpers (dCard, dRow,
//  dHBar, dTitle, dAxis, dArc), composite widgets (drawBattIcon,
//  drawCompass, drawSplash, drawMasterMenu), and format / utility
//  functions (fmtDMS, fmtTime, fmtDate, fmtDist, card, spdColor).
// ════════════════════════════════════════════════════════════════

#include "GlobalDefs.h"

// ── Primitive draw helpers ───────────────────────────────────────
void dCard(int x, int y, int w, int h, uint16_t bg = C_CARD);
void dRow(int x, int& y, int w, int rh,
          const char* lbl, const char* val, uint16_t vc);
void dHBar(int x, int y, int w, int h,
           float pct, uint16_t col, uint16_t bg = C_CARD2);
void dTitle(const char* t, int& y, uint16_t col);
void dAxis(int x, int y, int w, int h,
           float val, float mx, uint16_t col, const char* lbl);
void dArc(int cx, int cy, int r, int tk,
          float pct, uint16_t fg, uint16_t bg);

// ── Composite widgets ────────────────────────────────────────────
void drawBattIcon(int rx, int cy, uint16_t bg);   // uses tft. directly
void drawCompass(int cx, int cy, int r,            // uses GFX->
                 double hdg, bool valid);
void drawSplash();                                  // uses tft. directly
void drawMasterMenu(uint8_t sel);                   // uses tft. directly
void drawMasterMenu2(uint8_t sel);                  // uses tft. directly — menu page 2
void drawMasterMenu3(uint8_t sel);                  // uses tft. directly — menu page 3 (ESP-NOW)
void drawMasterMenu4(uint8_t sel);                  // uses tft. directly — menu page 4 (USB Mic)

// ── Format & utility helpers ─────────────────────────────────────
String      fmtDMS(double c, bool isLat);
String      fmtTime(uint8_t h, uint8_t m, uint8_t s);
String      fmtDate(uint8_t d, uint8_t m, uint16_t y);
String      fmtDist(double m);
const char* card(double c);
uint16_t    spdColor(double s);

#endif // UI_ELEMENTS_H
