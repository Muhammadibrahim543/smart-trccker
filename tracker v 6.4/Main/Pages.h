// ── Audio pages ────────────────────────────────────────────────
void drawAudioHear();
void drawAudioSpeak();
void drawAudioListen();
void drawMLXBody();        // MLX_MAIN — object + ambient temperature

// ── OTG Storage page ─────────────────────────────────────────────
void drawOTGPage();              // OTG dispatcher
void drawOTGStoragePage();       // Local storage stats
void drawOTGFileBrowser();       // USB file browser
// drawBLEStream() and drawBLEMouse() are defined in BLE_Stream.h / BLE_Mouse.h

// ── ESP-NOW File Transfer pages ──────────────────────────────────
void drawENWPage();          // ENW dispatcher
void drawENWBrowser();       // File browser — browse SD, select file
void drawENWSend();          // Send progress + status
#ifndef PAGES_H
#define PAGES_H

// ════════════════════════════════════════════════════════════════
//  PAGES.H — GPS + IMU + HEALTH TRACKER v4.1
//  Declarations for the header, footer, body dispatcher, and all
//  individual page drawing functions.
//
//  Header / Footer write directly to tft.
//  All body pages write via GFX-> (sprite or tft depending on
//  whether PSRAM sprite was successfully created).
// ════════════════════════════════════════════════════════════════

#include "GlobalDefs.h"

// ── Persistent chrome ────────────────────────────────────────────
void drawHeader();
void drawFooter();

// ── Body dispatcher ──────────────────────────────────────────────
void drawBody();

// ── GPS pages ────────────────────────────────────────────────────
void drawDashboard();      // GPS_DASH  — speed, compass, mini stats
void drawLocationPage();   // GPS_LOC   — lat/lon/alt/HDOP/time/date
void drawStatsPage();      // GPS_STATS — trip distance, timing, bars
void drawSignalPage();     // GPS_SIG   — satellite count + HDOP

// ── IMU pages ────────────────────────────────────────────────────
void drawIMURaw();         // IMU_RAW  — accel + gyro XYZ bar charts
void drawIMUStep();        // IMU_STEP — pedometer + cadence + arc
void drawIMUOri();         // IMU_ORI  — pitch / roll + bubble level

// ── Health pages ─────────────────────────────────────────────────
void drawHRPage();         // HLT_HR   — BPM, waveform, zone bar
void drawSpO2Page();       // HLT_SPO2 — blood-oxygen arc + status

// ── SD Log Viewer pages ──────────────────────────────────────────
void drawSDGPSLog();        // SD_GPS_PAGE — GPS log entries
void drawSDHRLog();         // SD_HR_PAGE  — Heart-rate log entries
void drawSDPedLog();        // SD_PED_PAGE — Pedometer log entries
void drawSDControlPage();


// ── Compass pages ─────────────────────────────────────────────────
    void drawCompassPage();    // CMP_GRAPHIC — graphical compass dial
    void drawCompassRaw();     // CMP_RAW     — raw XYZ readout

void drawBMPTemp();
void drawBMPPress();
void drawBMPAlt();

// ── AHT20 Temperature & Humidity page ────────────────────────────
void drawTHPage();         // TH_MAIN — combined temp+humidity view

// ── MLX90614 Thermal Sensor page ────────────────────────────────
void drawMLXBody();        // MLX_MAIN — object + ambient temperature

// ── USB Microphone page ──────────────────────────────────────────
void drawUSBMicPage();     // USB_MIC — USB audio streaming status

    #endif // PAGES_H

