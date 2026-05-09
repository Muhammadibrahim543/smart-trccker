// ════════════════════════════════════════════════════════════════
//  PAGES.CPP — GPS + IMU + HEALTH TRACKER v4.1
//  All UI page implementations: drawHeader, drawFooter, drawBody,
//  and every individual GPS / IMU / Health page function.
// ════════════════════════════════════════════════════════════════

#include "Pages.h"
#include "Sensors.h"
#include "BMP280.h"
#include "UI_Elements.h"
#include "Compass.h"
#include "FontManager.h"
#include "AHT20.h"
#include "Audio.h"
#include "ESPNow_Transfer.h"
#include "usb_audio.h"   // USB Microphone
// BLE draw functions are defined in BLE_Stream.h / BLE_Mouse.h,
// included only by Main.ino. Forward-declare them here to avoid
// duplicate-symbol linker errors.
extern bool bleStreamActive;
extern bool bleStreamReady;
extern bool bleMouseActive;
extern bool bleMouseReady;
extern float bleMouseSensitivity;
void drawBLEStream();
void drawBLEMouse();


// ════════════════════════════════════════════════════════════════
//  HEADER
//  Writes directly to tft. (always outside sprite context).
// ════════════════════════════════════════════════════════════════

void drawHeader() {
 uint16_t hAcc = appMode == MODE_GPS  ? C_GPS_ACC  :
                    appMode == MODE_IMU  ? C_IMU_ACC  :
                    appMode == MODE_HLT  ? C_HLT_ACC  :
                    appMode == MODE_CMP  ? C_CMP_ACC  :
                    appMode == MODE_TH   ? C_TH_ACC   :
                    appMode == MODE_MLX  ? C_MLX_ACC  :
                    appMode == MODE_OTG        ? C_OTG_ACC        :
                    appMode == MODE_BLE_STREAM ? C_BLE_STREAM_ACC :
                    appMode == MODE_BLE_MOUSE  ? C_BLE_MOUSE_ACC  :
                    appMode == MODE_ESPNOW     ? C_ENW_ACC        :
                    appMode == MODE_USB_MIC    ? C_USBMIC_ACC     : C_SD_ACC;
    uint16_t hBg  = appMode == MODE_GPS  ? C_GPS_HDR  :
                    appMode == MODE_IMU  ? C_IMU_HDR  :
                    appMode == MODE_HLT  ? C_HLT_HDR  :
                    appMode == MODE_CMP  ? C_CMP_HDR  :
                    appMode == MODE_TH   ? C_TH_HDR   :
                    appMode == MODE_MLX  ? C_MLX_HDR  :
                    appMode == MODE_OTG        ? C_OTG_HDR  :
                    appMode == MODE_BLE_STREAM ? C_BLE_HDR  :
                    appMode == MODE_BLE_MOUSE  ? C_BLE_HDR  :
                    appMode == MODE_ESPNOW     ? C_ENW_HDR  :
                    appMode == MODE_USB_MIC    ? C_USBMIC_HDR : C_SD_HDR;
  tft.fillRect(0, 0, SCR_W, HDR_H, hBg);
  tft.drawFastHLine(0, HDR_H, SCR_W, hAcc);

  if (appMode == MODE_GPS) {
    uint16_t sC = G.sats >= 5 ? C_GREEN : G.sats >= 2 ? C_YELLOW : C_RED;
    for (int i = 0; i < 5; i++) {
      int bh = 4 + i * 3, bx = 4 + i * 6, by = HDR_H - 4 - bh;
      tft.fillRect(bx, by, 4, bh, i < (int)G.sats ? sC : C_BORDER);
    }
    tft.fillCircle(42, HDR_H / 2, 4, G.valid ? C_GREEN : C_RED);
    tft.setTextDatum(ML_DATUM); tft.setTextSize(1);
    tft.setTextColor(G.valid ? C_GREEN : C_RED, hBg);
    tft.drawString(G.valid ? "FIX" : "SRH", 49, HDR_H / 2);

  } else if (appMode == MODE_IMU) {
    tft.fillCircle(8, HDR_H / 2, 4, I.ok ? C_GREEN : C_RED);
    char gb[10]; sprintf(gb, "%.2fG", I.totG);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(C_WHITE, hBg);
    tft.setTextSize(1);
    tft.drawString(gb, 16, HDR_H / 2);

   } else if (appMode == MODE_HLT) {
    tft.fillCircle(8, HDR_H / 2, 4, H.ok ? C_GREEN : C_RED);
    tft.setTextDatum(ML_DATUM); tft.setTextSize(1);
    uint16_t hC = (H.flash && millis() - H.beatMs < 120) ? C_HLT_PNK : C_WHITE;
    if (H.flash && millis() - H.beatMs >= 120) H.flash = false;
    char hb[12]; sprintf(hb, "%.0fbpm", H.bpm);
    tft.setTextColor(H.finger ? hC : C_DIM, hBg);
    tft.drawString(H.finger ? hb : "--bpm", 16, HDR_H / 2);

  } else {  // MODE_SD
    tft.fillCircle(8, HDR_H / 2, 4, sdOK ? C_GREEN : C_RED);
    tft.setTextDatum(ML_DATUM); tft.setTextSize(1);
    tft.setTextColor(sdOK ? C_GREEN : C_RED, hBg);
    tft.drawString(sdOK ? "SD OK" : "NO SD", 16, HDR_H / 2);
  }

  // ── Center label: "SD LOGGER" + REC dot পাশে ────────────────
  if (appMode == MODE_SD) {
    // "SD LOGGER" লেখাটা একটু বামে সরিয়ে REC-এর জায়গা দাও
    bool recOn   = sdLogging;
    bool blink   = recOn && ((millis() / 500) % 2 == 0);
    // label আগে আঁকো
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(hAcc, hBg);
    tft.drawString("SD LOGGER", SCR_W / 2 - 8, HDR_H / 2);
    // REC dot — "SD LOGGER" এর ঠিক পরে
    if (recOn) {
      tft.fillCircle(SCR_W / 2 + 44, HDR_H / 2, 4,
                     blink ? C_RED : 0x4000);
    }
  } else {
    const char* mLabel = appMode == MODE_GPS  ? "GPS TRACKER"  :
                         appMode == MODE_IMU  ? "BMI160 IMU"   :
                         appMode == MODE_HLT  ? "MAX30100"     :
                         appMode == MODE_CMP  ? "COMPASS"      :
                         appMode == MODE_BMP  ? "BMP280"       :
                         appMode == MODE_TH   ? "TEMP/HUMIDITY":
                         appMode == MODE_MLX  ? "THERMAL IR"   :
                         appMode == MODE_OTG        ? "OTG STORAGE"   :
                         appMode == MODE_BLE_STREAM ? "BLE STREAM"    :
                         appMode == MODE_BLE_MOUSE  ? "AIR MOUSE"     :
                         appMode == MODE_ESPNOW     ? "ESPNOW XFER"   :
                         appMode == MODE_USB_MIC    ? "USB MIC"       : "SD LOGGER";
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(hAcc, hBg);
    tft.drawString(mLabel, SCR_W / 2, HDR_H / 2);
  }

  tft.setTextDatum(MR_DATUM);
  if (appMode == MODE_GPS && G.tV) {
    uint8_t bh = (G.hr + TZ_OFFSET) % 24;
    char tb[12]; sprintf(tb, "%02d:%02d", bh, G.mn);
    tft.setTextColor(C_WHITE, hBg);
    tft.drawString(tb, SCR_W - 28, HDR_H / 2);
  }
  drawBattIcon(SCR_W - 4, HDR_H / 2, hBg);
}

// ════════════════════════════════════════════════════════════════
//  FOOTER
//  Writes directly to tft. (always outside sprite context).
// ════════════════════════════════════════════════════════════════

void drawFooter() {
  int fy = SCR_H - FTR_H;
    uint16_t fAcc = appMode == MODE_GPS  ? C_GPS_ACC  :
                  appMode == MODE_IMU  ? C_IMU_ACC  :
                  appMode == MODE_HLT  ? C_HLT_ACC  :
                  appMode == MODE_CMP  ? C_CMP_ACC  :
                  appMode == MODE_TH   ? C_TH_ACC   :
                  appMode == MODE_MLX  ? C_MLX_ACC  :
                  appMode == MODE_AUDIO? C_AUDIO_ACC :
                  appMode == MODE_OTG        ? C_OTG_ACC        :
                  appMode == MODE_BLE_STREAM ? C_BLE_STREAM_ACC :
                  appMode == MODE_BLE_MOUSE  ? C_BLE_MOUSE_ACC  :
                  appMode == MODE_ESPNOW     ? C_ENW_ACC        : C_SD_ACC;
  tft.fillRect(0, fy, SCR_W, FTR_H, C_BG);
  tft.drawFastHLine(0, fy, SCR_W, C_BORDER);

  if (appMode == MODE_GPS) {
    const char* lbl[] = {"DSH", "LOC", "STA", "SIG"};
    int sp = 46, sx = (SCR_W - N_GPS * sp) / 2 + sp / 2;
    for (int i = 0; i < N_GPS; i++) {
      int cx = sx + i * sp;
      if (i == gpsPage) {
        tft.fillRoundRect(cx - 18, fy + 3, 36, 15, 4, fAcc);
        tft.setTextColor(C_BG, fAcc);
      } else {
        tft.setTextColor(C_DIM, C_BG);
      }
      tft.setTextDatum(MC_DATUM); tft.setTextSize(1);
      tft.drawString(lbl[i], cx, fy + 11);
    }

  } else if (appMode == MODE_IMU) {
    const char* lbl[] = {"RAW", "STEP", "ORI"};
    int sp = 60, sx = (SCR_W - N_IMU * sp) / 2 + sp / 2;
    for (int i = 0; i < N_IMU; i++) {
      int cx = sx + i * sp;
      if (i == imuPage) {
        tft.fillRoundRect(cx - 22, fy + 3, 44, 15, 4, fAcc);
        tft.setTextColor(C_WHITE, fAcc);
      } else {
        tft.setTextColor(C_DIM, C_BG);
      }
      tft.setTextDatum(MC_DATUM); tft.setTextSize(1);
      tft.drawString(lbl[i], cx, fy + 11);
    }

 } else if (appMode == MODE_HLT) {
    const char* lbl[] = {"HEART RATE", "SpO2"};
    int sp = SCR_W / N_HLT;
    for (int i = 0; i < N_HLT; i++) {
      int cx = sp * i + sp / 2;
      if (i == hltPage) {
        tft.fillRoundRect(cx - 40, fy + 3, 80, 15, 4, fAcc);
        tft.setTextColor(C_WHITE, fAcc);
      } else {
        tft.setTextColor(C_DIM, C_BG);
      }
      tft.setTextDatum(MC_DATUM); tft.setTextSize(1);
      tft.drawString(lbl[i], cx, fy + 11);
    }

  } else if (appMode == MODE_SD) {
    // চারটা log tab — GPS, HR, PED, CTRL
    const char* lbl[] = {"GPS", "HR", "PED", "CTRL"};
    int sp = 52, sx = 8 + sp / 2;
    for (int i = 0; i < 4; i++) {
      int cx = sx + i * sp;
      if (i == sdPage) {
        tft.fillRoundRect(cx - 22, fy + 3, 44, 15, 4, fAcc);
        tft.setTextColor(C_BG, fAcc);
      } else {
        tft.setTextColor(C_DIM, C_BG);
      }
      tft.setTextDatum(MC_DATUM); tft.setTextSize(1);
      tft.drawString(lbl[i], cx, fy + 11);
    }
  } else if (appMode == MODE_CMP) {
      const char* lbl[] = {"DIAL", "RAW"};
      int sp = 60, sx = (SCR_W - N_CMP * sp) / 2 + sp / 2;
      for (int i = 0; i < N_CMP; i++) {
        int cx = sx + i * sp;
        if (i == cmpPage) {
          tft.fillRoundRect(cx - 22, fy + 3, 44, 15, 4, fAcc);
          tft.setTextColor(C_BG, fAcc);
        } else {
          tft.setTextColor(C_DIM, C_BG);
        }
        tft.setTextDatum(MC_DATUM);
        tft.setTextSize(1);
         tft.drawString(lbl[i], cx, fy + 11);
       }

   } else if (appMode == MODE_BMP) {
     const char* lbl[] = {"TEMP", "PRESS", "ALT"};
     int sp = 70, sx = (SCR_W - N_BMP * sp) / 2 + sp / 2;
     for (int i = 0; i < N_BMP; i++) {
       int cx = sx + i * sp;
      if (i == bmpPage) {
        tft.fillRoundRect(cx - 28, fy + 3, 56, 15, 4, fAcc);
        tft.setTextColor(C_BG, fAcc);
      } else {
        tft.setTextColor(C_DIM, C_BG);
      }
      tft.setTextDatum(MC_DATUM);
      tft.setTextSize(1);
      tft.drawString(lbl[i], cx, fy + 11);
    }
  } else if (appMode == MODE_TH) {
    // Single page — just show "T+H" label centered
    tft.fillRoundRect(SCR_W/2 - 28, fy + 3, 56, 15, 4, fAcc);
    tft.setTextColor(C_BG, fAcc);
    tft.setTextDatum(MC_DATUM); tft.setTextSize(1);
    tft.drawString("TEMP+HUM", SCR_W / 2, fy + 11);
    } else if (appMode == MODE_MLX) {
    tft.fillRoundRect(SCR_W/2 - 32, fy + 3, 64, 15, 4, fAcc);
    tft.setTextColor(C_BG, fAcc);
    tft.setTextDatum(MC_DATUM); tft.setTextSize(1);
    tft.drawString("THERMAL", SCR_W / 2, fy + 11);
  } else if (appMode == MODE_AUDIO) {
    const char* lbl[] = {"REC", "FILES", "LISTEN"};
    int sp = 68, sx = (SCR_W - N_AUDIO_PG * sp) / 2 + sp / 2;
    for (int i = 0; i < N_AUDIO_PG; i++) {
      int cx = sx + i * sp;
      if (i == audioPage) {
        tft.fillRoundRect(cx - 30, fy + 3, 60, 15, 4, fAcc);
        tft.setTextColor(C_BG, fAcc);
      } else {
        tft.setTextColor(C_DIM, C_BG);
      }
      tft.setTextDatum(MC_DATUM); tft.setTextSize(1);
      tft.drawString(lbl[i], cx, fy + 11);
    }
  } else if (appMode == MODE_OTG) {
    const char* lbl[] = {"STORAGE", "FILES"};
    int sp = 80, sx = (SCR_W - N_OTG * sp) / 2 + sp / 2;
    for (int i = 0; i < N_OTG; i++) {
      int cx = sx + i * sp;
      if (i == otgPage) {
        tft.fillRoundRect(cx - 38, fy + 3, 76, 15, 4, fAcc);
        tft.setTextColor(C_BG, fAcc);
      } else {
        tft.setTextColor(C_DIM, C_BG);
      }
      tft.setTextDatum(MC_DATUM); tft.setTextSize(1);
      tft.drawString(lbl[i], cx, fy + 11);
    }
  } else if (appMode == MODE_BLE_STREAM || appMode == MODE_BLE_MOUSE) {
    // Single-page modes — show mode label only
    const char* mLabel = (appMode == MODE_BLE_STREAM) ? "BLE STREAM" : "AIR MOUSE";
    tft.fillRoundRect(SCR_W/2 - 48, fy + 3, 96, 15, 4, fAcc);
    tft.setTextColor(C_BG, fAcc);
    tft.setTextDatum(MC_DATUM); tft.setTextSize(1);
    tft.drawString(mLabel, SCR_W/2, fy + 11);
  } else if (appMode == MODE_ESPNOW) {
    const char* lbl[] = {"BROWSE", "SEND"};
    int sp = 90, sx = (SCR_W - N_ENW_PG * sp) / 2 + sp / 2;
    for (int i = 0; i < N_ENW_PG; i++) {
      int cx = sx + i * sp;
      if (i == enwPage) {
        tft.fillRoundRect(cx - 38, fy + 3, 76, 15, 4, fAcc);
        tft.setTextColor(C_BG, fAcc);
      } else {
        tft.setTextColor(C_DIM, C_BG);
      }
      tft.setTextDatum(MC_DATUM); tft.setTextSize(1);
      tft.drawString(lbl[i], cx, fy + 11);
    }
  }


  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(C_DARKER, C_BG);
  tft.setTextSize(1);
  tft.drawString("HOLD=RST", SCR_W - 2, fy + 11);
}

// ════════════════════════════════════════════════════════════════
//  USB MICROPHONE PAGE
// ════════════════════════════════════════════════════════════════

void drawUSBMicPage() {
  GFX->fillRect(0, BODY_Y, SCR_W, BODY_H, C_BG);
  
  // ═══ HEADER ═══════════════════════════════════════════════════
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_USBMIC_ACC, C_BG);
  GFX->setTextSize(2);
  GFX->drawString("USB MICROPHONE", SCR_W / 2, BODY_Y + 15);
  
  // ═══ ON/OFF TOGGLE ═════════════════════════════════════════════
  int toggleY = BODY_Y + 45;
  int toggleW = 80;
  int toggleH = 30;
  int toggleX = (SCR_W - toggleW) / 2;
  
  // Toggle box
  uint16_t toggleBg = usbMicEnabled ? C_GREEN : 0x4208;
  uint16_t toggleBorder = usbMicEnabled ? C_WHITE : C_BORDER;
  GFX->fillRoundRect(toggleX, toggleY, toggleW, toggleH, 8, toggleBg);
  GFX->drawRoundRect(toggleX, toggleY, toggleW, toggleH, 8, toggleBorder);
  
  // Toggle text
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(usbMicEnabled ? C_BG : C_WHITE, toggleBg);
  GFX->setTextSize(1);
  GFX->drawString(usbMicEnabled ? "ON" : "OFF", SCR_W / 2, toggleY + 15);
  
  GFX->setTextSize(0);
  GFX->setTextColor(C_DIM, C_BG);
  GFX->drawString("(PREV/NEXT toggle)", SCR_W / 2, toggleY + 28);
  
  // ═══ STATUS ════════════════════════════════════════════════════
  int statusY = toggleY + 50;
  GFX->setTextSize(1);
  GFX->setTextColor(C_WHITE, C_BG);
  GFX->setTextDatum(ML_DATUM);
  GFX->drawString("Status:", 15, statusY);
  
  // Status box
  int statBoxY = statusY + 12;
  int statBoxH = 20;
  GFX->fillRect(15, statBoxY, SCR_W - 30, statBoxH, 0x2104);
  GFX->drawRect(15, statBoxY, SCR_W - 30, statBoxH, C_BORDER);
  
  GFX->setTextDatum(MC_DATUM);
  if (!usbMicEnabled) {
    GFX->setTextColor(C_YELLOW, 0x2104);
    GFX->drawString("DISABLED - Turn ON to stream", SCR_W / 2, statBoxY + 10);
  } else if (usbMicActive) {
    GFX->setTextColor(C_GREEN, 0x2104);
    GFX->drawString("STREAMING", SCR_W / 2, statBoxY + 10);
  } else {
    GFX->setTextColor(C_YELLOW, 0x2104);
    GFX->drawString("READY", SCR_W / 2, statBoxY + 10);
  }
  
  // ═══ INFO ══════════════════════════════════════════════════════
  int infoY = statBoxY + 35;
  GFX->setTextSize(0);
  GFX->setTextColor(C_DIM, C_BG);
  GFX->setTextDatum(ML_DATUM);
  GFX->drawString("16 kHz | Mono | 16-bit PCM", 15, infoY);
  infoY += 10;
  GFX->drawString("Appears in Discord/Zoom/Meet", 15, infoY);
  
  // ═══ HINT ══════════════════════════════════════════════════════
  int hintY = BODY_Y + BODY_H - 25;
  GFX->fillRect(0, hintY - 2, SCR_W, 25, 0x1082);
  GFX->drawFastHLine(0, hintY - 2, SCR_W, C_BORDER);
  GFX->setTextColor(C_USBMIC_ACC, 0x1082);
  GFX->setTextSize(0);
  GFX->setTextDatum(MC_DATUM);
  GFX->drawString("PREV/NEXT: Toggle  SELECT: Enter", SCR_W / 2, hintY + 8);
}

// ════════════════════════════════════════════════════════════════
//  BODY DISPATCHER
//  Called inside sprite context — all rendering via GFX->
// ════════════════════════════════════════════════════════════════

void drawBody() {
  switch (appMode) {
    case MODE_GPS:
      switch (gpsPage) {
        case GPS_DASH:  drawDashboard();    break;
        case GPS_LOC:   drawLocationPage(); break;
        case GPS_STATS: drawStatsPage();    break;
        case GPS_SIG:   drawSignalPage();   break;
      } break;
    case MODE_IMU:
      switch (imuPage) {
        case IMU_RAW:  drawIMURaw();  break;
        case IMU_STEP: drawIMUStep(); break;
        case IMU_ORI:  drawIMUOri();  break;
      } break;
      case MODE_HLT:
      switch (hltPage) {
        case HLT_HR:   drawHRPage();   break;
        case HLT_SPO2: drawSpO2Page(); break;
      } break;
   case MODE_SD:
      switch (sdPage) {
        case SD_GPS_PAGE:  drawSDGPSLog();     break;
        case SD_HR_PAGE:   drawSDHRLog();      break;
        case SD_PED_PAGE:  drawSDPedLog();     break;
        case SD_CTRL_PAGE: drawSDControlPage(); break;
      } break;
    case MODE_CMP:
        switch (cmpPage) {
            case CMP_GRAPHIC: drawCompassPage(); break;
            case CMP_RAW:     drawCompassRaw();  break;
        } break;
    case MODE_AUDIO:
      switch (audioPage) {
        case AUDIO_PAGE_HEAR:   drawAudioHear();   break;
        case AUDIO_PAGE_SPEAK:  drawAudioSpeak();  break;
        case AUDIO_PAGE_LISTEN: drawAudioListen(); break;
      } break;


    case MODE_BMP:
      switch (bmpPage) {
        case BMP_TEMP:  drawBMPTemp();  break;
        case BMP_PRESS: drawBMPPress(); break;
        case BMP_ALT:   drawBMPAlt();   break;
      } break;

    case MODE_TH:
      drawTHPage();
      break;

    case MODE_MLX:
      drawMLXBody();
      break;

    case MODE_OTG:
      drawOTGPage();
      break;

      case MODE_BLE_STREAM:
        drawBLEStream();
        break;

      case MODE_BLE_MOUSE:
        drawBLEMouse();
        break;

      case MODE_ESPNOW:
        drawENWPage();
        break;

      case MODE_USB_MIC:
        drawUSBMicPage();
        break;


  }
}

// ════════════════════════════════════════════════════════════════
//  GPS PAGE 0 — DASHBOARD (REDESIGNED v3)
//  TIME: Custom FreeFont (digital_750pt7b + digital_725pt7b)
//  ALTITUDE: BMP280 sensor (barometric, accurate)
//  HEART RATE: beating heart icon LEFT + BPM value RIGHT
//  + Speed | Bottom Bar
//  Layout optimized for 240×280, 1.69" display
// ════════════════════════════════════════════════════════════════
void drawDashboard() {
  int y = 2;

  // ═══════════════════════════════════════════════════════════
  //  TIME — Main Focus (Custom Digital FreeFont)
  //  HH:MM = 50pt, SS = 25pt (just like original dashboard)
  // ═══════════════════════════════════════════════════════════
  if (G.tV) {
    uint8_t h = (G.hr + TZ_OFFSET) % 24;

    // HH:MM — 50pt Digital Font
    fmgr.setProfile(CTX_VALUE, FONT_HUGE, STYLE_MONO, C_WHITE, C_BG);
    fmgr.applyContext(CTX_VALUE);
    GFX->setFreeFont(&digital_750pt7b);
    GFX->setTextDatum(MC_DATUM);

    char time_hm[16];
    sprintf(time_hm, "%02d:%02d", h, G.mn);
    GFX->drawString(time_hm, 120, y + 34);

    // SS — 25pt Digital Font
    fmgr.setProfile(CTX_HEADER, FONT_MEDIUM, STYLE_MONO, C_DIM, C_BG);
    fmgr.applyContext(CTX_HEADER);
    GFX->setFreeFont(&digital_725pt7b);

    char time_ss[8];
    sprintf(time_ss, "%02d", G.sc);
    GFX->drawString(time_ss, 202, y + 100);

    GFX->setFreeFont(nullptr);  // Reset to default font
    y += 82;
  } else {
    // No time — show placeholder with default font
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(4);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->drawString("--:--", SCR_W / 2 - 10, y + 30);
    GFX->setTextSize(2);
    GFX->drawString("--", SCR_W / 2 + 50, y + 40);
    y += 68;
  }

  // Small gap after time
  y += 2;

  // ═══════════════════════════════════════════════════════════
  //  SPEED — Secondary Focus
  // ═══════════════════════════════════════════════════════════
  {
    GFX->setTextDatum(TC_DATUM);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->setTextSize(1);
    GFX->drawString("CURRENT SPEED", SCR_W / 2, y);
    y += 12;

    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(4);
    char spd[12];
    if (G.valid && G.spd >= 0) {
      snprintf(spd, sizeof(spd), "%.0f", G.spd);
      GFX->setTextColor(spdColor(G.spd), C_BG);
    } else {
      strcpy(spd, "--");
      GFX->setTextColor(C_DIM, C_BG);
    }
    GFX->drawString(spd, SCR_W / 2, y + 32);

    GFX->setTextSize(1);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->drawString("km/h", SCR_W / 2, y + 52);
    y += 62;
  }

  // Gap before bottom cards
  y += 4;

  // ═══════════════════════════════════════════════════════════
  //  ALTITUDE + HEART RATE — Two small cards side by side
  // ═══════════════════════════════════════════════════════════
  const int CARD_W = (SCR_W - 12) / 2;   // 114px each
  const int CARD_H = 58;
  const int GAP = 4;

  // ── LEFT: ALTITUDE (from BMP280 sensor) ────────────────────
  dCard(4, y, CARD_W, CARD_H);
  {
    // Card title bar
    GFX->fillRect(4 + 2, y + 2, CARD_W - 4, 1, C_BORDER);

    GFX->setTextDatum(TC_DATUM);
    GFX->setTextColor(C_DIM, C_CARD);
    GFX->setTextSize(1);
    GFX->drawString("ALTITUDE", 4 + CARD_W / 2, y + 8);

    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(2);

    // ── BMP280 Altitude — use cached B struct (updated every 100ms)
    char alt[16];
    uint16_t altCol;

    if (B.ok) {
      snprintf(alt, sizeof(alt), "%.1f", B.alt);
      altCol = (B.alt > 3000) ? C_RED :
               (B.alt > 1000) ? C_ORANGE :
               (B.alt > 100)  ? C_YELLOW : C_GREEN;
    } else {
      strcpy(alt, "--");
      altCol = C_DIM;
    }

    GFX->setTextColor(altCol, C_CARD);
    GFX->drawString(alt, 4 + CARD_W / 2, y + 30);

    GFX->setTextSize(1);
    GFX->setTextColor(C_DIM, C_CARD);
    GFX->drawString("m", 4 + CARD_W / 2, y + 48);
  }

  // ── RIGHT: HEART RATE — Beating heart (left) + BPM (right) ─
  int xRight = 4 + CARD_W + GAP;
  dCard(xRight, y, CARD_W, CARD_H);
  {
    GFX->fillRect(xRight + 2, y + 2, CARD_W - 4, 1, C_BORDER);

    GFX->setTextDatum(TC_DATUM);
    GFX->setTextColor(C_DIM, C_CARD);
    GFX->setTextSize(1);
    GFX->drawString("HEART RATE", xRight + CARD_W / 2, y + 8);

    // ── LEFT SIDE: Beating Heart Icon ─────────────────────
    int heartCX = xRight + 22;   // বাম পাশে হার্ট
    int heartCY = y + 32;

    if (H.finger && H.bpm > 0) {
      // Calculate beat phase (0.0 to 1.0)
      unsigned long now = millis();
      float beatPeriod = 60000.0f / H.bpm;
      float phase = fmod((float)now, beatPeriod) / beatPeriod;

      int baseSize = 4;
      int beatSize;

      if (phase < 0.1) {
        beatSize = baseSize + (int)(3.0f * (phase / 0.1f));   // 4→7
      } else if (phase < 0.2) {
        beatSize = baseSize + 3 - (int)(3.0f * ((phase - 0.1f) / 0.1f)); // 7→4
      } else {
        beatSize = baseSize;
      }

      uint16_t heartColor = H.flash ? C_RED : 0xE104;

      // বাম বৃত্ত
      GFX->fillCircle(heartCX - beatSize/2, heartCY, beatSize/2, heartColor);
      // ডান বৃত্ত
      GFX->fillCircle(heartCX + beatSize/2, heartCY, beatSize/2, heartColor);
      // নিচের ত্রিভুজ
      GFX->fillTriangle(
        heartCX - beatSize, heartCY,
        heartCX + beatSize, heartCY,
        heartCX, heartCY + beatSize,
        heartColor
      );

      // ── RIGHT SIDE: BPM Value ───────────────────────────
      GFX->setTextDatum(ML_DATUM);
      GFX->setTextSize(2);
      char hr[12];
      snprintf(hr, sizeof(hr), "%.0f", H.bpm);
      uint16_t hrCol = (H.bpm > 120) ? C_RED :
                       (H.bpm > 80)  ? C_YELLOW :
                       (H.bpm > 50)  ? C_GREEN : C_HLT_ACC;
      GFX->setTextColor(hrCol, C_CARD);
      GFX->drawString(hr, xRight + 45, y + 26);

      // "bpm" label
      GFX->setTextSize(1);
      GFX->setTextColor(C_DIM, C_CARD);
      GFX->drawString("bpm", xRight + 45, y + 44);

    } else {
      // No heart rate — small dim heart
      int baseSize = 4;
      uint16_t heartColor = C_DIM;

      GFX->fillCircle(heartCX - baseSize/2, heartCY, baseSize/2, heartColor);
      GFX->fillCircle(heartCX + baseSize/2, heartCY, baseSize/2, heartColor);
      GFX->fillTriangle(
        heartCX - baseSize, heartCY,
        heartCX + baseSize, heartCY,
        heartCX, heartCY + baseSize,
        heartColor
      );

      GFX->setTextDatum(ML_DATUM);
      GFX->setTextSize(2);
      GFX->setTextColor(C_DIM, C_CARD);
      GFX->drawString("--", xRight + 45, y + 26);

      GFX->setTextSize(1);
      GFX->drawString("bpm", xRight + 45, y + 44);
    }
  }

  y += CARD_H + 6;

  // ═══════════════════════════════════════════════════════════
  //  BOTTOM BAR — GPS Fix + Steps + Battery
  // ═══════════════════════════════════════════════════════════
  dCard(4, y, SCR_W - 8, 22);
  {
    // GPS Fix (left)
    GFX->setTextDatum(ML_DATUM);
    GFX->setTextSize(1);
    if (G.valid) {
      char fixB[20];
      snprintf(fixB, sizeof(fixB), "GPS:%dsat", G.sats);
      GFX->setTextColor(C_GREEN, C_CARD);
      GFX->drawString(fixB, 8, y + 11);
    } else {
      GFX->setTextColor(C_RED, C_CARD);
      GFX->drawString("GPS:SRCH", 8, y + 11);
    }

    // Steps (center)
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(1);
    char stp[20];
    snprintf(stp, sizeof(stp), "Steps:%u", I.steps);
    GFX->setTextColor(C_IMU_ACC, C_CARD);
    GFX->drawString(stp, SCR_W / 2, y + 11);

    // 10Hz UPDATE RATE INDICATOR
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(1);
    uint8_t gpsRate = getGPSUpdateRate();
    char rateStr[16];
    
    uint16_t rateColor = (gpsRate >= 9 && gpsRate <= 11) ? C_GPS_ACC :
                         (gpsRate >= 5) ? C_YELLOW : C_RED;
    
    snprintf(rateStr, sizeof(rateStr), "[%d Hz]", gpsRate);
    GFX->setTextColor(rateColor, C_CARD);
    GFX->drawString(rateStr, SCR_W / 2 - 8, y + 11);

    // Battery % (right)
    GFX->setTextDatum(MR_DATUM);
    char batB[10];
    snprintf(batB, sizeof(batB), "Bat:%d%%", batt.pct);
    GFX->setTextColor(batt.pct > 50 ? C_GREEN :
                      batt.pct > 20 ? C_YELLOW : C_RED, C_CARD);
    GFX->drawString(batB, SCR_W - 8, y + 11);
  }
  GFX->setTextDatum(TL_DATUM);
}
// ════════════════════════════════════════════════════════════════
//  GPS PAGE 1 — LOCATION
// ════════════════════════════════════════════════════════════════

void drawLocationPage() {
  int y = 2;
  dTitle("LOCATION DATA", y, C_GPS_ACC);

  // Lat / Lon big card
  dCard(4, y, SCR_W - 8, 60);
  GFX->setTextDatum(ML_DATUM); GFX->setTextColor(C_DIM, C_CARD); GFX->setTextSize(1);
  GFX->drawString("LATITUDE", 10, y + 9);
  GFX->setTextColor(G.valid ? C_GPS_ACC : C_DIM, C_CARD); GFX->setTextSize(2);
  GFX->drawString(fmtDMS(G.lat, true), 10, y + 20);
  GFX->setTextColor(C_DIM, C_CARD); GFX->setTextSize(1);
  GFX->drawString("LONGITUDE", 10, y + 38);
  GFX->setTextColor(G.valid ? C_GPS_ACC : C_DIM, C_CARD); GFX->setTextSize(2);
  GFX->drawString(fmtDMS(G.lon, false), 10, y + 49);
  y += 66;

  int rh = 20; char buf[24];
  sprintf(buf, "%.1f m",       G.alt);               dRow(4, y, SCR_W - 8, rh, "ALTITUDE", buf,  C_ORANGE);
  sprintf(buf, "%.1f km/h",    G.spd);               dRow(4, y, SCR_W - 8, rh, "SPEED",    buf,  spdColor(G.spd));
  sprintf(buf, "%.1f\xB0 %s", G.crs, card(G.crs));  dRow(4, y, SCR_W - 8, rh, "HDG",      buf,  C_YELLOW);
  sprintf(buf, "%d sats",      G.sats);               dRow(4, y, SCR_W - 8, rh, "SAT",      buf,  G.sats >= 4 ? C_GREEN : C_YELLOW);
  if (G.hdop < 9999) sprintf(buf, "%.2f", G.hdop / 100.0); else strcpy(buf, "N/A");
  dRow(4, y, SCR_W - 8, rh, "HDOP", buf, G.hdop < 200 ? C_GREEN : C_YELLOW);
  if (G.dV) dRow(4, y, SCR_W - 8, rh, "DATE", fmtDate(G.dy, G.mo, G.yr).c_str(), C_WHITE);
  if (G.tV) {
    uint8_t bh = (G.hr + TZ_OFFSET) % 24;
    String ts  = fmtTime(bh, G.mn, G.sc) + " BD";
    dRow(4, y, SCR_W - 8, rh, "TIME", ts.c_str(), C_GPS_ACC);
  }
}

// ════════════════════════════════════════════════════════════════
//  GPS PAGE 2 — TRIP STATS
//
//  ★ FIX 1: xb buffer was 32 bytes. The format string:
//    "Steps: %u  |  HR: %.0fbpm  |  Batt: %d%%"
//    with worst-case values "Steps: 65535  |  HR: 200bpm  |  Batt: 100%"
//    produces 45+ characters → stack buffer overflow → ESP32 crash.
//    Fixed by increasing buffer to 64 bytes.
// ════════════════════════════════════════════════════════════════

void drawStatsPage() {
  int y = 2;
  dTitle("TRIP STATISTICS", y, C_GPS_ACC);

  // Total distance big card
  dCard(4, y, SCR_W - 8, 52);
  GFX->setTextDatum(MC_DATUM); GFX->setTextColor(C_DIM, C_CARD); GFX->setTextSize(1);
  GFX->drawString("TOTAL DISTANCE", SCR_W / 2, y + 10);
  GFX->setTextColor(C_GREEN, C_CARD); GFX->setTextSize(3);
  GFX->drawString(fmtDist(trip.dist), SCR_W / 2, y + 36);
  y += 58;

  uint32_t el = (millis() - trip.t0) / 1000;
  char tb[12]; sprintf(tb, "%02d:%02d:%02d", el / 3600, (el % 3600) / 60, el % 60);
  int rh = 20; char buf[24];
  dRow(4, y, SCR_W - 8, rh, "TRIP TIME", tb, C_GPS_ACC);
  sprintf(buf, "%.1f km/h", trip.maxSpd); dRow(4, y, SCR_W - 8, rh, "MAX SPEED", buf,  C_RED);
  sprintf(buf, "%.1f km/h", G.spd);      dRow(4, y, SCR_W - 8, rh, "CURRENT",   buf,  spdColor(G.spd));
  double avg = (el > 0 && trip.dist > 0) ? (trip.dist / 1000.0) / (el / 3600.0) : 0;
  sprintf(buf, "%.1f km/h", avg);         dRow(4, y, SCR_W - 8, rh, "AVERAGE",   buf,  C_YELLOW);
  y += 4;

  // Speed meter bar
  dCard(4, y, SCR_W - 8, 28);
  GFX->setTextDatum(ML_DATUM); GFX->setTextColor(C_DIM, C_CARD); GFX->setTextSize(1);
  GFX->drawString("SPD METER", 10, y + 8);
  float pp = trip.maxSpd > 0 ? constrain((float)G.spd / trip.maxSpd, 0, 1) : 0;
  dHBar(10, y + 16, SCR_W - 28, 8, pp, spdColor(G.spd));
  y += 32;

  // ── FIX 1: was char xb[32] — too small, caused stack overflow → crash ──
  char xb[64];
  sprintf(xb, "Steps: %u  |  HR: %.0fbpm  |  Batt: %d%%", I.steps, H.bpm, batt.pct);
  dCard(4, y, SCR_W - 8, 22);
  GFX->setTextDatum(MC_DATUM); GFX->setTextColor(C_IMU_ACC, C_CARD); GFX->setTextSize(1);
  GFX->drawString(xb, SCR_W / 2, y + 11);
}

// ════════════════════════════════════════════════════════════════
//  GPS PAGE 3 — SIGNAL
// ════════════════════════════════════════════════════════════════

void drawSignalPage() {
  int y = 2;
  dTitle("GPS SIGNAL", y, C_GPS_ACC);

  // Satellite count
  uint16_t sC = G.sats >= 6 ? C_GREEN : G.sats >= 3 ? C_YELLOW : C_RED;
  dCard(4, y, SCR_W - 8, 58);
  GFX->setTextDatum(MC_DATUM); GFX->setTextColor(sC, C_CARD); GFX->setTextSize(6);
  char sb[4]; sprintf(sb, "%d", G.sats);
  GFX->drawString(sb, SCR_W / 2, y + 30);
  GFX->setTextColor(C_DIM, C_CARD); GFX->setTextSize(1);
  GFX->drawString("SATELLITES LOCKED", SCR_W / 2, y + 52);
  y += 64;

  // Signal bars
  dCard(4, y, SCR_W - 8, 55);
  GFX->setTextDatum(MC_DATUM); GFX->setTextColor(C_DIM, C_CARD); GFX->setTextSize(1);
  GFX->drawString("SIGNAL BARS", SCR_W / 2, y + 8);
  int bW = 12, bMH = 35, bGap = 4, mB = 12;
  int tW = mB * (bW + bGap) - bGap, sx = (SCR_W - tW) / 2, bBase = y + 52;
  for (int i = 0; i < mB; i++) {
    bool a  = (i < (int)G.sats);
    int  bh = a ? (bMH / 2 + (((i * 7 + 3) % 5) * bMH / 10)) : 6;
    bh = constrain(bh, 6, bMH);
    int bx = sx + i * (bW + bGap), by = bBase - bh;
    GFX->fillRect(bx, by, bW, bh, a ? sC : C_BORDER);
    if (!a) GFX->drawRect(bx, by, bW, bh, C_BORDER);
  }
  y += 62;

  // HDOP bar
  dCard(4, y, SCR_W - 8, 28);
  float hv = G.hdop < 9999 ? G.hdop / 100.0f : 10;
  float hp = constrain(1 - (hv / 10), 0, 1);
  uint16_t hC = hv < 2 ? C_GREEN : hv < 5 ? C_YELLOW : C_RED;
  char hb[8]; if (G.hdop < 9999) sprintf(hb, "%.2f", hv); else strcpy(hb, "N/A");
  GFX->setTextDatum(ML_DATUM); GFX->setTextColor(C_DIM, C_CARD); GFX->setTextSize(1);
  GFX->drawString("HDOP:", 10, y + 9);
  GFX->setTextColor(hC, C_CARD); GFX->drawString(hb, 46, y + 9);
  dHBar(10, y + 18, SCR_W - 28, 7, hp, hC);
  y += 34;

  // Fix quality label
  const char* fq; uint16_t fqC;
  if      (!G.valid)      { fq = "SEARCHING\xC9"; fqC = C_RED;    }
  else if (G.sats >= 6)   { fq = "EXCELLENT FIX"; fqC = C_GREEN;  }
  else if (G.sats >= 4)   { fq = "GOOD FIX";      fqC = C_YELLOW; }
  else                    { fq = "WEAK FIX";       fqC = C_ORANGE; }
  dCard(4, y, SCR_W - 8, 22);
  GFX->setTextDatum(MC_DATUM); GFX->setTextColor(fqC, C_CARD);
  GFX->drawString(fq, SCR_W / 2, y + 11);
}

// ════════════════════════════════════════════════════════════════
//  IMU PAGE 0 — RAW XYZ
// ════════════════════════════════════════════════════════════════

void drawIMURaw() {
  int y = 2;
  dTitle("ACCELEROMETER  (G)", y, C_IMU_ACC);
  dAxis(6, y, SCR_W - 12, 28, I.axG, 4, C_AX, "X"); y += 30;
  dAxis(6, y, SCR_W - 12, 28, I.ayG, 4, C_AY, "Y"); y += 30;
  dAxis(6, y, SCR_W - 12, 28, I.azG, 4, C_AZ, "Z"); y += 34;
  dTitle("GYROSCOPE  (deg/s)", y, C_IMU_ACC);
  dAxis(6, y, SCR_W - 12, 28, I.gxD, 500, C_GX, "X"); y += 30;
  dAxis(6, y, SCR_W - 12, 28, I.gyD, 500, C_GY, "Y"); y += 30;
  dAxis(6, y, SCR_W - 12, 28, I.gzD, 500, C_GZ, "Z"); y += 34;

  dCard(6, y, SCR_W - 12, 28);
  char buf[40];
  sprintf(buf, "Ax:%.2f  Ay:%.2f  Az:%.2f", I.axG, I.ayG, I.azG);
  GFX->setTextDatum(MC_DATUM); GFX->setTextColor(C_DIM, C_CARD); GFX->setTextSize(1);
  GFX->drawString(buf, SCR_W / 2, y + 9);
  sprintf(buf, "Gx:%.0f  Gy:%.0f  Gz:%.0f", I.gxD, I.gyD, I.gzD);
  GFX->drawString(buf, SCR_W / 2, y + 20);
}

// ════════════════════════════════════════════════════════════════
//  IMU PAGE 1 — PEDOMETER
// ════════════════════════════════════════════════════════════════

void drawIMUStep() {
  int y = 2;
  dTitle("PEDOMETER", y, C_IMU_ACC);

  // Step arc
  float   pct = constrain((float)I.steps / STEP_GOAL, 0, 1);
  int cx = SCR_W / 2, cy = y + 54;
  dArc(cx, cy, 48, 10, pct, C_IMU_ACC, C_CARD2);
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_WHITE, C_BG); GFX->setTextSize(3);
  char sb[10]; sprintf(sb, "%u", I.steps);
  GFX->drawString(sb, cx, cy - 4);
  GFX->setTextColor(C_DIM, C_BG); GFX->setTextSize(1);
  GFX->drawString("steps", cx, cy + 18);
  char gp[16]; sprintf(gp, "%.0f%% of %d", pct * 100, STEP_GOAL);
  GFX->setTextColor(pct >= 1 ? C_GREEN : C_IMU_ACC, C_BG);
  GFX->drawString(gp, cx, cy + 30);
  y = cy + 48;

  int rh = 20; char buf[20];
  sprintf(buf, "%lu spm",      I.cad);               dRow(6, y, SCR_W - 12, rh, "CADENCE",  buf, I.cad > 0 ? C_GREEN : C_DIM);
  sprintf(buf, "%.2f km",      I.steps * 0.00075f);  dRow(6, y, SCR_W - 12, rh, "EST DIST", buf, C_YELLOW);
  sprintf(buf, "%.0f kcal",    I.steps * 0.04f);     dRow(6, y, SCR_W - 12, rh, "EST KCAL", buf, C_ORANGE);

  // Activity label
  dCard(6, y, SCR_W - 12, 22);
  const char* act; uint16_t aC;
  if      (!I.ok)        { act = "IMU NOT FOUND"; aC = C_RED;    }
  else if (I.cad > 80)   { act = "RUNNING";       aC = C_GREEN;  }
  else if (I.cad > 30)   { act = "WALKING";       aC = C_YELLOW; }
  else if (I.moving)     { act = "SLOW MOVE";     aC = C_ORANGE; }
  else                   { act = "STATIONARY";    aC = C_DIM;    }
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(aC, C_CARD);
  GFX->drawString(act, SCR_W / 2, y + 11);
}

// ════════════════════════════════════════════════════════════════
//  IMU PAGE 2 — ORIENTATION
// ════════════════════════════════════════════════════════════════

void drawIMUOri() {
  int y = 2;
  dTitle("ORIENTATION", y, C_IMU_ACC);

  // Pitch / Roll cards side by side
  int hw = (SCR_W - 18) / 2;
  dCard(6, y, hw, 58);
  GFX->setTextDatum(MC_DATUM); GFX->setTextColor(C_DIM, C_CARD); GFX->setTextSize(1);
  GFX->drawString("PITCH", 6 + hw / 2, y + 10);
  GFX->setTextColor(C_AY, C_CARD); GFX->setTextSize(2);
  char pb[10]; sprintf(pb, "%.1f\xB0", I.pitch);
  GFX->drawString(pb, 6 + hw / 2, y + 36);

  int rx = 12 + hw;
  dCard(rx, y, hw, 58);
  GFX->setTextColor(C_DIM, C_CARD); GFX->setTextSize(1);
  GFX->drawString("ROLL", rx + hw / 2, y + 10);
  GFX->setTextColor(C_AX, C_CARD); GFX->setTextSize(2);
  char rb[10]; sprintf(rb, "%.1f\xB0", I.roll);
  GFX->drawString(rb, rx + hw / 2, y + 36);
  y += 64;

  // Bubble level
  dCard(6, y, SCR_W - 12, 76);
  int cx = SCR_W / 2, cy = y + 38;
  GFX->drawCircle(cx, cy, 34, C_BORDER);
  GFX->drawCircle(cx, cy, 20, C_DARKER);
  GFX->drawFastHLine(cx - 34, cy,       68, C_BORDER);
  GFX->drawFastVLine(cx,      cy - 34,  68, C_BORDER);
  int bx  = constrain((int)(I.roll  * 0.5f), -28, 28);
  int by2 = constrain((int)(I.pitch * 0.5f), -28, 28);
  GFX->drawLine(cx, cy, cx + bx, cy - by2, C_IMU_ACC);
  GFX->drawCircle(cx + bx, cy - by2, 8, C_IMU_ACC);
  GFX->fillCircle(cx + bx, cy - by2, 5, C_IMU_ACC);
  GFX->fillCircle(cx, cy, 3, C_DIM);
  y += 82;

  int rh = 20; char buf[20];
  sprintf(buf, "%.3fG", I.totG);
  dRow(6, y, SCR_W - 12, rh, "TOTAL-G", buf,
       I.totG > 1.5f ? C_RED : I.totG > 1.1f ? C_YELLOW : C_GREEN);
  dRow(6, y, SCR_W - 12, rh, "MOTION",
       I.moving ? "MOVING" : "STILL",
       I.moving ? C_YELLOW : C_DIM);
}

// ════════════════════════════════════════════════════════════════
//  HEALTH PAGE 0 — HEART RATE
// ════════════════════════════════════════════════════════════════

void drawHRPage() {
  int y = 2;

  // Finger status banner
  uint16_t bannerBg = H.finger ? (uint16_t)0x2802 : C_CARD2;
  dCard(4, y, SCR_W - 8, 16, bannerBg);
  GFX->setTextDatum(MC_DATUM); GFX->setTextSize(1);
  GFX->setTextColor(H.finger ? C_GREEN : C_RED, bannerBg);
  GFX->drawString(H.finger ? "FINGER DETECTED" : "PLACE FINGER ON SENSOR",
                  SCR_W / 2, y + 8);
  y += 20;

  // Big BPM readout
  uint16_t bC = H.bpm > 100 ? C_RED : H.bpm > 60 ? C_HLT_ACC : C_DIM;
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(bC, C_BG);
  GFX->setTextSize(6);
  char bb[8];
  if (H.finger && H.bpm > 0) sprintf(bb, "%.0f", H.bpm);
  else                        strcpy(bb, "--");
  GFX->drawString(bb, SCR_W / 2, y + 38);

  // "bpm" unit label — positioned to stay on-screen
  GFX->setTextColor(C_DIM, C_BG);
  GFX->setTextSize(2);
  GFX->setTextDatum(MR_DATUM);
  GFX->drawString("bpm", SCR_W - 4, y + 56);
  y += 90;

  // HR Zone colour bar
  dCard(4, y, SCR_W - 8, 22, C_CARD2);
  int barX = 38, barW = SCR_W - 82, barY = y + 7, barH = 8;
  uint16_t zC[] = {C_BLUE, C_GREEN, C_YELLOW, C_ORANGE, C_RED};
  int zBr[]     = {0, 40, 100, 140, 160, 185};
  for (int i = 0; i < 5; i++) {
    int x1 = barX + (zBr[i]     * barW) / 200;
    int x2 = barX + (zBr[i + 1] * barW) / 200;
    GFX->fillRect(x1, barY, x2 - x1, barH, zC[i]);
  }
  // Moving marker
  if (H.finger && H.bpm > 0) {
    int mx = barX + (int)(H.bpm * barW / 200.0f);
    mx = constrain(mx, barX, barX + barW - 2);
    GFX->fillRect(mx, barY - 2, 3, barH + 4, C_WHITE);
  }
  GFX->setTextDatum(ML_DATUM); GFX->setTextColor(C_DIM, C_CARD2); GFX->setTextSize(1);
  GFX->drawString("REST", 6, y + 11);
  GFX->setTextDatum(MR_DATUM);
  GFX->drawString("MAX",  SCR_W - 6, y + 11);
  y += 28;

  // Waveform graph
  dCard(4, y, SCR_W - 8, 54, C_CARD2);
  GFX->setTextDatum(ML_DATUM); GFX->setTextColor(C_DIM, C_CARD2); GFX->setTextSize(1);
  GFX->drawString("WAVEFORM", 8, y + 7);
  int gx = 6, gy = y + 14, gw = SCR_W - 20, gh = 34;
  GFX->drawRect(gx, gy, gw, gh, C_BORDER);

  float wMin = 99999, wMax = -99999;
  for (int i = 0; i < 60; i++) {
    if (H.wave[i] < wMin) wMin = H.wave[i];
    if (H.wave[i] > wMax) wMax = H.wave[i];
  }
  float rng = wMax - wMin;
  if (rng > 20 && H.finger) {
    uint8_t st = H.wIdx % 60;
    for (int i = 0; i < 59; i++) {
      uint8_t idx  = (st + i)     % 60;
      uint8_t idxN = (st + i + 1) % 60;
      float n1 = (H.wave[idx]  - wMin) / rng;
      float n2 = (H.wave[idxN] - wMin) / rng;
      int wx  = gx + 2 + (i       * (gw - 4)) / 59;
      int wxN = gx + 2 + ((i + 1) * (gw - 4)) / 59;
      int wy  = gy + gh - 2 - (int)(n1 * (gh - 4));
      int wyN = gy + gh - 2 - (int)(n2 * (gh - 4));
      GFX->drawLine(wx, wy, wxN, wyN, C_HLT_ACC);
    }
  } else {
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_DARKER, C_CARD2);
    GFX->drawString(H.finger ? "Acquiring..." : "No finger detected",
                    SCR_W / 2, gy + gh / 2);
  }
  y += 60;

  // HR Zone label
  const char* zn; uint16_t zc;
  if      (!H.finger || H.bpm == 0) { zn = "---";        zc = C_DIM;     }
  else if (H.bpm < 60)              { zn = "RESTING";    zc = C_GPS_ACC; }
  else if (H.bpm < 100)             { zn = "FAT BURN";   zc = C_GREEN;   }
  else if (H.bpm < 140)             { zn = "CARDIO";     zc = C_YELLOW;  }
  else if (H.bpm < 160)             { zn = "PEAK";       zc = C_ORANGE;  }
  else                              { zn = "MAX EFFORT"; zc = C_RED;     }
  dCard(4, y, SCR_W - 8, 20);
  GFX->setTextDatum(ML_DATUM); GFX->setTextColor(C_DIM, C_CARD); GFX->setTextSize(1);
  GFX->drawString("ZONE", 8, y + 10);
  GFX->setTextDatum(MR_DATUM); GFX->setTextColor(zc, C_CARD);
  GFX->drawString(zn, SCR_W - 8, y + 10);
}

// ════════════════════════════════════════════════════════════════
//  HEALTH PAGE 1 — SpO2
// ════════════════════════════════════════════════════════════════

void drawSpO2Page() {
  int y = 4;
  int cx = SCR_W / 2, cy = y + 62;

  // SpO2 arc
  float    pct = H.finger && H.spo2 > 0 ? constrain(H.spo2 / 100.0f, 0, 1) : 0;
  uint16_t oc  = H.spo2 >= 98 ? C_GREEN  :
                 H.spo2 >= 95 ? C_YELLOW :
                 H.spo2 >= 90 ? C_ORANGE :
                 H.spo2  > 0  ? C_RED    : C_DARKER;
  dArc(cx, cy, 52, 12, pct, oc, C_CARD2);
  GFX->setTextDatum(MC_DATUM); GFX->setTextColor(oc, C_BG); GFX->setTextSize(4);
  char sp[8];
  if (H.finger && H.spo2 > 0) sprintf(sp, "%d%%", H.spo2); else strcpy(sp, "--%");
  GFX->drawString(sp, cx, cy - 4);
  GFX->setTextColor(C_DIM, C_BG); GFX->setTextSize(1);
  GFX->drawString("BLOOD OXYGEN", cx, cy + 24);
  y = cy + 42;

  // Status label
  const char* st; uint16_t sc;
  if      (!H.finger)      { st = "PLACE FINGER ON SENSOR"; sc = C_DIM;    }
  else if (H.spo2 == 0)    { st = "MEASURING...";           sc = C_YELLOW; }
  else if (H.spo2 >= 98)   { st = "NORMAL";                 sc = C_GREEN;  }
  else if (H.spo2 >= 95)   { st = "ACCEPTABLE";             sc = C_YELLOW; }
  else if (H.spo2 >= 90)   { st = "LOW — CAUTION";          sc = C_ORANGE; }
  else                     { st = "CRITICAL";               sc = C_RED;    }
  dCard(4, y, SCR_W - 8, 22);
  GFX->setTextDatum(MC_DATUM); GFX->setTextColor(sc, C_CARD);
  GFX->drawString(st, SCR_W / 2, y + 11);
  y += 28;

  int rh = 20; char buf[20];
  sprintf(buf, "%.0f bpm", H.bpm);
  dRow(4, y, SCR_W - 8, rh, "HEART RATE", buf, H.bpm > 0 ? C_HLT_ACC : C_DIM);
  sprintf(buf, "%.2fV  %d%%", batt.v, batt.pct);
  dRow(4, y, SCR_W - 8, rh, "BATTERY", buf,
       batt.pct > 50 ? C_GREEN : batt.pct > 20 ? C_YELLOW : C_RED);
  y += 4;

  // SpO2 bar card
  dCard(4, y, SCR_W - 8, 28);
  GFX->setTextDatum(ML_DATUM); GFX->setTextColor(C_DIM, C_CARD); GFX->setTextSize(1);
  GFX->drawString("SpO2", 8, y + 9);
  GFX->setTextColor(oc, C_CARD);
  char sv[8]; sprintf(sv, "%d%%", H.spo2);
  GFX->drawString(sv, 48, y + 9);
  float bp = H.spo2 > 70 ? (H.spo2 - 70) / 30.0f : 0;
  dHBar(8, y + 18, SCR_W - 24, 7, bp, oc);
  y += 34;

  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_DARKER, C_BG);
  GFX->setTextSize(1);
  GFX->drawString("For reference only — not medical device", SCR_W / 2, y + 4);
}



// ════════════════════════════════════════════════════════════════
//  SD LOG VIEWER — Pages.cpp  [ADD-ON BLOCK]
//  Paste this entire block at the very END of Pages.cpp,
//  after the last existing function (drawSpO2Page).
//
//  Three page functions:
//    drawSDGPSLog()   — GPS  log viewer  (SD_GPS_PAGE)
//    drawSDHRLog()    — HR   log viewer  (SD_HR_PAGE)
//    drawSDPedLog()   — PED  log viewer  (SD_PED_PAGE)
//
//  Layout (inside 240 × 226 sprite):
//    y=0   h=18  — title bar (channel name + entry count)
//    y=20  h=48  — card 0  (most recent entry)
//    y=72  h=48  — card 1
//    y=124 h=48  — card 2
//    y=176 h=48  — card 3  (oldest of the 4 shown)
//    All rendering via GFX->  (sprite-safe).
// ════════════════════════════════════════════════════════════════

#include "SDCard.h"   // for sdOK, ring-buffer externs

// ── Shared title bar ─────────────────────────────────────────────
static void sdTitleBar(const char* label, uint16_t acc, uint8_t cnt) {
  GFX->fillRect(0, 0, SCR_W, 18, C_CARD2);
  GFX->drawFastHLine(0, 18, SCR_W, acc);

  // SD status dot
  GFX->fillCircle(7, 9, 3, sdOK ? C_GREEN : C_RED);

  // Channel label
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(acc, C_CARD2);
  GFX->setTextSize(1);
  GFX->drawString(label, 14, 9);

  // Entry count (top-right)
  char cb[16]; snprintf(cb, sizeof(cb), "%d entries", cnt);
  GFX->setTextDatum(MR_DATUM);
  GFX->setTextColor(C_DIM, C_CARD2);
  GFX->drawString(cb, SCR_W - 2, 9);

  GFX->setTextDatum(TL_DATUM);
}

// ── Empty-state placeholder ──────────────────────────────────────
static void sdEmptyState() {
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextSize(1);
  GFX->setTextColor(C_DIM, C_BG);
  GFX->drawString("No entries yet", SCR_W / 2, 110);
  GFX->drawString("Logging every 5s...", SCR_W / 2, 124);
  GFX->setTextDatum(TL_DATUM);
}

// ════════════════════════════════════════════════════════════════
//  GPS ENTRY CARD
// ════════════════════════════════════════════════════════════════
static void drawGPSCard(int y, const SDEntry& e) {
  const int X = 2, W = SCR_W - 4, H = 48;

  // Card background + border
  GFX->fillRoundRect(X, y, W, H, 5, C_CARD);
  GFX->drawRoundRect(X, y, W, H, 5, C_BORDER);
  // Left accent strip
  GFX->fillRoundRect(X, y + 2, 4, H - 4, 2, C_GPS_ACC);

  GFX->setTextSize(1);

  // ── Row 1: timestamp (left) + satellite count (right) ────────
  char ts[12];
  if (e.hasTime) snprintf(ts, sizeof(ts), "%02d:%02d:%02d", e.hr, e.mn, e.sc);
  else           strcpy(ts, "--:--:--");
  GFX->setTextDatum(TL_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString(ts, X + 8, y + 3);

  char sb[10]; snprintf(sb, sizeof(sb), "%dsat", e.sats);
  GFX->setTextDatum(TR_DATUM);
  GFX->setTextColor(e.sats >= 4 ? C_GREEN :
                    e.sats >= 2 ? C_YELLOW : C_RED, C_CARD);
  GFX->drawString(sb, X + W - 2, y + 3);

  // ── Row 2: latitude / longitude ──────────────────────────────
  char latB[14], lonB[14];
  snprintf(latB, sizeof(latB), "%.5f", e.lat);
  snprintf(lonB, sizeof(lonB), "%.5f", e.lon);
  GFX->setTextDatum(TL_DATUM);
  GFX->setTextColor(C_WHITE, C_CARD);
  GFX->drawString(latB, X + 8, y + 15);
  GFX->setTextColor(C_GPS_ACC, C_CARD);
  GFX->drawString(lonB, X + 8 + 110, y + 15);

  // ── Row 3: speed (left) + altitude (right) ───────────────────
  char spdB[16]; snprintf(spdB, sizeof(spdB), "%.1fkm/h", e.spd * 1.852f);
  GFX->setTextColor(spdColor(e.spd), C_CARD);
  GFX->setTextDatum(TL_DATUM);
  GFX->drawString(spdB, X + 8, y + 27);

  char altB[14]; snprintf(altB, sizeof(altB), "Alt %.0fm", e.alt);
  GFX->setTextDatum(TR_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString(altB, X + W - 2, y + 27);

  // ── Row 4: thin signal quality bar ───────────────────────────
  float sigPct = e.sats > 0 ? constrain(e.sats / 10.0f, 0.0f, 1.0f) : 0.0f;
  GFX->fillRoundRect(X + 8, y + 40, W - 12, 4, 2, C_CARD2);
  if (sigPct > 0)
    GFX->fillRoundRect(X + 8, y + 40,
      (int)((W - 12) * sigPct), 4, 2, C_GPS_ACC);

  GFX->setTextDatum(TL_DATUM);
}

// ════════════════════════════════════════════════════════════════
//  HEART-RATE ENTRY CARD
// ════════════════════════════════════════════════════════════════
static void drawHRCard(int y, const SDEntry& e) {
  const int X = 2, W = SCR_W - 4, H = 48;

  GFX->fillRoundRect(X, y, W, H, 5, C_CARD);
  GFX->drawRoundRect(X, y, W, H, 5, C_BORDER);
  GFX->fillRoundRect(X, y + 2, 4, H - 4, 2, C_HLT_ACC);

  GFX->setTextSize(1);

  // ── Row 1: timestamp ─────────────────────────────────────────
  char ts[12];
  if (e.hasTime) snprintf(ts, sizeof(ts), "%02d:%02d:%02d", e.hr, e.mn, e.sc);
  else           strcpy(ts, "--:--:--");
  GFX->setTextDatum(TL_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString(ts, X + 8, y + 3);

  // ── Row 2: BPM (big, left) + SpO2 (right) ───────────────────
  // BPM value — size 2 for prominence
  char bpmB[8]; snprintf(bpmB, sizeof(bpmB), "%.0f", e.bpm);
  GFX->setTextColor(C_HLT_PNK, C_CARD);
  GFX->setTextSize(2);
  GFX->setTextDatum(TL_DATUM);
  GFX->drawString(bpmB, X + 8, y + 13);
  // "BPM" label at size 1 alongside
  GFX->setTextSize(1);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString("BPM", X + 8 + 30, y + 21);

  // SpO2
  char spo2B[10]; snprintf(spo2B, sizeof(spo2B), "SpO2 %d%%", e.spo2);
  GFX->setTextDatum(TR_DATUM);
  uint16_t sCol = e.spo2 >= 95 ? C_GREEN :
                  e.spo2 >= 90 ? C_YELLOW : C_RED;
  GFX->setTextColor(sCol, C_CARD);
  GFX->drawString(spo2B, X + W - 2, y + 18);

  // ── Row 3: heart-rate zone bar ───────────────────────────────
  float zonePct = e.bpm > 0
    ? constrain((e.bpm - 40.0f) / 160.0f, 0.0f, 1.0f) : 0.0f;
  uint16_t zoneC = e.bpm < 80  ? C_BLUE   :
                   e.bpm < 100 ? C_GREEN  :
                   e.bpm < 130 ? C_YELLOW : C_RED;
  GFX->fillRoundRect(X + 8, y + 38, W - 12, 5, 2, C_CARD2);
  if (zonePct > 0)
    GFX->fillRoundRect(X + 8, y + 38,
      (int)((W - 12) * zonePct), 5, 2, zoneC);

  GFX->setTextDatum(TL_DATUM);
}

// ════════════════════════════════════════════════════════════════
//  PEDOMETER ENTRY CARD
// ════════════════════════════════════════════════════════════════
static void drawPedCard(int y, const SDEntry& e) {
  const int X = 2, W = SCR_W - 4, H = 48;

  GFX->fillRoundRect(X, y, W, H, 5, C_CARD);
  GFX->drawRoundRect(X, y, W, H, 5, C_BORDER);
  GFX->fillRoundRect(X, y + 2, 4, H - 4, 2, C_IMU_ACC);

  GFX->setTextSize(1);

  // ── Row 1: timestamp ─────────────────────────────────────────
  char ts[12];
  if (e.hasTime) snprintf(ts, sizeof(ts), "%02d:%02d:%02d", e.hr, e.mn, e.sc);
  else           strcpy(ts, "--:--:--");
  GFX->setTextDatum(TL_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString(ts, X + 8, y + 3);

  // ── Row 2: step count (big, left) + cadence (right) ─────────
  char stB[10]; snprintf(stB, sizeof(stB), "%d", e.steps);
  GFX->setTextColor(C_IMU_ACC, C_CARD);
  GFX->setTextSize(2);
  GFX->setTextDatum(TL_DATUM);
  GFX->drawString(stB, X + 8, y + 13);
  GFX->setTextSize(1);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString("steps", X + 8 + 36, y + 21);

  char cadB[12]; snprintf(cadB, sizeof(cadB), "%lu spm", (unsigned long)e.cad);
  GFX->setTextDatum(TR_DATUM);
  GFX->setTextColor(C_WHITE, C_CARD);
  GFX->drawString(cadB, X + W - 2, y + 18);

  // ── Row 3: goal progress bar ──────────────────────────────────
  float goalPct = constrain((float)e.steps / (float)STEP_GOAL, 0.0f, 1.0f);
  uint16_t gC = goalPct >= 1.0f ? C_GREEN :
                goalPct >= 0.5f ? C_YELLOW : C_IMU_ACC;
  GFX->fillRoundRect(X + 8, y + 38, W - 12, 5, 2, C_CARD2);
  if (goalPct > 0)
    GFX->fillRoundRect(X + 8, y + 38,
      (int)((W - 12) * goalPct), 5, 2, gC);

  GFX->setTextDatum(TL_DATUM);
}

// ── Shared renderer ───────────────────────────────────────────────
//  type: 0=GPS  1=HR  2=PED
static void renderSDLog(SDEntry* ring, uint8_t head, uint8_t cnt,
                        uint8_t type, const char* title, uint16_t acc) {
  spr.fillSprite(C_BG);          // clear body before drawing
  sdTitleBar(title, acc, cnt);

  if (cnt == 0) { sdEmptyState(); return; }

  uint8_t toShow = (cnt < 4) ? cnt : 4;
  for (uint8_t i = 0; i < toShow; i++) {
    // Walk ring buffer backwards: head-1 = newest, head-2 = next, …
    int idx = ((int)head - 1 - (int)i + SD_RING_SIZE) % SD_RING_SIZE;
    int y   = 20 + i * 52;   // 52 = card_h(48) + gap(4)
    switch (type) {
      case 0: drawGPSCard(y, ring[idx]); break;
      case 1: drawHRCard (y, ring[idx]); break;
      case 2: drawPedCard(y, ring[idx]); break;
    }
  }
}

// ════════════════════════════════════════════════════════════════
//  PUBLIC PAGE ENTRY-POINTS  (declared in Pages.h)
// ════════════════════════════════════════════════════════════════

void drawSDGPSLog() {
  renderSDLog(gpsRing, gpsRingHead, gpsRingCnt, 0, "GPS LOG", C_GPS_ACC);
}

void drawSDHRLog() {
  renderSDLog(hrRing, hrRingHead, hrRingCnt, 1, "HR LOG", C_HLT_PNK);
}

void drawSDPedLog() {
  renderSDLog(pedRing, pedRingHead, pedRingCnt, 2, "PEDOMETER LOG", C_IMU_ACC);
}

// ════════════════════════════════════════════════════════════════
//  BMP280 PAGES — Temperature, Pressure, Altitude
// ════════════════════════════════════════════════════════════════

void drawBMPTemp() {
  int y = 2;

  // Check sensor first
  int32_t tempCx100 = bmp280ReadTemp();
  if (tempCx100 == 0 && bmp280ReadPress() == 0) {
    // Show error and return
    GFX->fillRect(0, 0, SCR_W, 226, C_BG);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(3);
    GFX->setTextColor(C_RED, C_BG);
    GFX->drawString("BMP280", SCR_W / 2, 50);
    GFX->drawString("NOT FOUND", SCR_W / 2, 100);
    GFX->setTextSize(1);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->drawString("Check wiring or module", SCR_W / 2, 160);
    return;
  }

  // Title
  dCard(4, y, SCR_W - 8, 20);
  GFX->setTextDatum(ML_DATUM); GFX->setTextColor(C_BMP_ACC, C_CARD); GFX->setTextSize(1);
  GFX->drawString("TEMPERATURE", 8, y + 10);
  y += 24;

  // Big temperature readout
  float tempC = tempCx100 / 100.0f;
  
  char tempStr[16];
  snprintf(tempStr, sizeof(tempStr), "%.1f°C", tempC);
  GFX->setTextDatum(MC_DATUM); GFX->setTextColor(C_BMP_ACC, C_BG); GFX->setTextSize(4);
  GFX->drawString(tempStr, SCR_W / 2, y + 50);
  y += 90;

  // Calculate color based on temperature (DECLARE FIRST)
  uint16_t tCol = tempC < 10 ? C_BLUE :
                  tempC < 20 ? C_GREEN :
                  tempC < 30 ? C_YELLOW : C_RED;
  
  const char* tStatus = tempC < 10 ? "COLD" :
                        tempC < 20 ? "COOL" :
                        tempC < 30 ? "WARM" : "HOT";

  // Temperature info card
  dCard(4, y, SCR_W - 8, 80, C_CARD);
  GFX->setTextSize(1);
  
  // Left side — "BMP280 SENSOR" label
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString("BMP280 SENSOR", 8, y + 12);
  
  // Status — big colored text
  GFX->setTextSize(2);
  GFX->setTextColor(tCol, C_CARD);
  GFX->drawString(tStatus, 8, y + 35);
  
  // Right side — "READY" status
  GFX->setTextDatum(MR_DATUM);
  GFX->setTextColor(C_GREEN, C_CARD);
  GFX->drawString("READY", SCR_W - 8, y + 35);
  GFX->setTextDatum(TL_DATUM);
}


 
// ════════════════════════════════════════════════════════════════
//  BMP280 PRESSURE PAGE — Updated & Simplified
// ════════════════════════════════════════════════════════════════
void drawBMPPress() {
  int y = 2;

  // সেন্সর থেকে সরাসরি প্যাস্কেল (Pa) ইউনিটে ডেটা নিন
  uint32_t pressPA = bmp280ReadPress();
  
  if (pressPA == 0) {
    GFX->fillRect(0, 0, SCR_W, 226, C_BG);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(3);
    GFX->setTextColor(C_RED, C_BG);
    GFX->drawString("BMP280", SCR_W / 2, 50);
    GFX->drawString("NOT FOUND", SCR_W / 2, 100);
    GFX->setTextSize(1);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->drawString("Check wiring or module", SCR_W / 2, 160);
    return;
  }

  // Pa থেকে hPa তে রূপান্তর (১০০ দিয়ে ভাগ)
  float pressHpa = (float)pressPA / 100.0f;

  // Title Card
  dCard(4, y, SCR_W - 8, 20);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_BMP_ACC, C_CARD);
  GFX->setTextSize(1);
  GFX->drawString("PRESSURE", 8, y + 10);
  y += 24;

  // বড় করে প্রেসার প্রদর্শন
  char pressStr[16];
  snprintf(pressStr, sizeof(pressStr), "%.1f", pressHpa);

  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_BMP_ACC, C_BG);
  GFX->setTextSize(5); // সাইজ ৫ সেট করা হয়েছে যেন সুন্দর দেখায়
  GFX->drawString(pressStr, SCR_W / 2, y + 40);

  GFX->setTextSize(2);
  GFX->setTextColor(C_DIM, C_BG);
  GFX->drawString("hPa", SCR_W / 2, y + 75);
  y += 90;

  // প্রেসার অনুযায়ী কালার লজিক
  uint16_t pCol = (pressHpa < 990) ? C_RED :
                  (pressHpa < 1010) ? C_YELLOW :
                  (pressHpa < 1030) ? C_GREEN : C_BLUE;

  const char* pStatus = (pressHpa < 990) ? "LOW (Storm)" :
                        (pressHpa < 1010) ? "FALLING" :
                        (pressHpa < 1030) ? "NORMAL" : "HIGH";

  // Status Info Card
  dCard(4, y, SCR_W - 8, 80, C_CARD);
  GFX->setTextSize(1);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString("BMP280 SENSOR", 8, y + 12);

  GFX->setTextSize(2);
  GFX->setTextColor(pCol, C_CARD);
  GFX->drawString(pStatus, 8, y + 35);

  GFX->setTextDatum(MR_DATUM);
  GFX->setTextColor(C_GREEN, C_CARD);
  GFX->drawString("READY", SCR_W - 8, y + 35);
  GFX->setTextDatum(TL_DATUM);
}

// ════════════════════════════════════════════════════════════════
//  BMP280 ALTITUDE PAGE — Updated & Simplified
// ════════════════════════════════════════════════════════════════
void drawBMPAlt() {
  int y = 2;

  // আন্তর্জাতিক স্ট্যান্ডার্ড সমুদ্রপৃষ্ঠের চাপ
  const float seaLevelHpa = 1013.25f; 
  
  // ক্যালকুলেটেড অল্টিটিউড নিন
  float altM = bmp280CalcAlt(seaLevelHpa);
  
  // সেন্সর কাজ করছে কি না চেক (প্রেসার ০ হলে সেন্সর নাই)
  if (bmp280ReadPress() == 0) {
    GFX->fillRect(0, 0, SCR_W, 226, C_BG);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(3);
    GFX->setTextColor(C_RED, C_BG);
    GFX->drawString("BMP280", SCR_W / 2, 50);
    GFX->drawString("NOT FOUND", SCR_W / 2, 100);
    return;
  }

  // Title Card
  dCard(4, y, SCR_W - 8, 20);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_BMP_ACC, C_CARD);
  GFX->setTextSize(1);
  GFX->drawString("ALTITUDE", 8, y + 10);
  y += 24;

  // বড় করে অল্টিটিউড প্রদর্শন
  char altStr[16];
  snprintf(altStr, sizeof(altStr), "%.1f", altM);

  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_BMP_ACC, C_BG);
  GFX->setTextSize(5);
  GFX->drawString(altStr, SCR_W / 2, y + 40);

  GFX->setTextSize(2);
  GFX->setTextColor(C_DIM, C_BG);
  GFX->drawString("m", SCR_W / 2, y + 75);
  y += 90;

  // উচ্চতা অনুযায়ী কালার লজিক
  uint16_t aCol = (altM < 100) ? C_GREEN :
                  (altM < 500) ? C_YELLOW :
                  (altM < 1000) ? C_ORANGE : C_RED;

  const char* aStatus = (altM < 100) ? "SEA LEVEL" :
                        (altM < 500) ? "LOW ALT" :
                        (altM < 1000) ? "MID ALT" : "HIGH ALT";

  // Status Info Card
  dCard(4, y, SCR_W - 8, 80, C_CARD);
  GFX->setTextSize(1);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString("BMP280 SENSOR", 8, y + 12);

  GFX->setTextSize(2);
  GFX->setTextColor(aCol, C_CARD);
  GFX->drawString(aStatus, 8, y + 35);

  GFX->setTextDatum(MR_DATUM);
  GFX->setTextColor(C_GREEN, C_CARD);
  GFX->drawString("READY", SCR_W - 8, y + 35);
  GFX->setTextDatum(TL_DATUM);
}

// ════════════════════════════════════════════════════════════════
//  SD CONTROL PAGE — Logging on/off window
// ════════════════════════════════════════════════════════════════
void drawSDControlPage() {
  // Title bar
  GFX->fillRect(0, 0, SCR_W, 18, C_CARD2);
  GFX->drawFastHLine(0, 18, SCR_W, C_SD_ACC);
  GFX->fillCircle(7, 9, 3, sdOK ? C_GREEN : C_RED);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_SD_ACC, C_CARD2);
  GFX->setTextSize(1);
  GFX->drawString("SD CONTROL", 14, 9);

  // ── Session info card ─────────────────────────────────────────
  GFX->fillRoundRect(4, 24, SCR_W - 8, 44, 5, C_CARD);
  GFX->drawRoundRect(4, 24, SCR_W - 8, 44, 5, C_BORDER);
  GFX->setTextDatum(TL_DATUM);
  GFX->setTextSize(1);

  if (sdOK) {
    GFX->setTextColor(C_DIM, C_CARD);
    GFX->drawString("SD Card", 12, 30);
    GFX->setTextColor(C_GREEN, C_CARD);
    GFX->drawString("Detected", 12, 42);

    if (sdSessionNum > 0) {
      char sb[24];
      snprintf(sb, sizeof(sb), "Session #%03d", sdSessionNum);
      GFX->setTextColor(C_WHITE, C_CARD);
      GFX->setTextDatum(TR_DATUM);
      GFX->drawString(sb, SCR_W - 10, 30);

      // Logged bytes
      char lb[24];
      if (sdLoggedBytes < 1024)
        snprintf(lb, sizeof(lb), "%lu B", (unsigned long)sdLoggedBytes);
      else
        snprintf(lb, sizeof(lb), "%.1f KB", sdLoggedBytes / 1024.0f);
      GFX->setTextColor(C_DIM, C_CARD);
      GFX->drawString(lb, SCR_W - 10, 42);
    } else {
      GFX->setTextDatum(TR_DATUM);
      GFX->setTextColor(C_DIM, C_CARD);
      GFX->drawString("No session", SCR_W - 10, 36);
    }
  } else {
    GFX->setTextColor(C_RED, C_CARD);
    GFX->setTextDatum(MC_DATUM);
    GFX->drawString("No SD card detected", SCR_W / 2, 46);
  }
  GFX->setTextDatum(TL_DATUM);

  // ── Big START / STOP button ───────────────────────────────────
  bool   recOn = sdLogging;
  bool   blink = recOn && ((millis() / 500) % 2 == 0);
  uint16_t btnC = sdOK ? (recOn ? C_RED : C_GREEN) : C_BORDER;
  uint16_t btnTxt = sdOK ? C_WHITE : C_DIM;

  GFX->fillRoundRect(20, 82, SCR_W - 40, 52, 8, btnC);
  GFX->drawRoundRect(20, 82, SCR_W - 40, 52, 8, C_WHITE);

  // Blinking circle indicator
  GFX->fillCircle(46, 108, 7,
    recOn ? (blink ? C_WHITE : btnC) : C_BG);

  GFX->setTextDatum(MC_DATUM);
  GFX->setTextSize(2);
  GFX->setTextColor(btnTxt, btnC);C_BG;
  GFX->drawString(recOn ? "STOP" : "START", SCR_W / 2 + 8, 108);
  GFX->setTextSize(1);

  // ── Status text ───────────────────────────────────────────────
  GFX->setTextDatum(MC_DATUM);
  if (!sdOK) {
    GFX->setTextColor(C_RED, C_BG);
    GFX->drawString("Insert SD card to log", SCR_W / 2, 150);
  } else if (recOn) {
    GFX->setTextColor(C_DIM, C_BG);
    GFX->drawString("Logging every 5s", SCR_W / 2, 148);
    GFX->setTextColor(C_GREEN, C_BG);
    GFX->drawString("Press encoder to STOP", SCR_W / 2, 162);
  } else {
    GFX->setTextColor(C_DIM, C_BG);
    GFX->drawString("Press encoder to START", SCR_W / 2, 155);
  }
  GFX->setTextDatum(TL_DATUM);
}


// ════════════════════════════════════════════════════════════════
//  AHT20 TEMP & HUMIDITY PAGE  — MODE_TH
//  Single combined page showing both values with animated icons
//  Color-coded values: Green=Normal, Yellow=Caution, Red=Alert
// ════════════════════════════════════════════════════════════════

// ── Animated thermometer icon (x,y = top-left of bounding box) ───
static void drawThermometer(int cx, int cy, float tempC, uint16_t col) {
  // Thermometer tube
  GFX->fillRoundRect(cx - 4, cy - 30, 8, 36, 4, C_CARD2);
  GFX->drawRoundRect(cx - 4, cy - 30, 8, 36, 4, col);

  // Mercury fill — height based on temperature (-10°C to 50°C range)
  float pct = constrain((tempC + 10.0f) / 60.0f, 0.0f, 1.0f);
  int fillH = (int)(28 * pct);
  if (fillH > 0) {
    GFX->fillRoundRect(cx - 2, cy + 4 - fillH, 4, fillH, 1, col);
  }

  // Bulb at bottom
  GFX->fillCircle(cx, cy + 8, 7, col);

  // Tick marks
  for (int i = 0; i < 5; i++) {
    int ty = cy - 26 + i * 7;
    GFX->drawFastHLine(cx + 4, ty, 4, C_BORDER);
  }
}

// ── Animated water drop icon for humidity ─────────────────────────
static void drawWaterDrop(int cx, int cy, float hum, uint16_t col) {
  // Animated: drop "ripples" based on humidity level
  uint32_t t = millis();
  int ripplePhase = (t / 300) % 4;  // 0-3 animation phase

  // Outer ripple (animated)
  if (ripplePhase >= 1) {
    GFX->drawCircle(cx, cy + 6, 12 + ripplePhase, 
                    (col & 0xF7DE) >> 1);  // Dimmer version
  }

  // Water drop body (teardrop shape approximation)
  GFX->fillCircle(cx, cy + 4, 10, col);

  // Triangle top of drop
  GFX->fillTriangle(cx - 7, cy + 4,
                    cx + 7, cy + 4,
                    cx,     cy - 10, col);

  // Fill level inside drop (shows humidity %)
  float fillPct = constrain(hum / 100.0f, 0.0f, 1.0f);
  int fillY = cy + 12 - (int)(16 * fillPct);
  if (fillY < cy + 12) {
    // Clip fill to circle area
    GFX->fillCircle(cx, cy + 4, 8, C_CARD2);   // Empty inside
    // Filled portion
    int fillTop = max(fillY, cy - 4);
    int fillBot = cy + 12;
    int fH = fillBot - fillTop;
    if (fH > 0) {
      GFX->fillRect(cx - 8, fillTop, 16, fH, col);
      // Re-draw circle boundary
      GFX->drawCircle(cx, cy + 4, 10, col);
    }
  }

  // Shine dot
  GFX->fillCircle(cx - 3, cy - 2, 2, 0xFFFF);
}

void drawTHPage() {
  // ── Sensor status check ───────────────────────────────────────
  if (!TH.ok) {
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(2);
    GFX->setTextColor(C_RED, C_BG);
    GFX->drawString("AHT20", SCR_W / 2, 60);
    GFX->drawString("NOT FOUND", SCR_W / 2, 90);
    GFX->setTextSize(1);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->drawString("Check I2C wiring", SCR_W / 2, 120);
    GFX->drawString("Addr: 0x38", SCR_W / 2, 136);
    return;
  }

  // ── Color coding for temperature ──────────────────────────────
  float t = TH.valid ? TH.temp     : 0.0f;
  float h = TH.valid ? TH.humidity : 0.0f;

  uint16_t tCol = !TH.valid ? C_DIM :
                  (t < 0)   ? C_BLUE   :
                  (t < 18)  ? 0x07FF   :   // Cyan = cool
                  (t < 26)  ? C_GREEN  :   // Green = comfortable
                  (t < 32)  ? C_YELLOW :   // Yellow = warm
                              C_RED;       // Red = hot

  uint16_t hCol = !TH.valid ? C_DIM :
                  (h < 20)  ? C_RED    :   // Too dry
                  (h < 40)  ? C_YELLOW :
                  (h < 70)  ? C_GREEN  :   // Comfortable
                  (h < 85)  ? C_YELLOW :
                              C_RED;       // Too humid

  const char* tStatus = !TH.valid ? "---"  :
                        (t < 0)   ? "FREEZING" :
                        (t < 18)  ? "COLD"  :
                        (t < 26)  ? "COMFY" :
                        (t < 32)  ? "WARM"  : "HOT";

  const char* hStatus = !TH.valid ? "---"  :
                        (h < 20)  ? "DRY"   :
                        (h < 40)  ? "LOW"   :
                        (h < 70)  ? "OK"    :
                        (h < 85)  ? "HIGH"  : "WET";

  int y = 2;

  // ══════════════════════════════════════════════════════════════
  //  TOP: TEMPERATURE CARD  (left half)
  // ══════════════════════════════════════════════════════════════
  const int HALF_W = (SCR_W - 12) / 2;  // 114px
  const int CARD_H = 110;

  dCard(4, y, HALF_W, CARD_H);

  // Animated thermometer icon
  drawThermometer(4 + 20, y + 55, t, tCol);

  // Temperature value (big)
  GFX->setTextDatum(TC_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->setTextSize(1);
  GFX->drawString("TEMPERATURE", 4 + HALF_W / 2, y + 5);

  GFX->setTextDatum(MC_DATUM);
  GFX->setTextSize(3);
  GFX->setTextColor(tCol, C_CARD);
  char tBuf[12];
  if (TH.valid) snprintf(tBuf, sizeof(tBuf), "%.1f", t);
  else          strcpy(tBuf, "--.-");
  GFX->drawString(tBuf, 4 + HALF_W / 2 + 10, y + 50);

  // Unit
  GFX->setTextSize(1);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString("\xB0" "C", 4 + HALF_W / 2 + 10, y + 72);

  // Status label
  GFX->fillRoundRect(4 + 4, y + CARD_H - 20, HALF_W - 8, 14, 3, tCol);
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_BG, tCol);
  GFX->setTextSize(1);
  GFX->drawString(tStatus, 4 + HALF_W / 2, y + CARD_H - 13);

  // ══════════════════════════════════════════════════════════════
  //  TOP: HUMIDITY CARD  (right half)
  // ══════════════════════════════════════════════════════════════
  int xR = 4 + HALF_W + 4;
  dCard(xR, y, HALF_W, CARD_H);

  // Animated water drop icon
  drawWaterDrop(xR + 20, y + 55, h, hCol);

  GFX->setTextDatum(TC_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->setTextSize(1);
  GFX->drawString("HUMIDITY", xR + HALF_W / 2, y + 5);

  GFX->setTextDatum(MC_DATUM);
  GFX->setTextSize(3);
  GFX->setTextColor(hCol, C_CARD);
  char hBuf[12];
  if (TH.valid) snprintf(hBuf, sizeof(hBuf), "%.1f", h);
  else          strcpy(hBuf, "--.-");
  GFX->drawString(hBuf, xR + HALF_W / 2 + 10, y + 50);

  GFX->setTextSize(1);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString("%", xR + HALF_W / 2 + 10, y + 72);

  // Status label
  GFX->fillRoundRect(xR + 4, y + CARD_H - 20, HALF_W - 8, 14, 3, hCol);
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_BG, hCol);
  GFX->setTextSize(1);
  GFX->drawString(hStatus, xR + HALF_W / 2, y + CARD_H - 13);

  y += CARD_H + 4;

  // ══════════════════════════════════════════════════════════════
  //  TEMP BAR
  // ══════════════════════════════════════════════════════════════
  dCard(4, y, SCR_W - 8, 22);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->setTextSize(1);
  GFX->drawString("T:", 8, y + 7);

  // Color gradient bar: blue → cyan → green → yellow → red
  int bx = 22, bw = SCR_W - 36, bh = 6, by = y + 14;
  // Draw 5 segments
  uint16_t segs[] = {C_BLUE, 0x07FF, C_GREEN, C_YELLOW, C_RED};
  int segW = bw / 5;
  for (int i = 0; i < 5; i++)
    GFX->fillRect(bx + i * segW, by, segW, bh, segs[i]);

  // Marker at current temperature (-10 to 50°C range)
  float tPct = constrain((t + 10.0f) / 60.0f, 0.0f, 1.0f);
  int mx = bx + (int)(bw * tPct);
  GFX->fillRect(mx - 1, by - 2, 3, bh + 4, C_WHITE);

  // Range labels
  GFX->setTextDatum(ML_DATUM); GFX->setTextColor(C_BLUE,  C_CARD); GFX->drawString("-10", bx, y + 8);
  GFX->setTextDatum(MR_DATUM); GFX->setTextColor(C_RED,   C_CARD); GFX->drawString("50", bx + bw, y + 8);
  y += 26;

  // ══════════════════════════════════════════════════════════════
  //  HUMIDITY BAR
  // ══════════════════════════════════════════════════════════════
  dCard(4, y, SCR_W - 8, 22);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->setTextSize(1);
  GFX->drawString("H:", 8, y + 7);

  float hPct = constrain(h / 100.0f, 0.0f, 1.0f);
  int hFill = (int)((SCR_W - 36) * hPct);
  GFX->fillRoundRect(22, y + 12, SCR_W - 36, 6, 2, C_CARD2);
  if (hFill > 0)
    GFX->fillRoundRect(22, y + 12, hFill, 6, 2, hCol);

  // Humidity marker
  int hmx = 22 + (int)((SCR_W - 36) * hPct);
  GFX->fillRect(hmx - 1, y + 10, 3, 10, C_WHITE);

  GFX->setTextDatum(ML_DATUM); GFX->setTextColor(C_DIM, C_CARD); GFX->drawString("0%", 22, y + 8);
  GFX->setTextDatum(MR_DATUM); GFX->drawString("100%", SCR_W - 6, y + 8);
  y += 26;

  // ══════════════════════════════════════════════════════════════
  //  SD LOG STATUS  (bottom status row)
  // ══════════════════════════════════════════════════════════════
  dCard(4, y, SCR_W - 8, 16);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_TH_ACC, C_CARD);
  GFX->setTextSize(1);
  GFX->drawString("AHT20", 8, y + 8);

  // Logging status
  bool recOn = sdLogging;
  GFX->setTextDatum(MR_DATUM);
  if (recOn && sdOK) {
    bool blink = ((millis() / 400) % 2 == 0);
    GFX->setTextColor(blink ? C_RED : 0x4000, C_CARD);
    GFX->drawString("LOG:ON", SCR_W - 8, y + 8);
    GFX->fillCircle(SCR_W - 46, y + 8, 3, blink ? C_RED : 0x4000);
  } else {
    GFX->setTextColor(C_DIM, C_CARD);
    GFX->drawString("LOG:OFF", SCR_W - 8, y + 8);
  }

  // Sensor update time
  if (TH.valid) {
    uint32_t age = (millis() - TH.lastMs) / 1000;
    char ageBuf[12];
    snprintf(ageBuf, sizeof(ageBuf), "%lus ago", (unsigned long)age);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_DARKER, C_CARD);
    GFX->drawString(ageBuf, SCR_W / 2, y + 8);
  }
}

// ════════════════════════════════════════════════════════════════
//  AUDIO PAGE FUNCTIONS
// ════════════════════════════════════════════════════════════════

// ════════════════════════════════════════════════════════════════
//  AUDIO PAGE — INMP441 Professional Recorder
// ════════════════════════════════════════════════════════════════

void drawAudioHear() {
  GFX->fillRect(0, 0, SCR_W, BODY_H, C_BG);

  // ── Top title bar ─────────────────────────────────────────────
  GFX->fillRoundRect(2, 2, SCR_W - 4, 18, 4, C_CARD2);
  GFX->drawRoundRect(2, 2, SCR_W - 4, 18, 4, C_BORDER);
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_AUDIO_ACC, C_CARD2);
  GFX->setTextSize(1);
  GFX->drawString("AUDIO RECORDER", SCR_W / 2, 11);

  // ── Main recording circle ─────────────────────────────────────
  int cy = 75;

  if (!audioRecording) {
    // Standby mode
    GFX->fillCircle(SCR_W / 2, cy, 40, C_CARD);
    GFX->drawCircle(SCR_W / 2, cy, 40, C_AUDIO_ACC);
    GFX->drawCircle(SCR_W / 2, cy, 41, C_BORDER);
    
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_AUDIO_ACC, C_CARD);
    GFX->setFreeFont(&digital_735pt7b);
    GFX->drawString("REC", SCR_W / 2, cy);
    GFX->setFreeFont(nullptr);
    
    GFX->setTextColor(C_DIM, C_BG);
    GFX->setTextSize(1);
    GFX->drawString("Long Press to START", SCR_W / 2, cy + 55);
  } else {
    // Recording active
    bool blink = ((millis() / 500) % 2 == 0);
    uint16_t recBg = blink ? C_RED : 0x4000;
    
    GFX->fillCircle(SCR_W / 2, cy, 40, recBg);
    GFX->drawCircle(SCR_W / 2, cy, 40, C_WHITE);
    
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_WHITE, recBg);
    GFX->setFreeFont(&digital_735pt7b);
    GFX->drawString("REC", SCR_W / 2, cy);
    GFX->setFreeFont(nullptr);
    
    // Elapsed time
    uint32_t elapsed = (millis() - audioRecStartMs) / 1000;
    char tbuf[16];
    snprintf(tbuf, sizeof(tbuf), "%02d:%02d", elapsed / 60, elapsed % 60);
    GFX->setTextColor(C_WHITE, C_BG);
    GFX->setTextSize(2);
    GFX->drawString(tbuf, SCR_W / 2, cy + 48);
    
    // File info
    char fbuf[24];
    if (audioFileBytes < 1024)
      snprintf(fbuf, sizeof(fbuf), "%lu B", (unsigned long)audioFileBytes);
    else if (audioFileBytes < 1048576)
      snprintf(fbuf, sizeof(fbuf), "%.1f KB", audioFileBytes / 1024.0f);
    else
      snprintf(fbuf, sizeof(fbuf), "%.2f MB", audioFileBytes / 1048576.0f);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->setTextSize(1);
    GFX->drawString(fbuf, SCR_W / 2, cy + 68);
  }

  // ── File name display ─────────────────────────────────────────
  int infoY = 155;
  GFX->fillRoundRect(4, infoY, SCR_W - 8, 30, 5, C_CARD);
  GFX->drawRoundRect(4, infoY, SCR_W - 8, 30, 5, C_BORDER);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->setTextSize(1);
  GFX->drawString("FILE:", 10, infoY + 10);
  
  if (audioRecording) {
    // Show current file name
    char* fname = strrchr(audioFilePath, '/');
    GFX->setTextColor(C_WHITE, C_CARD);
    GFX->drawString(fname ? fname + 1 : audioFilePath, 45, infoY + 10);
  } else {
    GFX->setTextColor(C_DIM, C_CARD);
    GFX->drawString("Not recording", 45, infoY + 10);
  }
  
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString("SD:", 10, infoY + 22);
  GFX->setTextColor(sdOK ? C_GREEN : C_RED, C_CARD);
  GFX->drawString(sdOK ? "Ready" : "No SD Card", 45, infoY + 22);

  // ── Audio waveform visualization ──────────────────────────────
  int barY = BODY_H - 35;
  int barH = 25;
  int barW = 4;
  int gap = 2;
  int totalBars = 32;
  int startX = (SCR_W - totalBars * (barW + gap)) / 2;
  
  // Background bar area
  GFX->fillRoundRect(2, barY - 2, SCR_W - 4, barH + 4, 4, C_CARD);
  
  for (int i = 0; i < totalBars; i++) {
    int idx = (audioVizIdx + i * (AUDIO_VIZ_BARS / totalBars)) % AUDIO_VIZ_BARS;
    int val = audioVizBuf[idx];
    int h = val / 120;
    if (h < 2) h = 2;
    if (h > barH) h = barH;
    uint16_t barColor = audioRecording ? C_AUDIO_ACC : C_DIM;
    GFX->fillRect(startX + i * (barW + gap), barY + barH - h, barW, h, barColor);
  }

  // ── Bottom hint ────────────────────────────────────────────────
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_DARKER, C_BG);
  GFX->setTextSize(1);
  if (audioRecording)
    GFX->drawString("Long Press = STOP & SAVE", SCR_W / 2, BODY_H - 4);
  else
    GFX->drawString("Long Press = START RECORDING", SCR_W / 2, BODY_H - 4);
}

void drawAudioSpeak() {
  GFX->fillRect(0, 0, SCR_W, BODY_H, C_BG);

  // ── Title bar ─────────────────────────────────────────────────
  GFX->fillRoundRect(2, 2, SCR_W - 4, 18, 4, C_CARD2);
  GFX->drawRoundRect(2, 2, SCR_W - 4, 18, 4, C_BORDER);
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_AUDIO_ACC, C_CARD2);
  GFX->setTextSize(1);
  GFX->drawString("SAVED RECORDINGS", SCR_W / 2, 11);

  // ── List saved files from SD card ────────────────────────────
  if (!sdOK) {
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_RED, C_BG);
    GFX->setTextSize(1);
    GFX->drawString("No SD Card!", SCR_W / 2, BODY_H / 2);
    return;
  }

  // Open /VOICE directory
  File dir = SD.open("/VOICE");
  if (!dir || !dir.isDirectory()) {
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->setTextSize(1);
    GFX->drawString("No recordings found", SCR_W / 2, BODY_H / 2);
    GFX->drawString("Long press REC to create", SCR_W / 2, BODY_H / 2 + 16);
    if (dir) dir.close();
    return;
  }

  // Count WAV files
  int fileCount = 0;
  File entry = dir.openNextFile();
  while (entry) {
    if (!entry.isDirectory()) {
      char* ext = strrchr(entry.name(), '.');
      if (ext && strcasecmp(ext, ".wav") == 0) fileCount++;
    }
    entry.close();
    entry = dir.openNextFile();
  }
  dir.rewindDirectory();

  if (fileCount == 0) {
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->setTextSize(1);
    GFX->drawString("No recordings yet", SCR_W / 2, BODY_H / 2);
    GFX->drawString("Long press REC to start", SCR_W / 2, BODY_H / 2 + 16);
    dir.close();
    return;
  }

  GFX->setTextColor(C_DIM, C_BG);
  GFX->setTextSize(1);
  GFX->setTextDatum(ML_DATUM);
  GFX->drawString("Files:", 8, 26);

  // Show list (max 8 visible)
  int listY = 38;
  int count = 0;
  dir.rewindDirectory();
  entry = dir.openNextFile();
  
  while (entry && count < 8) {
    if (!entry.isDirectory()) {
      char* ext = strrchr(entry.name(), '.');
      if (ext && strcasecmp(ext, ".wav") == 0) {
        // File card
        GFX->fillRoundRect(4, listY, SCR_W - 8, 22, 4, C_CARD);
        GFX->drawRoundRect(4, listY, SCR_W - 8, 22, 4, C_BORDER);
        
        GFX->setTextDatum(ML_DATUM);
        GFX->setTextColor(C_WHITE, C_CARD);
        GFX->drawString(entry.name(), 10, listY + 12);
        
        // File size
        char sizeBuf[12];
        uint32_t fsize = entry.size();
        if (fsize < 1024)
          snprintf(sizeBuf, sizeof(sizeBuf), "%luB", (unsigned long)fsize);
        else if (fsize < 1048576)
          snprintf(sizeBuf, sizeof(sizeBuf), "%luKB", (unsigned long)(fsize / 1024));
        else
          snprintf(sizeBuf, sizeof(sizeBuf), "%.1fMB", fsize / 1048576.0f);
        
        GFX->setTextDatum(MR_DATUM);
        GFX->setTextColor(C_DIM, C_CARD);
        GFX->drawString(sizeBuf, SCR_W - 8, listY + 12);
        
        listY += 24;
        count++;
      }
    }
    entry.close();
    entry = dir.openNextFile();
  }
  dir.close();

  // Show remaining count
  if (fileCount > 8) {
    char rem[20];
    snprintf(rem, sizeof(rem), "+%d more files", fileCount - 8);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->setTextSize(1);
    GFX->drawString(rem, SCR_W / 2, listY + 4);
  }
}
// ════════════════════════════════════════════════════════════════
//  AUDIO PAGE 2 — LISTEN (MAX98357A Playback)
// ════════════════════════════════════════════════════════════════
void drawAudioListen() {
  GFX->fillRect(0, 0, SCR_W, BODY_H, C_BG);

  // ── Title bar ─────────────────────────────────────────────────
  GFX->fillRoundRect(2, 2, SCR_W - 4, 18, 4, C_CARD2);
  GFX->drawRoundRect(2, 2, SCR_W - 4, 18, 4, C_BORDER);
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_AUDIO_ACC, C_CARD2);
  GFX->setTextSize(1);
  GFX->drawString("LISTEN", SCR_W / 2, 11);

  if (!sdOK) {
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_RED, C_BG);
    GFX->setTextSize(1);
    GFX->drawString("No SD Card!", SCR_W / 2, BODY_H / 2);
    return;
  }

  if (audioListenTotal == 0) {
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->setTextSize(1);
    GFX->drawString("No recordings found", SCR_W / 2, BODY_H / 2);
    GFX->drawString("Go to REC to record first", SCR_W / 2, BODY_H / 2 + 16);
    return;
  }

  // ── File list (max 6 visible, centred on selection) ───────────
  const int VISIBLE = 6;
  const int itemH   = 26;
  int listY         = 26;

  // Window start index
  int winStart = (int)audioListenSel - VISIBLE / 2;
  if (winStart < 0) winStart = 0;
  if (winStart + VISIBLE > (int)audioListenTotal)
    winStart = (int)audioListenTotal - VISIBLE;
  if (winStart < 0) winStart = 0;

  for (int i = winStart; i < winStart + VISIBLE && i < (int)audioListenTotal; i++) {
    bool   sel     = (i == (int)audioListenSel);
    bool   playing = (audioPlaying && i == (int)audioListenSel);
    uint16_t bg    = sel    ? C_CARD2   : C_CARD;
    uint16_t border= sel    ? C_AUDIO_ACC : C_BORDER;
    uint16_t fg    = sel    ? C_WHITE   : C_DIM;

    GFX->fillRoundRect(4, listY, SCR_W - 8, itemH - 2, 4, bg);
    GFX->drawRoundRect(4, listY, SCR_W - 8, itemH - 2, 4, border);

    // ── Play indicator icon ──────────────────────────────────
    if (playing) {
      // Animated blinking play arrow
      bool blink = ((millis() / 400) % 2 == 0);
      uint16_t ic = blink ? C_GREEN : C_AUDIO_ACC;
      GFX->fillTriangle(10, listY + 4, 10, listY + itemH - 6,
                        20, listY + itemH / 2 - 1, ic);
    } else if (sel) {
      // Static selection marker
      GFX->fillCircle(13, listY + itemH / 2 - 1, 4, C_AUDIO_ACC);
    }

    // ── File name (strip /VOICE/ prefix) ──────────────────────
    const char* nm = strrchr(audioListenFiles[i], '/');
    nm = nm ? nm + 1 : audioListenFiles[i];
    GFX->setTextDatum(ML_DATUM);
    GFX->setTextColor(fg, bg);
    GFX->setTextSize(1);
    GFX->drawString(nm, 26, listY + itemH / 2 - 1);

    // ── Playback progress bar (selected & playing) ────────────
    if (playing && audioPlayDurationMs > 0) {
      uint32_t elapsed  = millis() - audioPlayStartMs;
      float    progress = constrain((float)elapsed / audioPlayDurationMs, 0.0f, 1.0f);
      int      barX     = 26;
      int      barW     = SCR_W - 34;
      // Time string right-aligned
      char tbuf[12];
      uint32_t remSec = (audioPlayDurationMs - elapsed) / 1000;
      snprintf(tbuf, sizeof(tbuf), "-%02lu:%02lu",
               (unsigned long)(remSec / 60), (unsigned long)(remSec % 60));
      GFX->setTextDatum(MR_DATUM);
      GFX->setTextColor(C_DIM, bg);
      GFX->drawString(tbuf, SCR_W - 6, listY + itemH / 2 - 1);
    }

    listY += itemH;
  }

  // ── Scroll indicator ──────────────────────────────────────────
  if (audioListenTotal > VISIBLE) {
    int trackH   = VISIBLE * itemH;
    int thumbH   = max(8, trackH / (int)audioListenTotal);
    int thumbY   = 26 + (int)audioListenSel * (trackH - thumbH) / (int)(audioListenTotal - 1);
    GFX->fillRoundRect(SCR_W - 4, 26, 3, trackH, 1, C_DARKER);
    GFX->fillRoundRect(SCR_W - 4, thumbY, 3, thumbH, 1, C_AUDIO_ACC);
  }

  // ── Status bar ────────────────────────────────────────────────
  int statusY = 26 + VISIBLE * itemH + 4;
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_DIM, C_BG);
  GFX->setTextSize(1);

  char cntBuf[24];
  snprintf(cntBuf, sizeof(cntBuf), "%d/%d files", audioListenSel + 1, audioListenTotal);
  GFX->drawString(cntBuf, SCR_W / 2, statusY + 6);

  // ── Button hint ───────────────────────────────────────────────
  GFX->setTextColor(C_DARKER, C_BG);
  if (audioPlaying)
    GFX->drawString("SEL = Stop  PREV/NEXT = scroll", SCR_W / 2, BODY_H - 4);
  else
    GFX->drawString("SEL = Play  PREV/NEXT = scroll", SCR_W / 2, BODY_H - 4);
}

// ════════════════════════════════════════════════════════════════
//  OTG PAGE DISPATCHER
// ════════════════════════════════════════════════════════════════
void drawOTGPage() {
  switch (otgPage) {
    case OTG_STORAGE:
      drawOTGStoragePage();
      break;
    case OTG_FILES:
      drawOTGFileBrowser();
      break;
  }
}

// ════════════════════════════════════════════════════════════════
//  OTG STORAGE PAGE — Shows local SD + internal flash stats
// ════════════════════════════════════════════════════════════════
void drawOTGStoragePage() {
  const uint16_t ACC = C_OTG_ACC;
  int y = 2;

  dTitle("LOCAL STORAGE", y, ACC);

  // ── SD Card Section ───────────────────────────────────────────
  GFX->fillRoundRect(4, y, SCR_W - 8, 14, 3, 0x0820);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(ACC, 0x0820);
  GFX->setTextSize(1);
  GFX->drawString("SD CARD", 10, y + 7);
  y += 18;

  if (sdOK) {
    uint64_t totalBytes = SD.totalBytes();
    uint64_t usedBytes  = SD.usedBytes();
    uint64_t freeBytes  = totalBytes - usedBytes;
    float totalMB = totalBytes / 1048576.0f;
    float usedMB  = usedBytes  / 1048576.0f;
    float freeMB  = freeBytes  / 1048576.0f;
    float pct     = totalBytes > 0 ? (float)usedBytes / totalBytes : 0.0f;
    char buf[32];

    sprintf(buf, totalMB >= 1000 ? "%.1f GB" : "%.0f MB",
            totalMB >= 1000 ? totalMB / 1024.0f : totalMB);
    dRow(4, y, SCR_W - 8, 20, "Total", buf, C_WHITE);

    sprintf(buf, usedMB >= 1000 ? "%.1f GB" : "%.0f MB",
            usedMB >= 1000 ? usedMB / 1024.0f : usedMB);
    dRow(4, y, SCR_W - 8, 20, "Used", buf,
         pct > 0.85f ? C_RED : pct > 0.6f ? C_YELLOW : C_GREEN);

    sprintf(buf, freeMB >= 1000 ? "%.1f GB" : "%.0f MB",
            freeMB >= 1000 ? freeMB / 1024.0f : freeMB);
    dRow(4, y, SCR_W - 8, 20, "Free", buf, ACC);

    GFX->setTextDatum(ML_DATUM);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->setTextSize(1);
    GFX->drawString("Usage", 6, y + 6);
    dHBar(4, y + 12, SCR_W - 8, 10, pct,
          pct > 0.85f ? C_RED : pct > 0.6f ? C_YELLOW : C_GREEN, C_CARD2);
    char pp[8]; sprintf(pp, "%.0f%%", pct * 100);
    GFX->setTextDatum(MR_DATUM);
    GFX->setTextColor(C_WHITE, C_BG);
    GFX->drawString(pp, SCR_W - 6, y + 6);
    y += 28;

  } else {
    dCard(4, y, SCR_W - 8, 32);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_RED, C_CARD);
    GFX->setTextSize(1);
    GFX->drawString("No SD Card", SCR_W / 2, y + 16);
    y += 36;
  }

  y += 4;

  // ── Internal Flash Section ────────────────────────────────────
  GFX->fillRoundRect(4, y, SCR_W - 8, 14, 3, 0x0820);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(ACC, 0x0820);
  GFX->setTextSize(1);
  GFX->drawString("INTERNAL FLASH", 10, y + 7);
  y += 18;

  uint32_t chipSize   = ESP.getFlashChipSize();
  uint32_t sketchSize = ESP.getSketchSize();
  uint32_t freeSketch = ESP.getFreeSketchSpace();
  char buf2[32];

  sprintf(buf2, "%.0f MB", chipSize / 1048576.0f);
  dRow(4, y, SCR_W - 8, 20, "Flash", buf2, C_WHITE);

  sprintf(buf2, "%lu KB", sketchSize / 1024);
  dRow(4, y, SCR_W - 8, 20, "Sketch", buf2, ACC);

  sprintf(buf2, "%lu KB", freeSketch / 1024);
  dRow(4, y, SCR_W - 8, 20, "Free OTA", buf2, C_GREEN);

  sprintf(buf2, "%lu KB", ESP.getFreeHeap() / 1024);
  dRow(4, y, SCR_W - 8, 20, "Free Heap", buf2,
       ESP.getFreeHeap() < 30000 ? C_RED : C_YELLOW);
}

// ════════════════════════════════════════════════════════════════
//  OTG FILE BROWSER — Browse USB OTG device / memory card files
// ════════════════════════════════════════════════════════════════
void drawOTGFileBrowser() {
  const uint16_t ACC = C_OTG_ACC;
  int y = 2;

  dTitle("USB FILES", y, ACC);

  if (!usbConnected) {
    dCard(4, y, SCR_W - 8, 40);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_RED, C_CARD);
    GFX->setTextSize(1);
    GFX->drawString("USB device", SCR_W / 2, y + 12);
    GFX->drawString("not connected", SCR_W / 2, y + 24);
    return;
  }

  // ── Path bar ───────────────────────────────────────────────────
  GFX->fillRoundRect(4, y, SCR_W - 8, 14, 3, 0x0820);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(ACC, 0x0820);
  GFX->setTextSize(1);
  GFX->drawString(usbCurrentPath, 10, y + 7);
  y += 18;

  // ── File list ──────────────────────────────────────────────────
  if (usbFileCnt == 0) {
    dCard(4, y, SCR_W - 8, 32);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_DIM, C_CARD);
    GFX->setTextSize(1);
    GFX->drawString("Empty folder", SCR_W / 2, y + 16);
    return;
  }

  int itemY = y;
  for (uint8_t i = 0; i < usbFileCnt && itemY < BODY_Y + BODY_H - 20; i++) {
    bool sel = (i == usbFileIdx);
    uint16_t bg = sel ? ACC : C_CARD;
    uint16_t bd = sel ? C_WHITE : ACC;
    int itemH = 22;

    GFX->fillRoundRect(4, itemY, SCR_W - 8, itemH, 3, bg);
    GFX->drawRoundRect(4, itemY, SCR_W - 8, itemH, 3, bd);

    GFX->setTextDatum(ML_DATUM);
    GFX->setTextColor(sel ? C_BG : C_WHITE, bg);
    GFX->setTextSize(1);
    
    char label[48] = {0};
    snprintf(label, 47, "%s%s",
             usbFiles[i].isDir ? "[D] " : "    ",
             usbFiles[i].name);
    GFX->drawString(label, 12, itemY + 11);

    if (!usbFiles[i].isDir) {
      char sizeBuf[16];
      float szMB = usbFiles[i].size / 1048576.0f;
      snprintf(sizeBuf, 15, szMB > 1.0f ? "%.1fM" : "%.0fK",
               szMB > 1.0f ? szMB : usbFiles[i].size / 1024.0f);
      GFX->setTextDatum(MR_DATUM);
      GFX->setTextColor(sel ? C_BG : C_DIM, bg);
      GFX->drawString(sizeBuf, SCR_W - 12, itemY + 11);
    }

    itemY += itemH + 2;
  }

  // ── Bottom hint ───────────────────────────────────────────────
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_DIM, C_BG);
  GFX->setTextSize(1);
  if (usbFileCnt > 0) {
    char hint[48];
    snprintf(hint, 47, "File %d of %d", usbFileIdx + 1, usbFileCnt);
    GFX->drawString(hint, SCR_W / 2, BODY_Y + BODY_H - 6);
  }
}
