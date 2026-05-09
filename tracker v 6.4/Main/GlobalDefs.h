#ifndef GLOBALDEFS_H
#define GLOBALDEFS_H

// ════════════════════════════════════════════════════════════════
//  GLOBAL DEFINITIONS — GPS + IMU + HEALTH TRACKER v4.1
//  All #includes, pin defines, constants, colors, mode IDs,
//  struct definitions, and extern declarations live here.
// ════════════════════════════════════════════════════════════════

#include <TFT_eSPI.h>
#include <TinyGPS++.h>
#include <HardwareSerial.h>
#include <Wire.h>
#include <math.h>
#include <SPI.h>
#include <SD.h>

// ════════════════════════════════════════════════════════════════
//  USER CONFIGURATION
// ════════════════════════════════════════════════════════════════
#define GPS_RX_PIN   17
#define GPS_TX_PIN   18
#define GPS_BAUD     9600

// GPS 10Hz update rate PMTK command
#define GPS_PMTK_10HZ "$PMTK314,0,10,0,10,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0*2C\r\n"

// BUS 0 - Fast sensors (400kHz)
#define I2C0_SDA      8
#define I2C0_SCL      9
#define I2C0_SPEED    400000

// BUS 1 - MLX90614 only (100kHz)
#define I2C1_SDA      48   // New pin for MLX
#define I2C1_SCL      47     // New pin for MLX
#define I2C1_SPEED    100000

#define BTN_PREV     45    // Button: Previous / Navigate Left
#define BTN_NEXT     1     // Button: Next / Navigate Right
#define BTN_SEL      4     // Button: Select / Confirm (short + long press)

#define BATT_PIN     7     // ADC — battery voltage divider midpoint
#define BATT_RATIO   2.0f  // Divider ratio: (R1+R2)/R2  e.g. 100K+100K = 2.0
#define BATT_FULL    4.20f // LiPo full voltage
#define BATT_EMPTY   3.00f // LiPo cutoff voltage

#define IMU_ADDR     0x68  // BMI160: SDO->GND=0x68, SDO->3V3=0x69
#define MAX_ADDR     0x57  // MAX30100: fixed address
#define MLX_ADDR     0x5A  // MLX90614: default address

#define FINGER_THR   3000  // IR threshold for finger detection
#define TZ_OFFSET    6     // UTC+6 Bangladesh
#define STEP_GOAL    10000
// ════════════════════════════════════════════════════════════════
//  SD CARD MODULE  (VSPI bus — independent of TFT HSPI)
// ════════════════════════════════════════════════════════════════
#define SD_CS_PIN       15
#define SD_MOSI_PIN     16
#define SD_MISO_PIN     38
#define SD_CLK_PIN      21
#define SD_LOG_INTERVAL 1000 // ms
#define SD_RING_SIZE    12
// ════════════════════════════════════════════════════════════════
//  BMI160 REGISTERS
// ════════════════════════════════════════════════════════════════
#define BMI_CHIP_ID   0x00
#define BMI_GYR_DATA  0x0C
#define BMI_ACC_DATA  0x12
#define BMI_STEP_CNT  0x78
#define BMI_STEP_C0   0x7A
#define BMI_STEP_C1   0x7B
#define BMI_CMD       0x7E
#define BMI_ACC_CONF  0x40
#define BMI_ACC_RANGE 0x41
#define BMI_GYR_CONF  0x42
#define BMI_GYR_RANGE 0x43
#define ACCEL_SENS    8192.0f
#define GYRO_SENS     65.5f

// ════════════════════════════════════════════════════════════════
//  MAX30100 REGISTERS
// ════════════════════════════════════════════════════════════════
#define MAX_INT_EN    0x01
#define MAX_FIFO_WR   0x02
#define MAX_FIFO_OVF  0x03
#define MAX_FIFO_RD   0x04
#define MAX_FIFO_DATA 0x05
#define MAX_MODE_CFG  0x06
#define MAX_SPO2_CFG  0x07
#define MAX_LED_CFG   0x09
#define MAX_PART_ID   0xFF

// ════════════════════════════════════════════════════════════════
//  DISPLAY LAYOUT
// ════════════════════════════════════════════════════════════════
#define SCR_W   240
#define SCR_H   280
#define HDR_H   28
#define FTR_H   22
#define BODY_Y  (HDR_H + 2)
#define BODY_H  (SCR_H - HDR_H - FTR_H - 4)

// ════════════════════════════════════════════════════════════════
//  COLOR PALETTE
// ════════════════════════════════════════════════════════════════
#define C_BG      0x0841
#define C_CARD    0x10A3
#define C_CARD2   0x0C82
#define C_BORDER  0x2965
#define C_WHITE   0xFFFF
#define C_DIM     0x7BCF
#define C_DARKER  0x4208

#define C_BMP_ACC  0x00FF
#define C_BMP_HDR  0x0011
#define C_GREEN   0x07E0
#define C_YELLOW  0xFFE0
#define C_RED     0xF800
#define C_ORANGE  0xFD20
#define C_BLUE    0x001F
#define MODE_BMP    5
#define C_GPS_ACC 0x07FF
#define C_GPS_HDR 0x0020


#define BMP_TEMP   0
#define BMP_PRESS  1
#define BMP_ALT    2
#define N_BMP      3
#define C_IMU_ACC 0xA81F
#define BMP280_ADDR  0x76
#define MAX_ADDR     0x57  // MAX30100: fixed address

#define C_HLT_ACC 0xF813
#define C_HLT_HDR 0x5000
#define C_HLT_PNK 0xF81F
#define C_SD_ACC   0xD37F
#define C_SD_HDR   0x300C
#define C_IMU_ACC  0xFF00
#define C_IMU_HDR  0x1100
#define C_GX       0x00FF
#define C_GY       0xFF00
#define C_GZ       0xFFFF
#define C_BMP_ACC  0x00FF
#define C_BMP_HDR  0x0011

#define C_AX  0xF800
#define C_AY  0x07E0
#define C_AZ  0x001F

struct BMP280Data {
  float    temp = 0;      // Temperature in °C
  uint32_t press = 0;     // Pressure in Pa
  float    alt = 0;       // Altitude in meters
  bool     ok = false;
};
extern uint8_t  cmpPage;
extern uint8_t  bmpPage;
extern BMP280Data B;
#define C_GY  0xFFE0
#define C_GZ  0xA81F

// MLX90614 colors
#define C_MLX_ACC   0xFE00   // Red
#define C_MLX_HDR   0x4000   // Dark red

// ════════════════════════════════════════════════════════════════
//  MODE & PAGE IDs
// ════════════════════════════════════════════════════════════════
#define MODE_GPS    0
#define MODE_IMU    1
#define MODE_HLT    2
#define MODE_SD     3
#define MODE_CMP    4
#define MODE_BMP    5
#define MODE_TH     6    // AHT20 Temp & Humidity
#define MODE_MLX    7    // MLX90614 Thermal sensor
#define MODE_AUDIO  8    // INMP441 Audio Recorder
#define MODE_OTG    9    // USB OTG / Storage viewer
#define MODE_BLE_STREAM  10   // BLE Port Forwarding / Sensor Stream
#define MODE_BLE_MOUSE   11   // BLE Air Mouse (HID)
#define MODE_ESPNOW      12   // ESP-NOW File Transfer
#define MODE_USB_MIC     13   // USB Microphone (INMP441 → UAC)
#define N_MODES          14   // Update from 13 to 14

// USB Mic accent colors
#define C_USBMIC_ACC    0x07FF   // Cyan
#define C_USBMIC_HDR    0x0410   // Dark cyan

// AHT20 accent colors
#define C_TH_ACC    0x04FF   // Teal-blue
#define C_TH_HDR    0x0240

// TH page IDs (single combined page)
#define TH_MAIN     0
#define N_TH        1

// MLX page IDs (single combined page)
#define MLX_MAIN    0
#define N_MLX       1


#define GPS_DASH  0
#define GPS_LOC   1
#define GPS_STATS 2
#define GPS_SIG   3
#define N_GPS     4

#define IMU_RAW   0
#define IMU_STEP  1
#define IMU_ORI   2
#define N_IMU     3

#define HLT_HR    0
#define HLT_SPO2  1
#define N_HLT     2

#define SD_GPS_PAGE  0
#define SD_HR_PAGE   1
#define SD_PED_PAGE  2
#define SD_CTRL_PAGE 3
#define N_SD         4

#define CMP_GRAPHIC  0
#define CMP_RAW      1
#define N_CMP        2

// ════════════════════════════════════════════════════════════════
//  NAVIGATION STATE  (Menu/Module/Clock navigation)
// ════════════════════════════════════════════════════════════════
#define NAV_CLOCK   0   // Clock screen
#define NAV_MENU    1   // Master menu
#define NAV_MODULE  2   // Module/sensor screen

// Map menu position (0-9) to appMode (MODE_GPS, MODE_IMU, etc.)
extern const uint8_t MENU_TO_MODE[14];

// ════════════════════════════════════════════════════════════════
//  DATA STRUCTS
// ════════════════════════════════════════════════════════════════
struct GPSData {
  bool     valid = false;
  double   lat = 0, lon = 0, alt = 0, spd = 0, crs = 0;
  uint8_t  sats = 0;
  uint32_t hdop = 9999;
  uint8_t  hr = 0, mn = 0, sc = 0, dy = 0, mo = 0;
  uint16_t yr = 0;
  bool     tV = false, dV = false;
};

struct TripStats {
  double   maxSpd = 0, dist = 0, lLat = 0, lLon = 0;
  uint32_t t0 = 0;
  bool     trk = false;
};

struct IMUData {
  int16_t  ax = 0, ay = 0, az = 0, gx = 0, gy = 0, gz = 0;
  float    axG = 0, ayG = 0, azG = 0;
  float    gxD = 0, gyD = 0, gzD = 0;
  float    totG = 1, pitch = 0, roll = 0;
  uint16_t steps = 0, stLast = 0;
  uint32_t cad = 0, cadMs = 0;
  bool     moving = false, ok = false;
};

struct HealthData {
  float    bpm = 0;
  uint8_t  spo2 = 0;
  bool     finger = false, ok = false;
  uint32_t beatMs = 0;
  bool     flash = false;
  float    wave[60] = {0};
  uint8_t  wIdx = 0;
  float    dcIR = 0, dcRed = 0;
  float    peakAmp = 100, lastAC = 0;
  bool     rising = false;
  uint32_t peakTs = 0, lastPkMs = 0;
  uint8_t  bpmBuf[4] = {0};
  uint8_t  bpmI = 0;
  float    acIRsum = 0, acRsum = 0, dcIRsum = 1, dcRsum = 1;
  int      spo2N = 0;
  bool     prevFinger = false;
};

struct SDEntry {
  uint8_t  hr, mn, sc;
  bool     hasTime;
  double   lat, lon, alt, spd;
  uint8_t  sats;
  float    bpm;
  uint8_t  spo2;
  uint16_t steps;
  uint32_t cad;
};

struct BattData {
  float    v = 0;
  uint8_t  pct = 100;
  uint32_t lastMs = 0;
};

struct HdrState {
  uint8_t  sats = 255; bool valid = 255;
  uint8_t  hr = 0, mn = 0, sc = 0;
  uint8_t  mode = 255; uint8_t page = 255;
  float    totG = 0;   float bpm = 0;
  uint8_t  bPct = 255;
};

// ════════════════════════════════════════════════════════════════
//  EXTERN DECLARATIONS
// ════════════════════════════════════════════════════════════════

// TFT / Sprite objects
extern TFT_eSPI      tft;
extern TFT_eSprite   spr;
extern TFT_eSprite   sprNext;
extern TFT_eSPI*     GFX;
extern bool          sprOK;
extern bool          sprNextOK;

// Animation system
#define ANIM_NONE     0
#define ANIM_SLIDE_L  1
#define ANIM_SLIDE_R  2
#define ANIM_MODE_OUT 3
#define ANIM_MODE_IN  4
#define ANIM_SLIDE_MS 180
#define ANIM_MODE_MS  220

extern uint8_t  animState;
extern int16_t  animOffset;
extern uint32_t animStartMs;

// GPS objects
extern TinyGPSPlus   gps;
extern HardwareSerial GPSSerial;

// Sensor data structs
extern GPSData    G;
extern TripStats  trip;
extern IMUData    I;
extern HealthData H;
extern BattData   batt;

// Application state
extern uint8_t  appMode;
extern uint8_t  gpsPage;
extern uint8_t  imuPage;
extern uint8_t  hltPage;

// Frame timing
extern uint32_t tDraw;
extern uint32_t tIMU;
extern uint32_t tMAX;
extern uint32_t tCompass;
extern uint32_t tBMP;

// Dirty-flag state
extern HdrState hdrPrev;
extern HdrState ftrPrev;
extern bool     hdrDirty;
extern bool     ftrDirty;

// SD Logger
extern bool     sdOK;
extern uint8_t  sdPage;
extern uint32_t tSDLog;
extern uint8_t  cmpPage;
extern bool     sdLogging;
extern uint32_t sdLoggedBytes;
extern uint16_t sdSessionNum;
extern char     sdSessionPath[32];

extern SDEntry  gpsRing[SD_RING_SIZE];
extern SDEntry  hrRing[SD_RING_SIZE];
extern SDEntry  pedRing[SD_RING_SIZE];
extern uint8_t  gpsRingHead, hrRingHead, pedRingHead;
extern uint8_t  gpsRingCnt,  hrRingCnt,  pedRingCnt;

// AHT20 Temp & Humidity
extern uint8_t  thPage;
extern uint32_t tAHT20;

// MLX90614 Thermal sensor
extern float    mlxObjTemp;
extern float    mlxAmbTemp;
extern uint32_t mlxReadTime;
extern uint8_t  mlxPage;
extern uint32_t tMLX;

// INMP441 Audio Recorder + MAX98357A Playback
#define AUDIO_VIZ_BARS   32
#define AUDIO_PAGE_HEAR  0
#define AUDIO_PAGE_SPEAK 1
#define AUDIO_PAGE_LISTEN 2
#define N_AUDIO_PG       3
#define C_AUDIO_ACC      0xF81F   // Magenta
#define C_AUDIO_HDR      0x4010   // Dark magenta

// MAX98357A I2S Amplifier pins
#define I2S_AMP_BCLK    2    // GPIO2  — Shared with INMP441 SCK (BCLK)
#define I2S_AMP_LRCLK   42   // GPIO42 — Shared with INMP441 WS (LRCK/WS)
#define I2S_AMP_DIN     39   // GPIO39 — Data In (DIN)
#define I2S_AMP_PORT    I2S_NUM_1

// OTG Storage viewer
#define C_OTG_ACC       0x07FF   // Cyan
#define C_OTG_HDR       0x0410   // Dark cyan
#define C_BLE_ACC       0x07FF   // Cyan
#define C_BLE_HDR       0x0020   // Dark blue
#define C_BLE_STREAM_ACC 0x07FF  // BLE Stream accent (cyan)
#define C_BLE_MOUSE_ACC  0xF81F  // BLE Mouse accent (magenta)

// ESP-NOW File Transfer
#define C_ENW_ACC        0x07E0   // Green
#define C_ENW_HDR        0x0200   // Dark green

// ESP-NOW page IDs
#define ENW_PAGE_BROWSE  0   // File browser / select file
#define ENW_PAGE_SEND    1   // Send progress / status
#define N_ENW_PG         2

// ESP-NOW transfer states
#define ENW_IDLE         0
#define ENW_SCANNING     1
#define ENW_SENDING      2
#define ENW_DONE         3
#define ENW_ERROR        4

// File browser for ESP-NOW
#define ENW_MAX_FILES    40
#define ENW_MAX_PATH     128

extern bool     bleStreamActive;   // true while BLE stream is advertising/connected
extern bool     bleStreamReady;    // true after bleStreamInit() called
extern bool     bleMouseActive;    // true while Air Mouse HID is running
extern bool     bleMouseReady;     // true after bleMouseInit() called
extern float    bleMouseSensitivity;

extern bool     audioRecording;
extern uint32_t audioRecStartMs;
extern char     audioFilePath[48];
extern uint32_t audioFileBytes;
extern uint16_t audioRecNum;
extern uint8_t  audioPage;
extern int16_t  audioVizBuf[AUDIO_VIZ_BARS];
extern uint8_t  audioVizIdx;

// Playback (MAX98357A) state
extern bool     audioPlaying;
extern uint8_t  audioListenSel;   // selected file index in LISTEN page
extern uint8_t  audioListenTotal; // total WAV files found
extern char     audioListenFiles[128][48]; // file paths
extern uint32_t audioPlayStartMs;
extern uint32_t audioPlayDurationMs;

// OTG USB File Browser
struct USBFile {
  char name[64];
  uint32_t size;
  bool isDir;
};

#define OTG_STORAGE     0        // Storage stats view
#define OTG_FILES       1        // USB file browser
#define N_OTG           2

extern uint8_t  otgPage;
extern USBFile  usbFiles[32];
extern uint8_t  usbFileCnt;
extern uint8_t  usbFileIdx;
extern char     usbCurrentPath[128];
extern bool     usbConnected;

// Navigation state variables
extern uint8_t  navState;    // Current navigation state (NAV_CLOCK, NAV_MENU, NAV_MODULE)
extern uint8_t  menuSel;     // Selected menu item (0-9)
extern bool     menuDirty;   // Flag to redraw menu

// ════════════════════════════════════════════════════════════════
//  ESP-NOW FILE TRANSFER
// ════════════════════════════════════════════════════════════════
struct ENWFile {
  char     name[64];
  uint32_t size;
  bool     isDir;
};

extern uint8_t  enwPage;            // ENW_PAGE_BROWSE or ENW_PAGE_SEND
extern uint8_t  enwState;           // ENW_IDLE / ENW_SCANNING / ENW_SENDING / ENW_DONE / ENW_ERROR
extern ENWFile  enwFiles[ENW_MAX_FILES];
extern uint8_t  enwFileCnt;
extern uint8_t  enwFileIdx;
extern char     enwCurrentPath[ENW_MAX_PATH];
extern uint32_t enwBytesSent;
extern uint32_t enwBytesTotal;
extern uint8_t  enwProgress;        // 0-100 percent
extern char     enwStatusMsg[48];   // Human-readable status line
extern bool     enwPeerFound;       // true when receiver MAC confirmed
extern uint8_t  enwReceiverMAC[6];  // MAC of receiver ESP-NOW peer

// USB Microphone (usb_audio.cpp)
extern bool usbMicActive;
extern bool usbMicInitDone;

#endif // GLOBALDEFS_H