/*
 * ╔══════════════════════════════════════════════════════════════════════╗
 * ║  GPS + IMU + HEALTH TRACKER  v4.6                                   ║
 * ║  ESP32-S3 N16R8 | ST7789 240×280 | ATGM336H | BMI160 | MAX30100     ║
 * ║  Author: MD IBRAHIM                                                  ║
 * ╚══════════════════════════════════════════════════════════════════════╝
 *
 *  NAVIGATION FLOW:
 *  Boot Splash → Clock Screen
 *    ↓ (BTN_SEL short press)
 *  Master Menu  (BTN_PREV/BTN_NEXT = navigate icons L/R)
 *    ↓ (BTN_SEL short press on icon)
 *  Module Screen  (BTN_PREV/BTN_NEXT = sub-pages, BTN_SEL short = back to menu)
 *    ↓ (BTN_SEL long press anywhere)
 *  Back to Master Menu  →  BTN_SEL long press again → back to Clock
 */

#include "GlobalDefs.h"
#include "Sensors.h"
#include "UI_Elements.h"
#include "FontManager.h"
#include "Pages.h"
#include "SDCard.h"
#include "Compass.h"
#include "BMP280.h"
#include "AHT20.h"
#include "MLX90614.h"
#include "BLE_Stream.h"
#include "BLE_Mouse.h"
#include <esp_heap_caps.h>
#include "Audio.h"
#include "ESPNow_Transfer.h"
#include "usb_audio.h"   // USB Microphone (INMP441 → UAC)

// ════════════════════════════════════════════════════════════════
//  USB FILE BROWSER FORWARD DECLARATIONS
// ════════════════════════════════════════════════════════════════
void setupUSBHost();
void openUSBFile();
void checkUSBConnection();
void scanUSBFiles(const char* path);
void navigateUSBFiles(int8_t step);

// ════════════════════════════════════════════════════════════════
//  THREE-BUTTON INPUT — state variables
//  BTN_PREV = navigate left / previous page
//  BTN_NEXT = navigate right / next page
//  BTN_SEL  = select (short press) / back / long press
// ════════════════════════════════════════════════════════════════
bool     swDown    = false;
uint32_t swMs      = 0;
bool     swLong    = false;

// Debounce state for PREV and NEXT buttons
bool     prevDown  = false;
uint32_t prevMs    = 0;
bool     nextDown  = false;
uint32_t nextMs    = 0;

#define BTN_DEBOUNCE_MS  50   // debounce threshold in ms

// ════════════════════════════════════════════════════════════════
//  NAVIGATION STATE & MENU
// ════════════════════════════════════════════════════════════════
uint8_t  navState   = NAV_CLOCK;  // Current navigation state
uint8_t  menuSel    = 0;          // Selected menu item (0-9)
bool     menuDirty  = true;       // Menu needs redrawing

// Menu-to-mode mapping: position 0-13 maps to MODE_GPS, MODE_IMU, etc.
const uint8_t MENU_TO_MODE[14] = {
  MODE_GPS,        // 0
  MODE_IMU,        // 1
  MODE_HLT,        // 2
  MODE_SD,         // 3
  MODE_CMP,        // 4
  MODE_BMP,        // 5
  MODE_TH,         // 6
  MODE_MLX,        // 7
  MODE_AUDIO,      // 8
  MODE_OTG,        // 9
  MODE_BLE_STREAM, // 10
  MODE_BLE_MOUSE,  // 11
  MODE_ESPNOW,     // 12
  MODE_USB_MIC     // 13  ← NEW
};

// ════════════════════════════════════════════════════════════════
//  CLOCK PAGE  (draws to sprite, then pushes - eliminates flickering)
//  Shows GPS time if valid, else system uptime as fallback.
// ════════════════════════════════════════════════════════════════

// Sprite for full clock screen
TFT_eSprite sprClock(&tft);
bool sprClockOK = false;

void drawClockScreen() {
  // Setup drawing context (sprite if available, else tft)
  if (sprClockOK) {
    GFX = &sprClock;
    sprClock.fillSprite(C_BG);
  } else {
    GFX = &tft;
    tft.fillScreen(C_BG);
  }

  // ── Top accent bar ───────────────────────────────────────────
  GFX->fillRect(0, 0, SCR_W, 24, 0x0820);
  GFX->drawFastHLine(0, 24, SCR_W, C_GPS_ACC);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_GPS_ACC, 0x0820);
  GFX->setTextSize(1);
  GFX->drawString("MULTITRACKER v4.6", 8, 12);
  drawBattIcon(SCR_W - 4, 12, 0x0820);

  // ── Outer clock ring ─────────────────────────────────────────
  int cx = SCR_W / 2, cy = 130, cr = 85;
  GFX->fillCircle(cx, cy, cr + 6, C_CARD);
  GFX->drawCircle(cx, cy, cr + 6, C_GPS_ACC);
  GFX->drawCircle(cx, cy, cr + 5, C_BORDER);
  GFX->drawCircle(cx, cy, cr + 4, 0x0820);
  GFX->fillCircle(cx, cy, cr, C_CARD);

  // Tick marks
  for (int i = 0; i < 60; i++) {
    float rad = (i * 6 - 90) * DEG_TO_RAD;
    int r1 = (i % 5 == 0) ? cr - 10 : cr - 5;
    GFX->drawLine(
      cx + (int)(r1 * cos(rad)), cy + (int)(r1 * sin(rad)),
      cx + (int)(cr * cos(rad)), cy + (int)(cr * sin(rad)),
      (i % 5 == 0) ? C_DIM : C_BORDER
    );
  }

  // Hour numerals
  const char* nums[] = {"12","1","2","3","4","5","6","7","8","9","10","11"};
  for (int i = 0; i < 12; i++) {
    float rad = (i * 30 - 90) * DEG_TO_RAD;
    int nx = cx + (int)((cr - 22) * cos(rad));
    int ny = cy + (int)((cr - 22) * sin(rad));
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_DIM, C_CARD);
    GFX->setTextSize(1);
    GFX->drawString(nums[i], nx, ny);
  }

  // ── Time values ──────────────────────────────────────────────
  uint8_t hh, mm, ss;
  bool    hasTime = G.tV;
  if (hasTime) {
    hh = (G.hr + TZ_OFFSET) % 24;
    mm = G.mn;
    ss = G.sc;
  } else {
    // Fallback: uptime
    uint32_t up = millis() / 1000;
    hh = (up / 3600) % 24;
    mm = (up / 60) % 60;
    ss =  up % 60;
  }

  // Hour hand
  float hRad = ((hh % 12) * 30 + mm * 0.5f - 90) * DEG_TO_RAD;
  int   hLen = cr - 34;
  GFX->drawLine(cx, cy,
    cx + (int)(hLen * cos(hRad)), cy + (int)(hLen * sin(hRad)), C_WHITE);
  GFX->drawLine(cx + 1, cy,
    cx + 1 + (int)(hLen * cos(hRad)), cy + (int)(hLen * sin(hRad)), C_WHITE);

  // Minute hand
  float mRad = (mm * 6 - 90) * DEG_TO_RAD;
  int   mLen = cr - 18;
  GFX->drawLine(cx, cy,
    cx + (int)(mLen * cos(mRad)), cy + (int)(mLen * sin(mRad)), C_GPS_ACC);
  GFX->drawLine(cx + 1, cy,
    cx + 1 + (int)(mLen * cos(mRad)), cy + (int)(mLen * sin(mRad)), C_GPS_ACC);

  // Second hand (thin, red)
  float sRad = (ss * 6 - 90) * DEG_TO_RAD;
  int   sLen = cr - 12;
  GFX->drawLine(cx, cy,
    cx + (int)(sLen * cos(sRad)), cy + (int)(sLen * sin(sRad)), C_RED);
  // Counter weight
  GFX->drawLine(cx, cy,
    cx - (int)(18 * cos(sRad)), cy - (int)(18 * sin(sRad)), C_RED);

  // Center dot
  GFX->fillCircle(cx, cy, 5, C_WHITE);
  GFX->fillCircle(cx, cy, 2, C_BG);

  // ── Digital time below clock ─────────────────────────────────
  char tbuf[12];
  sprintf(tbuf, "%02d:%02d:%02d", hh, mm, ss);
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_WHITE, C_BG);
  GFX->setTextSize(2);
  GFX->drawString(tbuf, cx, 228);

  // GPS status & date
  GFX->setTextColor(hasTime ? C_GREEN : C_DIM, C_BG);
  GFX->setTextSize(1);
  if (hasTime && G.dV) {
    char dbuf[20];
    const char* ml[] = {"","JAN","FEB","MAR","APR","MAY","JUN",
                            "JUL","AUG","SEP","OCT","NOV","DEC"};
    sprintf(dbuf, "%02d %s %04d", G.dy,
            (G.mo >= 1 && G.mo <= 12) ? ml[G.mo] : "???", G.yr);
    GFX->drawString(dbuf, cx, 249);
  } else {
    GFX->drawString(hasTime ? "GPS OK" : "No GPS - Uptime", cx, 249);
  }

  // ── Bottom hint ───────────────────────────────────────────────
  GFX->fillRect(0, 260, SCR_W, 20, C_CARD);
  GFX->drawFastHLine(0, 260, SCR_W, C_BORDER);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString("PRESS select = open menu", cx, 270);

  // Push sprite to display if available
  if (sprClockOK) {
    sprClock.pushSprite(0, 0);
    GFX = &tft;  // Reset GFX pointer back to tft for other screens
  }
}

// ════════════════════════════════════════════════════════════════
//  ANIMATION HELPER FUNCTIONS
// ════════════════════════════════════════════════════════════════

static inline float easeOut(float t) {
  float f = 1.0f - t;
  return 1.0f - f * f * f;
}

void triggerSlide(bool forward) {
  if (!sprOK || !sprNextOK || animState != ANIM_NONE) return;
  GFX = &sprNext;
  sprNext.fillSprite(C_BG);
  drawBody();
  GFX = &tft;
  animState   = forward ? ANIM_SLIDE_L : ANIM_SLIDE_R;
  animStartMs = millis();
}

void triggerModeChange() {
  if (!sprOK || !sprNextOK || animState != ANIM_NONE) return;
  animState   = ANIM_MODE_OUT;
  animStartMs = millis();
}

bool tickAnimation() {
  if (animState == ANIM_NONE) return false;
  float elapsed = (float)(millis() - animStartMs);

  if (animState == ANIM_MODE_OUT) {
    float t = constrain(elapsed / (ANIM_MODE_MS * 0.45f), 0.0f, 1.0f);
    spr.pushSprite(0, BODY_Y - (int16_t)(easeOut(t) * BODY_H));
    if (t >= 1.0f) {
      GFX = &sprNext;
      sprNext.fillSprite(C_BG);
      drawBody();
      GFX = &tft;
      animState   = ANIM_MODE_IN;
      animStartMs = millis();
    }
    return true;
  }

  if (animState == ANIM_MODE_IN) {
    float t = constrain(elapsed / (ANIM_MODE_MS * 0.55f), 0.0f, 1.0f);
    tft.fillRect(0, BODY_Y, SCR_W, BODY_H, C_BG);
    sprNext.pushSprite(0, BODY_Y + (int16_t)((1.0f - easeOut(t)) * BODY_H));
    if (t >= 1.0f) {
      sprNext.pushSprite(0, BODY_Y);
      animState = ANIM_NONE;
    }
    return true;
  }

  float t = constrain(elapsed / (float)ANIM_SLIDE_MS, 0.0f, 1.0f);
  float e = easeOut(t);
  bool  L = (animState == ANIM_SLIDE_L);
  spr.pushSprite(    L ? -(int16_t)(e * SCR_W)         :  (int16_t)(e * SCR_W),        BODY_Y);
  sprNext.pushSprite(L ?  (int16_t)((1.0f-e) * SCR_W)  : -(int16_t)((1.0f-e) * SCR_W), BODY_Y);
  if (t >= 1.0f) {
    sprNext.pushSprite(0, BODY_Y);
    spr.fillSprite(C_BG);
    animState = ANIM_NONE;
  }
  return true;
}

// ════════════════════════════════════════════════════════════════
//  THREE-BUTTON HANDLER  (AUDIO FIX VERSION)
// ════════════════════════════════════════════════════════════════
void handleButtons() {
  uint32_t now = millis();

  bool sw   = (digitalRead(BTN_SEL)  == LOW);
  bool prev = (digitalRead(BTN_PREV) == LOW);
  bool next = (digitalRead(BTN_NEXT) == LOW);

  // ── ডিবাগ প্রিন্ট (প্রতি 500ms) ─────────────────────────────
  static uint32_t lastBtnPrint = 0;
  if (millis() - lastBtnPrint > 500) {
    lastBtnPrint = millis();
    //Serial.printf("[BTN] SEL=%d PREV=%d NEXT=%d swDown=%d swLong=%d nav=%d mode=%d\n",
                  //sw, prev, next, swDown, swLong, navState, appMode);
  }

  // ── BTN_SEL PRESS (leading edge) ─────────────────────────────
  if (sw && !swDown) {
    swDown = true;
    swMs = now;
    swLong = false;
    Serial.println("[BTN] PRESS");
  }

  // ── BTN_SEL RELEASE (trailing edge) — সমস্ত অ্যাকশন এখানে ──
  if (!sw && swDown) {
    uint32_t held = now - swMs;
    Serial.printf("[BTN] RELEASE (held %lums)\n", (unsigned long)held);

    // ═══════════════════════════════════════════════════════════
    //  AUDIO MODE: Multi-level long press
    // ═══════════════════════════════════════════════════════════
    if (navState == NAV_MODULE && appMode == MODE_AUDIO) {

      if (held >= 4000) {
        Serial.println("[BTN] → 4s: BACK TO MENU");
        if (audioRecording) {
          audioStopRec();
        }
        audioLeave();
        navState  = NAV_MENU;
        menuDirty = true;
        for (uint8_t i = 0; i < 13; i++) {
          if (MENU_TO_MODE[i] == appMode) { menuSel = i; break; }
        }
        swDown = false;
        swLong = false;
        swMs = 0;
        return;
      }
      else if (held >= 2000 && audioRecording) {
        Serial.println("[BTN] → 2s: STOP RECORDING");
        audioStopRec();
        ftrDirty = true;
        hdrDirty = true;
        swDown = false;
        swLong = false;
        swMs = 0;
        return;
      }
      else if (held >= 1000 && !audioRecording && audioPage != AUDIO_PAGE_LISTEN) {
        Serial.println("[BTN] → 1s: START RECORDING");
        audioStartRec();
        ftrDirty = true;
        hdrDirty = true;
        swDown = false;
        swLong = false;
        swMs = 0;
        return;
      }
      else if (held >= 10 && held < 1000) {
        // Short press: handled in short-press block above (LISTEN play/stop)
        // For REC/SPEAK pages, ignore short press
        if (audioPage != AUDIO_PAGE_LISTEN) {
          Serial.println("[BTN] → Short press in Audio (ignored)");
          swDown = false;
          swLong = false;
          swMs = 0;
          return;
        }
        // LISTEN page short press falls through to the general short-press handler
      }
    }

    // ═══════════════════════════════════════════════════════════
    //  OTHER MODES + NAVIGATION
    // ═══════════════════════════════════════════════════════════

       if (held >= 2000) {
      // লং প্রেস (২+ সেকেন্ড)
      swLong = true;
      Serial.println("[BTN] LONG PRESS");

      if (navState == NAV_MODULE) {
        // Stop whichever BLE mode is active and deinit stack cleanly
        if (appMode == MODE_BLE_STREAM && bleStreamReady) {
          bleStreamStop();
          BLEDevice::deinit(true);
          bleStreamReady = false;
          Serial.println("[BLE] Stream stopped and deinit");
        }
        if (appMode == MODE_BLE_MOUSE && bleMouseReady) {
          bleMouseStop();
          BLEDevice::deinit(true);
          bleMouseReady = false;
          Serial.println("[BLE] Mouse stopped and deinit");
        }
        // Back to menu from any module (except audio which handles its own)
        if (appMode != MODE_AUDIO) {
          if (appMode == MODE_AUDIO) audioLeave();
          if (appMode == MODE_ESPNOW) enwLeave();
          if (appMode == MODE_USB_MIC) usbMicLeave();
          navState  = NAV_MENU;
          menuDirty = true;
          for (uint8_t i = 0; i < 14; i++) {
            if (MENU_TO_MODE[i] == appMode) { menuSel = i; break; }
          }
        }
      } else if (navState == NAV_MENU) {
        navState  = NAV_CLOCK;
        menuDirty = true;
      } else if (navState == NAV_CLOCK) {
        trip.maxSpd = 0; trip.dist = 0;
        trip.lLat   = 0; trip.lLon = 0;
        trip.trk    = false; trip.t0 = now;
        tft.fillScreen(C_WHITE); delay(40); tft.fillScreen(C_BG);
        hdrDirty = ftrDirty = true;
        spr.fillSprite(C_BG);
        menuDirty = true;
      }
    } else if (held >= 10) {
      swLong = false;
      Serial.println("[BTN] SHORT PRESS");

      if (navState == NAV_CLOCK) {
        Serial.println("[BTN] → OPEN MENU");
        navState  = NAV_MENU;
        menuDirty = true;

      } else if (navState == NAV_MENU) {
        appMode   = MENU_TO_MODE[menuSel];
        navState  = NAV_MODULE;
        menuDirty = true;
        hdrDirty  = true;
        ftrDirty  = true;
        spr.fillSprite(C_BG);
        tft.fillScreen(C_BG);
        Serial.printf("[BTN] → ENTER MODE %d\n", appMode);
        if (appMode == MODE_AUDIO) {
          audioEnter();
          audioScanFiles();   // build file list for LISTEN page
        }
        if (appMode == MODE_BLE_STREAM && !bleStreamReady) {
          bleStreamInit();
        }
        if (appMode == MODE_BLE_MOUSE && !bleMouseReady) {
          bleMouseInit();
        }
        if (appMode == MODE_ESPNOW) {
          enwEnter();
        }
        if (appMode == MODE_USB_MIC) {
          usbMicEnter();
        }

      } else if (navState == NAV_MODULE) {
        if (appMode == MODE_AUDIO && audioPage == AUDIO_PAGE_LISTEN) {
          // SEL on LISTEN page = toggle play / stop
          if (audioPlaying) {
            audioStopPlay();
            Serial.println("[BTN] → LISTEN: stop playback");
          } else if (audioListenTotal > 0) {
            audioStartPlay(audioListenFiles[audioListenSel]);
            Serial.printf("[BTN] → LISTEN: play file %d\n", audioListenSel);
          }
          ftrDirty = hdrDirty = true;
        } else if (appMode == MODE_SD && sdPage == SD_CTRL_PAGE) {
          if (sdLogging) { sdLogging = false; sdStopSession(); }
          else           { sdStartSession(); sdLogging = true; }
          ftrDirty = hdrDirty = true;
        } else if (appMode == MODE_OTG) {
          if (otgPage == OTG_FILES) {
            openUSBFile();
          }
          ftrDirty = hdrDirty = true;
        } else if (appMode == MODE_BLE_STREAM) {
          if (bleStreamActive) bleStreamStop();
          else                 bleStreamStart();
          ftrDirty = hdrDirty = true;
        } else if (appMode == MODE_BLE_MOUSE) {
          if (bleMouseActive) {
            bleMouseStop();   // SEL = STOP when mouse is running
          } else {
            if (!bleMouseReady) bleMouseInit();
            bleMouseStart();
          }
          ftrDirty = hdrDirty = true;
        } else if (appMode == MODE_ESPNOW) {
          enwSelectAction();   // browse enter dir / confirm file send
          ftrDirty = hdrDirty = true;
        }
        // short press no longer exits to menu — use long press (2s)
      }
    }

    swDown = false;
    swLong = false;
    swMs = 0;
  
  }

  // ── PREV / NEXT navigation (combo = PREV+NEXT together) ─────
  static bool comboFired = false;

  if (prev && !prevDown) { prevDown = true; prevMs = now; comboFired = false; }
  bool prevFired = false;
  if (!prev && prevDown) {
    if (!comboFired && (now - prevMs) >= BTN_DEBOUNCE_MS) prevFired = true;
    prevDown = false;
  }

  if (next && !nextDown) { nextDown = true; nextMs = now; }
  bool nextFired = false;
  if (!next && nextDown) {
    if (!comboFired && (now - nextMs) >= BTN_DEBOUNCE_MS) nextFired = true;
    nextDown = false;
  }

  // PREV+NEXT একসাথে চাপলে = combo (back to menu from any module)
  if (prev && next && !comboFired) {
    comboFired = true;
    prevFired  = false;
    nextFired  = false;
    if (navState == NAV_MODULE) {
      Serial.println("[BTN] COMBO → BACK TO MENU");
      if (appMode == MODE_AUDIO) audioLeave();
      if (appMode == MODE_USB_MIC) usbMicLeave();
      navState  = NAV_MENU;
      menuDirty = true;
      for (uint8_t i = 0; i < 14; i++) {
        if (MENU_TO_MODE[i] == appMode) { menuSel = i; break; }
      }
    } else if (navState == NAV_MENU) {
      navState  = NAV_CLOCK;
      menuDirty = true;
    }
    return;
  }

  int8_t step = prevFired ? -1 : (nextFired ? 1 : 0);
  if (step == 0) return;


  if (navState == NAV_MENU) {
    uint8_t old = menuSel;
    menuSel = (menuSel + 14 + step) % 14;
    if (menuSel != old) menuDirty = true;

  } else if (navState == NAV_MODULE) {
    // BLE Mouse: PREV = right-click, NEXT = middle-click
    if (appMode == MODE_BLE_MOUSE && bleMouseActive) {
      if (step == -1) bleMouseClickRight();
      else            bleMouseClickMiddle();
      return;
    }
    switch (appMode) {
      case MODE_GPS: {
        uint8_t old = gpsPage;
        gpsPage = (gpsPage + N_GPS + step) % N_GPS;
        if (gpsPage != old) triggerSlide(step > 0);
        break;
      }
      case MODE_IMU: {
        uint8_t old = imuPage;
        imuPage = (imuPage + N_IMU + step) % N_IMU;
        if (imuPage != old) triggerSlide(step > 0);
        break;
      }
      case MODE_HLT: {
        uint8_t old = hltPage;
        hltPage = (hltPage + N_HLT + step) % N_HLT;
        if (hltPage != old) triggerSlide(step > 0);
        break;
      }
      case MODE_CMP: {
        uint8_t old = cmpPage;
        cmpPage = (cmpPage + N_CMP + step) % N_CMP;
        if (cmpPage != old) triggerSlide(step > 0);
        break;
      }
      case MODE_BMP: {
        uint8_t old = bmpPage;
        bmpPage = (bmpPage + N_BMP + step) % N_BMP;
        if (bmpPage != old) triggerSlide(step > 0);
        break;
      }
      case MODE_SD: {
        uint8_t old = sdPage;
        uint8_t maxPages = 4;
        sdPage = (sdPage + maxPages + step) % maxPages;
        if (sdPage != old) triggerSlide(step > 0);
        break;
      }
      case MODE_TH: break;
      case MODE_MLX: break;
      case MODE_AUDIO: {
        if (audioPage == AUDIO_PAGE_LISTEN && audioListenTotal > 0) {
          // On LISTEN page: PREV/NEXT scrolls the file list
          if (audioPlaying) audioStopPlay();  // stop before switching file
          audioListenSel = (audioListenSel + audioListenTotal + step) % audioListenTotal;
          ftrDirty = hdrDirty = true;
        } else {
          // On other Audio pages: switch sub-page
          uint8_t old = audioPage;
          audioPage = (audioPage + N_AUDIO_PG + step) % N_AUDIO_PG;
          if (audioPage != old) {
            if (audioPlaying) audioStopPlay();
            triggerSlide(step > 0);
          }
        }
        break;
      }
      case MODE_OTG: {
        if (otgPage == OTG_FILES) {
          navigateUSBFiles(step);
        } else {
          uint8_t old = otgPage;
          otgPage = (otgPage + N_OTG + step) % N_OTG;
          if (otgPage != old) triggerSlide(step > 0);
        }
        break;
      }
      case MODE_BLE_STREAM:
      case MODE_BLE_MOUSE:
        // Single-page modes — PREV/NEXT used for menu navigation only
        break;
      case MODE_ESPNOW: {
        enwNavigate(step);
        ftrDirty = true;
        break;
      }
      case MODE_USB_MIC: {
        // PREV/NEXT toggle ON/OFF
        if (step != 0) {
          usbMicEnabled = !usbMicEnabled;
          if (usbMicEnabled) {
            usbMicEnter();
          } else {
            usbMicLeave();
          }
          menuDirty = true;
        }
        break;
      }
    }
    ftrDirty = true;
  }
}

// ════════════════════════════════════════════════════════════════
//  SETUP
// ════════════════════════════════════════════════════════════════
void setup() {
  // 921600 baud — Serial Mic streaming এর জন্য দরকার
  Serial.begin(921600);
  delay(500);
  
  Serial.println("\n╔════════════════════════════════════════════════════╗");
  Serial.println("║  PSRAM Configuration                             ║");
  Serial.println("╚════════════════════════════════════════════════════╝");
  
  heap_caps_malloc_extmem_enable(20000);
  
  uint32_t psram_size = ESP.getPsramSize();
  uint32_t psram_free = ESP.getFreePsram();
  Serial.printf("PSRAM Total: %.1f MB\n", psram_size / 1048576.0f);
  Serial.printf("PSRAM Free:  %.1f MB\n", psram_free / 1048576.0f);
  Serial.printf("SRAM Free:   %lu bytes\n", (unsigned long)ESP.getFreeHeap());
  
  if (psram_size == 0) {
    Serial.println("⚠️  WARNING: PSRAM NOT DETECTED!");
    Serial.println("   Make sure PSRAM is enabled in Arduino IDE:");
    Serial.println("   Tools → PSRAM: \"OPI PSRAM\" or \"QSPI PSRAM\"");
  } else {
    Serial.println("✅ PSRAM Available");
  }
  
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  pinMode(BTN_PREV, INPUT_PULLUP);
  pinMode(BTN_NEXT, INPUT_PULLUP);
  pinMode(BTN_SEL,  INPUT_PULLUP);

  tft.init();
  tft.setRotation(0);
  tft.fillScreen(C_BG);
  fmgr.init();

  sprOK = (spr.createSprite(SCR_W, BODY_H) != nullptr);
  if (sprOK) {
    spr.setColorDepth(16);
    spr.fillSprite(C_BG);
    Serial.printf("Sprite OK\n");
  }

  sprNextOK = (sprNext.createSprite(SCR_W, BODY_H) != nullptr);
  if (sprNextOK) {
    sprNext.setColorDepth(16);
    sprNext.fillSprite(C_BG);
  }

  sprClockOK = (sprClock.createSprite(SCR_W, SCR_H) != nullptr);
  if (sprClockOK) {
    sprClock.setColorDepth(16);
    sprClock.fillSprite(C_BG);
    Serial.printf("Clock Sprite OK\n");
  }

  Wire.begin(I2C0_SDA, I2C0_SCL, I2C0_SPEED);
  Serial.printf("\nBUS 0: SDA=%d, SCL=%d @ %dHz\n", I2C0_SDA, I2C0_SCL, I2C0_SPEED);
  
  Serial.println("BUS 0 Devices:");
  for(uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if(Wire.endTransmission() == 0) {
      Serial.printf("  ✅ 0x%02X", addr);
      if(addr == 0x68) Serial.print(" ← BMI160");
      if(addr == 0x57) Serial.print(" ← MAX30100");
      if(addr == 0x76) Serial.print(" ← BMP280");
      if(addr == 0x0D) Serial.print(" ← QMC5883L");
      if(addr == 0x38) Serial.print(" ← AHT20");
      Serial.println();
    }
  }

  Wire1.begin(I2C1_SDA, I2C1_SCL, I2C1_SPEED);
  Serial.printf("\nBUS 1: SDA=%d, SCL=%d @ %dHz\n", I2C1_SDA, I2C1_SCL, I2C1_SPEED);

  Serial.println("BUS 1 Devices:");
  for(uint8_t addr = 1; addr < 127; addr++) {
    Wire1.beginTransmission(addr);
    if(Wire1.endTransmission() == 0) {
      Serial.printf("  ✅ 0x%02X", addr);
      if(addr == 0x5A) Serial.print(" ← MLX90614");
      Serial.println();
    }
  }

  GPSSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  delay(500);
  GPSSerial.print(GPS_PMTK_10HZ);
  Serial.print("[GPS] Sent 10Hz config: ");
  Serial.println(GPS_PMTK_10HZ);
  delay(500);

  drawSplash();
  drawSplash();

  I.ok = bmiInit();
  H.ok = maxInit();
  bmp280Init();
  sdOK = sdInit();
  compassInit();
  aht20Init();

  mlxInit(Wire1);

  audioInit();
  // BLE stack NOT initialised here — each mode inits on first activation

  setupUSBHost();

  // USB Microphone — install TinyUSB UAC descriptors (one-time)
  usbMicSetup();

  trip.t0  = millis();
  hdrDirty = ftrDirty = true;
  navState  = NAV_CLOCK;
  menuDirty = true;



}

// ════════════════════════════════════════════════════════════════
//  LOOP
// ════════════════════════════════════════════════════════════════
void loop() {
  parseGPS();
  handleButtons();
  updateTrip();
  readBattery();
  sdLogAll();
  checkUSBConnection();  // ← USB device check
  if (bleStreamActive) bleStreamTick();
  if (bleMouseActive)  bleMouseTick();
  if (appMode == MODE_ESPNOW && navState == NAV_MODULE) enwTick();
  
  // USB Microphone tick (lightweight, only active while in menu)
  if (appMode == MODE_USB_MIC && navState == NAV_MODULE) {
    usbMicTick();
  }
  
  if (appMode == MODE_AUDIO && navState == NAV_MODULE) {
    static uint32_t lastAudio = 0;
    if (millis() - lastAudio >= 8) {
      lastAudio = millis();
      audioTick();
    }
  }

  // Playback tick — runs whenever playing (even outside Module view)
  if (audioPlaying) {
    audioPlayTick();
  }

  if (millis() - tIMU     >= 1)  { tIMU     = millis(); readIMU();     }
  if (millis() - tMAX     >= 5)  { tMAX     = millis(); readMAX();     }
  if (millis() - tCompass >= 2)  { tCompass = millis(); readCompass(); }
  if (millis() - tBMP     >= 100){ tBMP     = millis(); readBMP280();  }
  if (millis() - tAHT20   >= 40) { tAHT20   = millis(); readAHT20();   }
  if (millis() - tMLX     >= 30) { 
    tMLX     = millis(); 
    mlxReadTemps(); 
  }

  if (sdLogging && navState == NAV_MODULE) {
    static uint32_t lastBlink = 0;
    if (millis() - lastBlink >= 500) {
      lastBlink = millis();
      ftrDirty = hdrDirty = true;
    }
  }

  if (navState == NAV_CLOCK) {
    static uint8_t lastSec = 255;
    uint8_t curSec = G.tV ? G.sc : (millis() / 1000) % 60;
    if (menuDirty || curSec != lastSec) {
      lastSec   = curSec;
      menuDirty = false;
      drawClockScreen();
    }
    return;
  }

  if (navState == NAV_MENU) {
    if (menuDirty) {
      menuDirty = false;
      if (menuSel < 9)        drawMasterMenu(menuSel);
      else if (menuSel < 12)  drawMasterMenu2(menuSel);
      else if (menuSel < 13)  drawMasterMenu3(menuSel);
      else                    drawMasterMenu4(menuSel);     // ← NEW: USB Mic menu page
    }
    return;
  }

  if (animState != ANIM_NONE) {
    if (hdrDirty) { drawHeader(); hdrDirty = false; }
    if (ftrDirty) { drawFooter(); ftrDirty = false; }
    tickAnimation();
    return;
  }

  if (H.bpm > 0 && !H.finger && (millis() - H.beatMs > 3000)) {
    H.bpm = 0;
  }

  if (millis() - tDraw >= 16) {
    tDraw = millis();

    uint8_t bh = (G.hr + TZ_OFFSET) % 24;
    if (G.sats      != hdrPrev.sats  ||
        G.valid     != hdrPrev.valid ||
        bh          != hdrPrev.hr    ||
        G.mn        != hdrPrev.mn    ||
        G.sc        != hdrPrev.sc    ||
        appMode     != hdrPrev.mode  ||
        batt.pct    != hdrPrev.bPct  ||
        fabsf(I.totG - hdrPrev.totG) > 0.05f ||
        fabsf(H.bpm  - hdrPrev.bpm)  > 1.0f) {
      hdrDirty       = true;
      hdrPrev.sats   = G.sats;
      hdrPrev.valid  = G.valid;
      hdrPrev.hr     = bh;
      hdrPrev.mn     = G.mn;
      hdrPrev.sc     = G.sc;
      hdrPrev.mode   = appMode;
      hdrPrev.bPct   = batt.pct;
      hdrPrev.totG   = I.totG;
      hdrPrev.bpm    = H.bpm;
    }

    uint8_t curPage = (appMode == MODE_GPS  ? gpsPage :
                       appMode == MODE_IMU  ? imuPage :
                       appMode == MODE_HLT  ? hltPage :
                       appMode == MODE_CMP  ? cmpPage :
                       appMode == MODE_TH   ? thPage  :
                       appMode == MODE_AUDIO? audioPage :
                       appMode == MODE_BMP  ? bmpPage :
                       0);
    if (appMode != ftrPrev.mode || curPage != ftrPrev.page) {
      ftrDirty       = true;
      ftrPrev.mode   = appMode;
      ftrPrev.page   = curPage;
    }

    if (hdrDirty) { drawHeader(); hdrDirty = false; }
    if (ftrDirty) { drawFooter(); ftrDirty = false; }

    if (sprOK) {
      if (appMode == MODE_MLX) {
        drawBody();
      } else {
        GFX = &spr;
        spr.fillSprite(C_BG);
        drawBody();
        spr.pushSprite(0, BODY_Y);
        GFX = &tft;
      }
    } else {
      GFX = &tft;
      tft.fillRect(0, BODY_Y, SCR_W, BODY_H, C_BG);
      drawBody();
    }
  }
}


// ════════════════════════════════════════════════════════════════

void setupUSBHost() {
  Serial.println("[USB] Serial file transfer ready");
  usbConnected = true;
  scanUSBFiles("/");
}

void checkUSBConnection() {
  // Serial always available
}

void scanUSBFiles(const char* path) {
  strcpy(usbCurrentPath, path);
  usbFileCnt = 0;
  usbFileIdx = 0;

  File dir = SD.open(path);
  if (!dir || !dir.isDirectory()) {
    Serial.printf("[USB] Cannot open: %s\n", path);
    return;
  }

  while (usbFileCnt < 32) {
    File entry = dir.openNextFile();
    if (!entry) break;
    const char* n = entry.name();
    if (n[0] == '.' || n[0] == '$') { entry.close(); continue; }
    strncpy(usbFiles[usbFileCnt].name, n, 31);
    usbFiles[usbFileCnt].name[31] = '\0';
    usbFiles[usbFileCnt].size  = entry.isDirectory() ? 0 : entry.size();
    usbFiles[usbFileCnt].isDir = entry.isDirectory();
    usbFileCnt++;
    entry.close();
  }
  dir.close();
  Serial.printf("[USB] Scanned %d items in %s\n", usbFileCnt, path);
}

void navigateUSBFiles(int8_t step) {
  if (usbFileCnt == 0) return;
  
  uint8_t old = usbFileIdx;
  usbFileIdx = (usbFileIdx + usbFileCnt + step) % usbFileCnt;
  
  if (usbFileIdx != old) {
    Serial.printf("[USB] Selected: %s (%lu B, %s)\n", 
                  usbFiles[usbFileIdx].name,
                  usbFiles[usbFileIdx].size,
                  usbFiles[usbFileIdx].isDir ? "DIR" : "FILE");
  }
}

void sendFileOverSerial(const char* filePath) {
  File file = SD.open(filePath, FILE_READ);
  if (!file) {
    Serial.printf("[USB] Error: Cannot open %s\n", filePath);
    return;
  }
  uint32_t fileSize = file.size();
  Serial.printf("[USB] Sending %s (%lu bytes)...\n", filePath, fileSize);
  delay(50);
  
  uint8_t buf[512];
  uint32_t sent = 0;
  while (file.available() && sent < fileSize) {
    int rd = file.read(buf, sizeof(buf));
    if (rd <= 0) break;
    Serial.write(buf, rd);
    sent += rd;
    delay(2);
  }
  file.close();
  Serial.println("\n[USB] Transfer complete");
}

void openUSBFile() {
  if (usbFileCnt == 0) return;
  
  USBFile* file = &usbFiles[usbFileIdx];
  
  if (file->isDir) {
    char newPath[128];
    snprintf(newPath, 127, "%s%s/", usbCurrentPath, file->name);
    scanUSBFiles(newPath);
    Serial.printf("[USB] Opened: %s\n", newPath);
  } else {
    Serial.printf("[USB] Selected: %s (%lu bytes)\n", file->name, file->size);
    char fullPath[256];
    snprintf(fullPath, 255, "%s%s", usbCurrentPath, file->name);
    sendFileOverSerial(fullPath);
  }
}

