#ifndef SDCARD_H
#define SDCARD_H

// ════════════════════════════════════════════════════════════════
//  SDCARD.H — GPS + IMU + HEALTH TRACKER v4.1  [SD ADD-ON]
//  SD card logging for GPS, Heart-Rate, and Pedometer data.
//  Session-based folder management.
// ════════════════════════════════════════════════════════════════

#include "GlobalDefs.h"
#include <SPI.h>
#include <SD.h>

// ── Public API ───────────────────────────────────────────────────

// Initialize SD card
bool sdInit();

// Start a new logging session
void sdStartSession();

// Stop current logging session
void sdStopSession();

// Called every loop() — writes data to CSV files
void sdLogAll();

// Safely eject SD card
void sdSafeEject();

// Extern declarations
extern bool     sdLogging;
extern uint32_t sdLoggedBytes;
extern uint16_t sdSessionNum;
extern char     sdSessionPath[32];

#endif  // SDCARD_H
