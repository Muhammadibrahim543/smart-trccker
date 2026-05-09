// ════════════════════════════════════════════════════════════════
//  SDCARD.CPP — GPS + IMU + HEALTH TRACKER v4.1  [SD ADD-ON]
//  SD card logging + session management + in-RAM ring buffer
// ════════════════════════════════════════════════════════════════

#include "SDCard.h"
#include "BMP280.h"
#include "AHT20.h"

// ── Private: dedicated SPI instance for SD (VSPI / SPI2) ────────
static SPIClass sdSPI(VSPI);

// ── Private: ring-buffer write helper ────────────────────────────
static void pushEntry(SDEntry* ring, uint8_t& head, uint8_t& cnt,
                      const SDEntry& e) {
  ring[head] = e;
  head = (head + 1) % SD_RING_SIZE;
  if (cnt < SD_RING_SIZE) cnt++;
}

// ── Private: build a time-string ───────────────────────────────
static void fmtTS(char* buf, uint8_t h, uint8_t m, uint8_t s) {
  snprintf(buf, 10, "%02d:%02d:%02d", h, m, s);
}

// ── Private: find next available session number ────────────────
static uint16_t findNextSessionNum() {
  for (uint16_t i = 1; i <= 9999; i++) {
    char path[32];
    snprintf(path, sizeof(path), "/SESSIONS/SESSION_%03d", i);
    if (!SD.exists(path)) return i;
  }
  return 1;
}

// ════════════════════════════════════════════════════════════════
//  sdInit
// ════════════════════════════════════════════════════════════════
bool sdInit() {
  sdSPI.begin(SD_CLK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
  sdOK = SD.begin(SD_CS_PIN, sdSPI, 4000000UL);
  if (!sdOK) {
    Serial.println("[SD] Mount FAILED");
    return false;
  }
  Serial.printf("[SD] OK  type=%d  size=%.0f MB\n",
    (int)SD.cardType(), (float)SD.cardSize() / 1048576.0f);

  if (!SD.exists("/SESSIONS")) SD.mkdir("/SESSIONS");

  return true;
}

// ════════════════════════════════════════════════════════════════
//  sdStartSession
// ════════════════════════════════════════════════════════════════
void sdStartSession() {
  if (!sdOK) return;
  
  sdSessionNum = findNextSessionNum();
  snprintf(sdSessionPath, sizeof(sdSessionPath), "/SESSIONS/SESSION_%03d", sdSessionNum);
  
  if (!SD.exists(sdSessionPath)) {
    SD.mkdir(sdSessionPath);
  }
  
  struct {
    const char* subpath;
    const char* hdr;
  } files[] = {
    { "/GPS/gps_log.csv",          "time,lat,lon,alt_m,spd_kmh,sats"    },
    { "/HR/hr_log.csv",            "time,bpm,spo2_pct"                   },
    { "/PEDO/ped_log.csv",         "time,steps,cadence_spm"               },
    { "/BMP/bmp_log.csv",          "time,temp_c,press_pa,alt_m"          },
    { "/TEMP & HUMID/th_log.csv",  "time,temp_c,humidity_pct"            },
  };

  for (auto& f : files) {
    char fullpath[64];
    snprintf(fullpath, sizeof(fullpath), "%s%s", sdSessionPath, f.subpath);
    
    char dirpath[64];
    snprintf(dirpath, sizeof(dirpath), "%s/GPS", sdSessionPath);
    if (!SD.exists(dirpath)) SD.mkdir(dirpath);
    snprintf(dirpath, sizeof(dirpath), "%s/HR", sdSessionPath);
    if (!SD.exists(dirpath)) SD.mkdir(dirpath);
    snprintf(dirpath, sizeof(dirpath), "%s/PEDO", sdSessionPath);
    if (!SD.exists(dirpath)) SD.mkdir(dirpath);
    snprintf(dirpath, sizeof(dirpath), "%s/BMP", sdSessionPath);
    if (!SD.exists(dirpath)) SD.mkdir(dirpath);
    snprintf(dirpath, sizeof(dirpath), "%s/TEMP & HUMID", sdSessionPath);
    if (!SD.exists(dirpath)) SD.mkdir(dirpath);
    
    if (!SD.exists(fullpath)) {
      File fp = SD.open(fullpath, FILE_WRITE);
      if (fp) { fp.println(f.hdr); fp.flush(); fp.close(); }
    }
  }

  sdLoggedBytes = 0;
  Serial.printf("[SD] Session %03d started\n", sdSessionNum);
}

// ════════════════════════════════════════════════════════════════
//  sdLogAll
// ════════════════════════════════════════════════════════════════
void sdLogAll() {
  if (!sdLogging || sdSessionNum == 0) return;
  
  if (millis() - tSDLog < SD_LOG_INTERVAL) return;
  tSDLog = millis();

  uint8_t lh = G.tV ? (uint8_t)((G.hr + TZ_OFFSET) % 24) : 0;
  uint8_t lm = G.tV ? G.mn : 0;
  uint8_t ls = G.tV ? G.sc : 0;
  bool    ht = G.tV;
  char    ts[10]; fmtTS(ts, lh, lm, ls);

  // ── GPS ──────────────────────────────────────────────────────
  {
    SDEntry e = {};
    e.hr = lh; e.mn = lm; e.sc = ls; e.hasTime = ht;
    e.lat  = G.lat;  e.lon  = G.lon;
    e.alt  = G.alt;  e.spd  = G.spd;
    e.sats = G.sats;
    pushEntry(gpsRing, gpsRingHead, gpsRingCnt, e);

    if (sdOK) {
      char filepath[64];
      snprintf(filepath, sizeof(filepath), "%s/GPS/gps_log.csv", sdSessionPath);
      File f = SD.open(filepath, FILE_APPEND);
      if (f) {
        char buf[100];
        snprintf(buf, sizeof(buf), "%s,%.6f,%.6f,%.1f,%.2f,%d",
          ts, G.lat, G.lon, G.alt, G.spd * 1.852f, G.sats);
        f.println(buf);
        f.flush();
        f.close();
        sdLoggedBytes += strlen(buf) + 2;
      }
    }
  }

  // ── Heart-Rate / SpO2 ────────────────────────────────────────
  {
    SDEntry e = {};
    e.hr = lh; e.mn = lm; e.sc = ls; e.hasTime = ht;
    e.bpm  = H.bpm;
    e.spo2 = H.spo2;
    pushEntry(hrRing, hrRingHead, hrRingCnt, e);

    if (sdOK) {
      char filepath[64];
      snprintf(filepath, sizeof(filepath), "%s/HR/hr_log.csv", sdSessionPath);
      File f = SD.open(filepath, FILE_APPEND);
      if (f) {
        char buf[48];
        snprintf(buf, sizeof(buf), "%s,%.1f,%d", ts, H.bpm, H.spo2);
        f.println(buf);
        f.flush();
        f.close();
        sdLoggedBytes += strlen(buf) + 2;
      }
    }
  }

  // ── Pedometer ────────────────────────────────────────────
  {
    SDEntry e = {};
    e.hr = lh; e.mn = lm; e.sc = ls; e.hasTime = ht;
    e.steps = I.steps;
    e.cad   = I.cad;
    pushEntry(pedRing, pedRingHead, pedRingCnt, e);

    if (sdOK) {
      char filepath[64];
      snprintf(filepath, sizeof(filepath), "%s/PEDO/ped_log.csv", sdSessionPath);
      File f = SD.open(filepath, FILE_APPEND);
      if (f) {
        char buf[48];
        snprintf(buf, sizeof(buf), "%s,%d,%lu",
          ts, I.steps, (unsigned long)I.cad);
        f.println(buf);
        f.flush();
        f.close();
        sdLoggedBytes += strlen(buf) + 2;
      }
    }
  }

  // ── BMP280 (Temp, Pressure, Altitude) ────────────────
  {
    if (sdOK) {
      int32_t tempCx100 = bmp280ReadTemp();
      uint32_t pressPA = bmp280ReadPress();
      float altM = bmp280CalcAlt(1013.25f);
      
      char filepath[64];
      snprintf(filepath, sizeof(filepath), "%s/BMP/bmp_log.csv", sdSessionPath);
      File f = SD.open(filepath, FILE_APPEND);
      if (f) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%s,%.2f,%lu,%.2f",
          ts, tempCx100 / 100.0f, (unsigned long)pressPA, altM);
        f.println(buf);
        f.flush();
        f.close();
        sdLoggedBytes += strlen(buf) + 2;
      }
    }
  }

  // ── AHT20 Temperature & Humidity ─────────────────────
  {
    if (sdOK && TH.ok && TH.valid) {
      char filepath[80];
      snprintf(filepath, sizeof(filepath), "%s/TEMP & HUMID/th_log.csv", sdSessionPath);
      File f = SD.open(filepath, FILE_APPEND);
      if (f) {
        char buf[48];
        snprintf(buf, sizeof(buf), "%s,%.2f,%.2f",
          ts, TH.temp, TH.humidity);
        f.println(buf);
        f.flush();
        f.close();
        sdLoggedBytes += strlen(buf) + 2;
      }
    }
  }
}

// ════════════════════════════════════════════════════════════════
//  sdStopSession
// ════════════════════════════════════════════════════════════════
void sdStopSession() {
  if (sdSessionNum > 0) {
    Serial.printf("[SD] Session %03d stopped\n", sdSessionNum);
    sdSessionNum = 0;
    memset(sdSessionPath, 0, sizeof(sdSessionPath));
  }
}

// ════════════════════════════════════════════════════════════════
//  sdSafeEject
// ════════════════════════════════════════════════════════════════
void sdSafeEject() {
  if (!sdOK) return;
  
  if (sdLogging) {
    sdLogging = false;
    sdStopSession();
  }
  
  File f = SD.open("/sync.tmp", FILE_WRITE);
  if (f) { f.println("sync"); f.flush(); f.close(); }
  SD.remove("/sync.tmp");
  SD.end();
  sdOK = false;
  Serial.println("[SD] Safe eject done");
}