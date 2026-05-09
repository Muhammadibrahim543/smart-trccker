/*
 * ╔══════════════════════════════════════════════════════════════════════╗
 * ║  BLE_Stream.h — BLE Sensor Streaming (Port Forwarding Mode)          ║
 * ║  GPS + IMU + HEALTH TRACKER v5.7                                     ║
 * ║  Author: MD IBRAHIM                                                   ║
 * ║                                                                       ║
 * ║  Fully self-contained. Zero shared state with BLE_Mouse.h.           ║
 * ║  Call bleStreamInit() once on first activation.                      ║
 * ║  Call bleStreamTick() every loop() iteration.                        ║
 * ║  Call bleStreamStop() + BLEDevice::deinit(true) on exit.             ║
 * ╚══════════════════════════════════════════════════════════════════════╝
 *
 *  SERVICE UUID  : 12345678-1234-1234-1234-123456789abc
 *  CHARACTERISTIC: abcd1234-ab12-ab12-ab12-abcdef012345  (NOTIFY + READ)
 */

#ifndef BLE_STREAM_H
#define BLE_STREAM_H

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include "GlobalDefs.h"
#include "AHT20.h"
#include "MLX90614.h"
#include "Compass.h"

// ════════════════════════════════════════════════════════════════
//  CONFIGURATION
// ════════════════════════════════════════════════════════════════
#define BSTR_DEVICE_NAME  "MultiTracker_v4"
#define BSTR_SVC_UUID     "12345678-1234-1234-1234-123456789abc"
#define BSTR_CHAR_UUID    "abcd1234-ab12-ab12-ab12-abcdef012345"
#define BSTR_INTERVAL_MS  33     // 30 Hz
#define BSTR_JSON_BUF     1024

// ════════════════════════════════════════════════════════════════
//  GLOBAL STATE
// ════════════════════════════════════════════════════════════════
bool bleStreamActive = false;
bool bleStreamReady  = false;

static BLEServer*         _bsServer    = nullptr;
static BLECharacteristic* _bsChar      = nullptr;
static bool               _bsConnected = false;
static uint32_t           _bsLast      = 0;
static uint32_t           _bsPktCount  = 0;
static char               _bsClientAddr[20] = "";

// ════════════════════════════════════════════════════════════════
//  CONNECTION CALLBACKS
// ════════════════════════════════════════════════════════════════
class _BsConnCB : public BLEServerCallbacks {
  void onConnect(BLEServer* s) override {
    _bsConnected = true;
    _bsPktCount  = 0;
    strncpy(_bsClientAddr, "connected", sizeof(_bsClientAddr) - 1);
    Serial.println("[BLE-Stream] Client connected");
  }
  void onDisconnect(BLEServer* s) override {
    _bsConnected = false;
    _bsClientAddr[0] = '\0';
    Serial.println("[BLE-Stream] Client disconnected");
    if (bleStreamActive) BLEDevice::startAdvertising();
  }
};

// ════════════════════════════════════════════════════════════════
//  INIT
// ════════════════════════════════════════════════════════════════
void bleStreamInit() {
  if (bleStreamReady) return;
  Serial.printf("[BLE-Stream] Init, free heap: %lu\n", (unsigned long)ESP.getFreeHeap());

  BLEDevice::setMTU(517);
  BLEDevice::init(BSTR_DEVICE_NAME);

  _bsServer = BLEDevice::createServer();
  _bsServer->setCallbacks(new _BsConnCB());

  BLEService* svc = _bsServer->createService(BSTR_SVC_UUID);
  _bsChar = svc->createCharacteristic(
    BSTR_CHAR_UUID,
    BLECharacteristic::PROPERTY_NOTIFY | BLECharacteristic::PROPERTY_READ
  );
  _bsChar->addDescriptor(new BLE2902());
  svc->start();

  BLEAdvertising* adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(BSTR_SVC_UUID);
  adv->setScanResponse(true);
  adv->setMinPreferred(0x06);
  adv->setMaxPreferred(0x12);

  bleStreamReady = true;
  Serial.printf("[BLE-Stream] Ready as \"%s\"\n", BSTR_DEVICE_NAME);
}

// ════════════════════════════════════════════════════════════════
//  START / STOP
// ════════════════════════════════════════════════════════════════
void bleStreamStart() {
  if (!bleStreamReady) bleStreamInit();
  BLEDevice::startAdvertising();
  bleStreamActive = true;
  Serial.println("[BLE-Stream] Advertising started");
}

void bleStreamStop() {
  if (!bleStreamReady) return;
  BLEDevice::stopAdvertising();
  bleStreamActive  = false;
  _bsConnected     = false;
  _bsClientAddr[0] = '\0';
  Serial.println("[BLE-Stream] Stopped");
}

// ════════════════════════════════════════════════════════════════
//  BUILD JSON PACKET
// ════════════════════════════════════════════════════════════════
static char _bsBuf[BSTR_JSON_BUF];

static void _bsBuildJSON() {
  char tStr[12], dStr[14];
  if (G.tV) {
    uint8_t hh = (G.hr + TZ_OFFSET) % 24;
    snprintf(tStr, sizeof(tStr), "%02d:%02d:%02d", hh, G.mn, G.sc);
  } else {
    snprintf(tStr, sizeof(tStr), "--:--:--");
  }
  if (G.dV) {
    snprintf(dStr, sizeof(dStr), "%02d-%02d-%04d", G.dy, G.mo, G.yr);
  } else {
    snprintf(dStr, sizeof(dStr), "--/--/----");
  }

  uint32_t elapsed = (millis() - trip.t0) / 1000;
  int n = 0;

  n += snprintf(_bsBuf + n, BSTR_JSON_BUF - n,
    "{\"gps\":{"
      "\"lat\":%.6f,\"lon\":%.6f,\"alt\":%.1f,\"spd\":%.2f,\"crs\":%.1f,"
      "\"sats\":%u,\"hdop\":%lu,\"valid\":%s,"
      "\"time\":\"%s\",\"date\":\"%s\""
    "},",
    G.lat, G.lon, (float)G.alt, (float)G.spd, (float)G.crs,
    G.sats, (unsigned long)G.hdop,
    G.valid ? "true" : "false", tStr, dStr);

  n += snprintf(_bsBuf + n, BSTR_JSON_BUF - n,
    "\"imu\":{"
      "\"ax\":%.3f,\"ay\":%.3f,\"az\":%.3f,"
      "\"gx\":%.2f,\"gy\":%.2f,\"gz\":%.2f,"
      "\"pitch\":%.1f,\"roll\":%.1f,\"totG\":%.3f,"
      "\"steps\":%u,\"cad\":%lu,\"moving\":%s"
    "},",
    I.axG, I.ayG, I.azG, I.gxD, I.gyD, I.gzD,
    I.pitch, I.roll, I.totG,
    I.steps, (unsigned long)I.cad,
    I.moving ? "true" : "false");

  n += snprintf(_bsBuf + n, BSTR_JSON_BUF - n,
    "\"hlt\":{\"bpm\":%.1f,\"spo2\":%u,\"finger\":%s},",
    H.bpm, H.spo2, H.finger ? "true" : "false");

  n += snprintf(_bsBuf + n, BSTR_JSON_BUF - n,
    "\"bmp\":{\"temp\":%.2f,\"press\":%lu,\"alt\":%.1f,\"ok\":%s},",
    B.temp, (unsigned long)B.press, B.alt,
    B.ok ? "true" : "false");

  n += snprintf(_bsBuf + n, BSTR_JSON_BUF - n,
    "\"cmp\":{\"heading\":%.1f,\"rawX\":%d,\"rawY\":%d,\"rawZ\":%d,\"valid\":%s},",
    C_sens.heading, C_sens.rawX, C_sens.rawY, C_sens.rawZ,
    C_sens.valid ? "true" : "false");

  n += snprintf(_bsBuf + n, BSTR_JSON_BUF - n,
    "\"th\":{\"temp\":%.2f,\"humidity\":%.2f,\"ok\":%s,\"valid\":%s},",
    TH.temp, TH.humidity,
    TH.ok ? "true" : "false", TH.valid ? "true" : "false");

  n += snprintf(_bsBuf + n, BSTR_JSON_BUF - n,
    "\"mlx\":{\"obj\":%.2f,\"amb\":%.2f,\"ok\":%s},",
    mlxObjTemp, mlxAmbTemp,
    mlxInitialized ? "true" : "false");

  n += snprintf(_bsBuf + n, BSTR_JSON_BUF - n,
    "\"batt\":{\"v\":%.2f,\"pct\":%u},",
    batt.v, batt.pct);

  n += snprintf(_bsBuf + n, BSTR_JSON_BUF - n,
    "\"trip\":{\"dist\":%.3f,\"maxSpd\":%.2f,\"elapsed\":%lu},"
    "\"ts\":%lu}",
    trip.dist, trip.maxSpd, (unsigned long)elapsed,
    (unsigned long)millis());

  _bsBuf[BSTR_JSON_BUF - 1] = '\0';
  if (n >= BSTR_JSON_BUF - 1) {
    Serial.printf("[BLE-Stream] WARNING: buffer near capacity %d/%d\n", n, BSTR_JSON_BUF);
  }
}

// ════════════════════════════════════════════════════════════════
//  TICK — call every loop()
// ════════════════════════════════════════════════════════════════
void bleStreamTick() {
  if (!bleStreamActive)  return;
  if (!_bsConnected)     return;
  if (millis() - _bsLast < BSTR_INTERVAL_MS) return;
  _bsLast = millis();

  _bsBuildJSON();
  uint16_t totalLen = strlen(_bsBuf);

  if (totalLen <= 500) {
    uint8_t pkt[512];
    pkt[0] = 0x00;
    memcpy(pkt + 1, _bsBuf, totalLen);
    _bsChar->setValue(pkt, totalLen + 1);
    _bsChar->notify();
  } else {
    uint16_t part1Len = 250;
    uint8_t pkt1[512];
    pkt1[0] = 0x01;
    memcpy(pkt1 + 1, _bsBuf, part1Len);
    _bsChar->setValue(pkt1, part1Len + 1);
    _bsChar->notify();
    delay(10);

    uint16_t part2Len = totalLen - part1Len;
    uint8_t pkt2[512];
    pkt2[0] = 0x02;
    memcpy(pkt2 + 1, _bsBuf + part1Len, part2Len);
    _bsChar->setValue(pkt2, part2Len + 1);
    _bsChar->notify();
  }

  if (++_bsPktCount % 10 == 0) {
    Serial.printf("[BLE-Stream] TX %u bytes | Packets: %lu\n", totalLen, _bsPktCount);
  }
}

// ════════════════════════════════════════════════════════════════
//  UI — drawBLEStream()
//  Call from Pages.cpp when appMode == MODE_BLE_STREAM.
// ════════════════════════════════════════════════════════════════
void drawBLEStream() {
  GFX->fillRect(0, HDR_H, SCR_W, SCR_H - HDR_H, C_BG);

  // ── Section title bar ─────────────────────────────────────────
  GFX->fillRoundRect(2, HDR_H + 2, SCR_W - 4, 20, 4, C_CARD2);
  GFX->drawRoundRect(2, HDR_H + 2, SCR_W - 4, 20, 4, C_BORDER);
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_BLE_STREAM_ACC, C_CARD2);
  GFX->setTextSize(1);
  GFX->drawString("BLE STREAM", SCR_W / 2, HDR_H + 12);

  // ── Large status circle ───────────────────────────────────────
  int circleX = SCR_W / 2;
  int circleY = HDR_H + 66;
  uint16_t circleCol;

  if (!bleStreamActive) {
    circleCol = C_RED;
  } else if (_bsConnected) {
    circleCol = C_GREEN;
  } else {
    circleCol = ((millis() / 500) % 2) ? C_BLE_STREAM_ACC : C_DIM;
  }

  GFX->fillCircle(circleX, circleY, 22, circleCol);
  GFX->drawCircle(circleX, circleY, 23, C_WHITE);
  GFX->setTextColor(C_BG, circleCol);
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextSize(1);

  if (bleStreamActive && !_bsConnected) {
    static uint8_t  dotPhase = 0;
    static uint32_t lastDot  = 0;
    if (millis() - lastDot > 400) { dotPhase = (dotPhase + 1) % 4; lastDot = millis(); }
    char dots[5] = "   ";
    for (uint8_t i = 0; i < dotPhase; i++) dots[i] = '.';
    GFX->drawString(dots, circleX, circleY);
  }

  // State text below circle
  const char* stateLabel = !bleStreamActive ? "OFF" : (_bsConnected ? "CONNECTED" : "SEARCHING...");
  GFX->setTextColor(circleCol, C_BG);
  GFX->drawString(stateLabel, circleX, circleY + 30);

  // Client address
  if (_bsConnected && _bsClientAddr[0] != '\0') {
    GFX->setTextColor(C_DIM, C_BG);
    GFX->drawString(_bsClientAddr, circleX, circleY + 44);
  }

  // ── Packet counter + rate ─────────────────────────────────────
  int rowY = HDR_H + 120;
  GFX->fillRoundRect(4, rowY, SCR_W - 8, 20, 4, C_CARD);
  GFX->drawRoundRect(4, rowY, SCR_W - 8, 20, 4, C_BORDER);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString("PKT:", 10, rowY + 10);
  char pktBuf[14];
  snprintf(pktBuf, sizeof(pktBuf), "%05lu", (unsigned long)_bsPktCount);
  GFX->setTextColor(C_BLE_STREAM_ACC, C_CARD);
  GFX->drawString(pktBuf, 48, rowY + 10);
  GFX->setTextDatum(MR_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString("30 Hz", SCR_W - 10, rowY + 10);

  // ── RSSI bar graph (3–5 bars) when connected ──────────────────
  int barY = rowY + 24;
  GFX->fillRoundRect(4, barY, SCR_W - 8, 18, 4, C_CARD);
  GFX->drawRoundRect(4, barY, SCR_W - 8, 18, 4, C_BORDER);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString("RSSI:", 10, barY + 9);

  if (_bsConnected) {
    // Approximate RSSI display (random bars for demo, or use TX power)
    int bars = random(2, 5);  // 2-4 bars when connected
    int bx = 60;
    for (int b = 0; b < 5; b++) {
      uint16_t bc = (b < bars) ? C_BLE_STREAM_ACC : C_BORDER;
      int bh = 4 + b * 2;
      GFX->fillRect(bx + b * 8, barY + 18 - 3 - bh, 6, bh, bc);
    }
    GFX->setTextDatum(MR_DATUM);
    GFX->setTextColor(C_DIM, C_CARD);
    GFX->drawString("OK", SCR_W - 10, barY + 9);
  } else {
    GFX->setTextDatum(MR_DATUM);
    GFX->setTextColor(C_DIM, C_CARD);
    GFX->drawString("---", SCR_W - 10, barY + 9);
  }

  // ── START / STOP button ───────────────────────────────────────
  int btnY  = barY + 28;
  uint16_t btnC = bleStreamActive ? C_RED : C_GREEN;
  bool blink    = bleStreamActive && ((millis() / 500) % 2 == 0);

  GFX->fillRoundRect(20, btnY, SCR_W - 40, 44, 8, btnC);
  GFX->drawRoundRect(20, btnY, SCR_W - 40, 44, 8, C_WHITE);
  GFX->fillCircle(44, btnY + 22, 6, bleStreamActive ? (blink ? C_WHITE : btnC) : C_BG);
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextSize(2);
  GFX->setTextColor(C_WHITE, btnC);
  GFX->drawString(bleStreamActive ? "STOP" : "START", SCR_W / 2 + 8, btnY + 22);
  GFX->setTextSize(1);

  GFX->setTextColor(C_DIM, C_BG);
  GFX->setTextDatum(MC_DATUM);
  GFX->drawString("SEL = Start / Stop", SCR_W / 2, btnY + 54);

  // ── Bottom hint ───────────────────────────────────────────────
  int hintY = SCR_H - FTR_H - 6;
  GFX->fillRoundRect(4, hintY, SCR_W - 8, 16, 4, C_CARD2);
  GFX->setTextColor(C_DIM, C_CARD2);
  GFX->setTextDatum(MC_DATUM);
  GFX->drawString("Long SEL = Back", SCR_W / 2, hintY + 8);
  GFX->setTextDatum(TL_DATUM);
}

#endif // BLE_STREAM_H