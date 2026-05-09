// ════════════════════════════════════════════════════════════════
//  GLOBALS.CPP — GPS + IMU + HEALTH TRACKER v4.1
//  Defines (instantiates) every object/variable that is declared
//  extern in GlobalDefs.h.  No other .cpp should define these.
// ════════════════════════════════════════════════════════════════

#include "GlobalDefs.h"

// ── TFT / Sprite objects ─────────────────────────────────────────
TFT_eSPI    tft = TFT_eSPI();
TFT_eSprite spr = TFT_eSprite(&tft);
TFT_eSprite sprNext = TFT_eSprite(&tft);
TFT_eSPI*   GFX = &tft;

bool        sprOK = false;
bool        sprNextOK = false;

// ── Animation system ────────────────────────────────────────────
uint8_t  animState   = ANIM_NONE;
int16_t  animOffset  = 0;
uint32_t animStartMs = 0;

// ── GPS objects ──────────────────────────────────────────────────
TinyGPSPlus    gps;
HardwareSerial GPSSerial(1);

// ── Sensor data structs ──────────────────────────────────────────
GPSData    G;
TripStats  trip;
IMUData    I;
HealthData H;
BattData   batt;

// ── Application state ────────────────────────────────────────────
uint8_t  appMode = MODE_GPS;
uint8_t  gpsPage = GPS_DASH;
uint8_t  imuPage = IMU_RAW;
uint8_t  hltPage = HLT_HR;

// ── Frame timing ─────────────────────────────────────────────────
uint32_t tDraw = 0;
uint32_t tIMU  = 0;
uint32_t tMAX  = 0;
uint32_t tCompass = 0;
uint32_t tBMP = 0;


// ── Dirty-flag state ────────────────────────────────────────────
HdrState hdrPrev;
HdrState ftrPrev;
bool     hdrDirty = true;
bool     ftrDirty = true;

// ── SD Logger ─────────────────────────────────────────────────────
bool     sdOK          = false;
uint8_t  sdPage        = SD_GPS_PAGE;
uint32_t tSDLog        = 0;
uint8_t  cmpPage       = 0;
uint8_t  bmpPage       = BMP_TEMP;
BMP280Data B;
bool     sdLogging     = false;
uint32_t sdLoggedBytes = 0;
uint16_t sdSessionNum  = 0;
char     sdSessionPath[32] = {0};

SDEntry  gpsRing[SD_RING_SIZE] = {};
SDEntry  hrRing[SD_RING_SIZE]  = {};
SDEntry  pedRing[SD_RING_SIZE] = {};
uint8_t  gpsRingHead = 0, hrRingHead = 0, pedRingHead = 0;
uint8_t  gpsRingCnt  = 0, hrRingCnt  = 0, pedRingCnt  = 0;

// ── MLX90614 Thermal Sensor ──────────────────────────────────────
uint8_t  mlxPage = MLX_MAIN;
uint32_t tMLX = 0;

// ── INMP441 Audio Recorder ───────────────────────────────────────
bool     audioRecording   = false;
uint32_t audioRecStartMs  = 0;
char     audioFilePath[48]= "";
uint32_t audioFileBytes   = 0;
uint16_t audioRecNum      = 1;
uint8_t  audioPage        = AUDIO_PAGE_HEAR;

int16_t  audioVizBuf[AUDIO_VIZ_BARS] = {0};
uint8_t  audioVizIdx = 0;

// ── MAX98357A Playback state ──────────────────────────────────────
// (defined in Audio.cpp — declared extern in GlobalDefs.h)

// ── OTG USB File Browser ──────────────────────────────────────────
uint8_t  otgPage      = OTG_STORAGE;
USBFile  usbFiles[32] = {};
uint8_t  usbFileCnt   = 0;
uint8_t  usbFileIdx   = 0;
char     usbCurrentPath[128] = "/";
bool     usbConnected = false;



// BLE state is owned by BLE_Stream.h and BLE_Mouse.h
// bleStreamActive, bleStreamReady, bleMouseActive, bleMouseReady
// bleMouseSensitivity are defined in those headers.

// ── ESP-NOW File Transfer ─────────────────────────────────────────
// (defined in ESPNow_Transfer.cpp — declared extern in GlobalDefs.h)
