/*
 * ╔══════════════════════════════════════════════════════════════════════╗
 * ║  BLE_Mouse.h — BLE HID Air Mouse Mode                                ║
 * ║  GPS + IMU + HEALTH TRACKER v5.7                                     ║
 * ║  Author: MD IBRAHIM                                                   ║
 * ║                                                                       ║
 * ║  Fully self-contained. Zero shared state with BLE_Stream.h.          ║
 * ║  Call bleMouseInit() once on first activation.                       ║
 * ║  Call bleMouseTick() every loop() iteration.                         ║
 * ║  Call bleMouseStop() + BLEDevice::deinit(true) on exit.              ║
 * ╚══════════════════════════════════════════════════════════════════════╝
 *
 *  HID appearance : 0x03C2 (Mouse)
 *  Device name    : M/Tracker Mouse
 *  Security       : ESP_LE_AUTH_BOND (Windows HID compatibility)
 */

#ifndef BLE_MOUSE_H
#define BLE_MOUSE_H

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>
#include <BLEHIDDevice.h>
#include <esp_gap_ble_api.h>
#include "GlobalDefs.h"

// ════════════════════════════════════════════════════════════════
//  CONFIGURATION
// ════════════════════════════════════════════════════════════════
#define BMOU_DEVICE_NAME  "M/Tracker Mouse"
#define BMOU_MOVE_MS      10                // faster update interval (was 40)
#define BMOU_DEADZONE     3.0f              // slightly larger deadzone for stability
#define BMOU_SENS_DEFAULT 0.5f              // reduced sensitivity for comfortable use

// ════════════════════════════════════════════════════════════════
//  GLOBAL STATE
// ════════════════════════════════════════════════════════════════
bool       bleMouseActive      = false;
bool       bleMouseReady       = false;
float      bleMouseSensitivity = BMOU_SENS_DEFAULT;

static BLEServer*          _bmServer    = nullptr;
static BLEHIDDevice*       _bmHID       = nullptr;
static BLECharacteristic*  _bmInput     = nullptr;
static bool                _bmConnected = false;
static bool                _bmEncrypted = false;

// ════════════════════════════════════════════════════════════════
//  HID REPORT DESCRIPTOR
// ════════════════════════════════════════════════════════════════
// Proven working descriptor from ESP32 BLE HID community (chegewara)
// Report ID 1, X+Y+Wheel, 2-byte logical min/max for Android compatibility
static const uint8_t _bmHidMap[] = {
  0x05, 0x01,        // Usage Page (Generic Desktop)
  0x09, 0x02,        // Usage (Mouse)
  0xA1, 0x01,        // Collection (Application)
  0x85, 0x01,        //   Report ID (1)  ← Android needs this
  0x09, 0x01,        //   Usage (Pointer)
  0xA1, 0x00,        //   Collection (Physical)
  0x05, 0x09,        //     Usage Page (Button)
  0x19, 0x01,        //     Usage Minimum (1)
  0x29, 0x03,        //     Usage Maximum (3)
  0x15, 0x00,        //     Logical Minimum (0)
  0x25, 0x01,        //     Logical Maximum (1)
  0x95, 0x03,        //     Report Count (3)
  0x75, 0x01,        //     Report Size (1)
  0x81, 0x02,        //     Input (Data,Var,Abs) — 3 buttons
  0x95, 0x01,        //     Report Count (1)
  0x75, 0x05,        //     Report Size (5)
  0x81, 0x01,        //     Input (Const) — 5-bit padding
  0x05, 0x01,        //     Usage Page (Generic Desktop)
  0x09, 0x30,        //     Usage (X)
  0x09, 0x31,        //     Usage (Y)
  0x09, 0x38,        //     Usage (Wheel)
  0x16, 0x81, 0xFF,  //     Logical Minimum (-127) — 2-byte: Android fix
  0x26, 0x7F, 0x00,  //     Logical Maximum (127)  — 2-byte: Android fix
  0x75, 0x08,        //     Report Size (8)
  0x95, 0x03,        //     Report Count (3) — X, Y, Wheel
  0x81, 0x06,        //     Input (Data,Var,Rel)
  0xC0,              //   End Collection
  0xC0               // End Collection
};

// ════════════════════════════════════════════════════════════════
//  CALLBACKS
// ════════════════════════════════════════════════════════════════
class _BmConnCB : public BLEServerCallbacks {
public:
  void onConnect(BLEServer* s) override {
    _bmEncrypted = false;
    _bmConnected = true;
    Serial.println("[BLE-Mouse] Connected, waiting for encryption...");
  }
  void onDisconnect(BLEServer* s) override {
    _bmConnected  = false;
    _bmEncrypted  = false;
    Serial.println("[BLE-Mouse] Disconnected");
    if (bleMouseActive) {
      delay(500);
      BLEDevice::startAdvertising();
    }
  }
};

class _BmSecCB : public BLESecurityCallbacks {
public:
  bool onConfirmPIN(uint32_t pin) override { return true; }
  uint32_t onPassKeyRequest() override { return 0; }
  void onPassKeyNotify(uint32_t pass_key) override {}
  bool onSecurityRequest() override { return true; }
  void onAuthenticationComplete(esp_ble_auth_cmpl_t auth_cmpl) override {
    if (auth_cmpl.success) {
      _bmEncrypted = true;
      Serial.println("[BLE-Mouse] Encryption OK — mouse ready");
    } else {
      _bmEncrypted = false;
      Serial.printf("[BLE-Mouse] Auth FAILED reason: %d\n", auth_cmpl.fail_reason);
    }
  }
};

// ════════════════════════════════════════════════════════════════
//  INIT
// ════════════════════════════════════════════════════════════════
void bleMouseInit() {
  if (bleMouseReady) return;
  Serial.printf("[BLE-Mouse] Init, free heap: %lu\n", (unsigned long)ESP.getFreeHeap());

  BLEDevice::init(BMOU_DEVICE_NAME);

  _bmServer = BLEDevice::createServer();
  _bmServer->setCallbacks(new _BmConnCB());
  BLEDevice::setSecurityCallbacks(new _BmSecCB());

  _bmHID   = new BLEHIDDevice(_bmServer);
  _bmInput = _bmHID->inputReport(1);

  _bmHID->manufacturer()->setValue("MD IBRAHIM");
  _bmHID->pnp(0x02, 0x1234, 0x5678, 0x0100);
  _bmHID->hidInfo(0x00, 0x01);
  _bmHID->reportMap((uint8_t*)_bmHidMap, sizeof(_bmHidMap));
  _bmHID->startServices();

  BLESecurity* sec = new BLESecurity();
  sec->setAuthenticationMode(ESP_LE_AUTH_BOND);
  sec->setCapability(ESP_IO_CAP_NONE);
  sec->setInitEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
  sec->setRespEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
  sec->setKeySize(16);

  BLEAdvertising* adv = _bmServer->getAdvertising();
  adv->setAppearance(0x03C2);
  adv->addServiceUUID(_bmHID->hidService()->getUUID());

  bleMouseReady = true;
  Serial.println("[BLE-Mouse] Ready — pair with your device");
}

// ════════════════════════════════════════════════════════════════
//  START / STOP
// ════════════════════════════════════════════════════════════════
void bleMouseStart() {
  if (!bleMouseReady) bleMouseInit();
  BLEDevice::startAdvertising();
  bleMouseActive = true;
  Serial.println("[BLE-Mouse] Advertising started");
}

void bleMouseStop() {
  if (!bleMouseReady) return;
  BLEDevice::stopAdvertising();
  bleMouseActive = false;
  _bmConnected   = false;
  _bmEncrypted   = false;
  Serial.println("[BLE-Mouse] Stopped");
}

// ════════════════════════════════════════════════════════════════
//  SEND HID REPORT
// ════════════════════════════════════════════════════════════════
static void _bmSendReport(uint8_t buttons, int8_t x, int8_t y) {
  if (!_bmInput || !_bmConnected) return;
  // Report ID=1 is prepended automatically by BLEHIDDevice::inputReport(1)
  // Packet: [buttons, x, y, wheel]
  uint8_t report[4] = { buttons, (uint8_t)x, (uint8_t)y, 0x00 };
  _bmInput->setValue(report, sizeof(report));
  _bmInput->notify();
}

// ════════════════════════════════════════════════════════════════
//  TICK
// ════════════════════════════════════════════════════════════════
void bleMouseTick() {
  if (!bleMouseActive) return;
  if (!bleMouseReady) { bleMouseInit(); return; }
  if (!_bmConnected)  return;

  static uint32_t lastMove  = 0;
  static uint32_t lastDebug = 0;
  static float    smoothX   = 0;
  static float    smoothY   = 0;

  // Faster update rate for smoother movement (10 ms)
  if (millis() - lastMove < 10) return;
  lastMove = millis();

  // Y axis reversal: tilt forward → cursor up
  // (sign adjusted to match your device orientation)
  float rawX =  I.roll;       // tilt right  → cursor right
  float rawY =  -I.pitch;      // tilt forward → cursor up (original: -I.pitch)

  if (millis() - lastDebug > 2000) {
    Serial.printf("[Mouse] roll=%.1f pitch=%.1f\n", I.roll, I.pitch);
    lastDebug = millis();
  }

  // Dead zone
  if (fabsf(rawX) < BMOU_DEADZONE) rawX = 0;
  if (fabsf(rawY) < BMOU_DEADZONE) rawY = 0;

  // Less aggressive smoothing (α=0.5) — more responsive, still kills jitter
  smoothX = 0.5f * rawX + 0.5f * smoothX;
  smoothY = 0.5f * rawY + 0.5f * smoothY;

  // Linear scale — 45° = full speed (now with reduced base sensitivity 0.5)
  int8_t moveX = (int8_t)constrain((int)(smoothX / 45.0f * 127.0f * bleMouseSensitivity), -127, 127);
  int8_t moveY = (int8_t)constrain((int)(smoothY / 45.0f * 127.0f * bleMouseSensitivity), -127, 127);

  _bmSendReport(0x00, moveX, moveY);
}

// ════════════════════════════════════════════════════════════════
//  CLICK HELPERS
//  SEL  → Middle click
//  PREV → Left click
//  NEXT → Right click
// ════════════════════════════════════════════════════════════════
void bleMouseClickMiddle() { _bmSendReport(0x04, 0, 0); delay(50); _bmSendReport(0x00, 0, 0); }
void bleMouseClickLeft()   { _bmSendReport(0x01, 0, 0); delay(50); _bmSendReport(0x00, 0, 0); }
void bleMouseClickRight()  { _bmSendReport(0x02, 0, 0); delay(50); _bmSendReport(0x00, 0, 0); }

// ════════════════════════════════════════════════════════════════
//  UI — drawBLEMouse()
// ════════════════════════════════════════════════════════════════
void drawBLEMouse() {
  GFX->fillRect(0, HDR_H, SCR_W, SCR_H - HDR_H, C_BG);

  GFX->fillRoundRect(2, HDR_H + 2, SCR_W - 4, 20, 4, C_CARD2);
  GFX->drawRoundRect(2, HDR_H + 2, SCR_W - 4, 20, 4, C_BORDER);
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_BLE_MOUSE_ACC, C_CARD2);
  GFX->setTextSize(1);
  GFX->drawString("AIR MOUSE", SCR_W / 2, HDR_H + 12);

  int statY = HDR_H + 26;
  GFX->fillRoundRect(4, statY, SCR_W - 8, 18, 4, C_CARD);
  GFX->drawRoundRect(4, statY, SCR_W - 8, 18, 4, C_BORDER);
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->setTextSize(1);
  GFX->drawString("STATUS:", 10, statY + 9);

  if (!bleMouseActive) {
    GFX->fillCircle(70, statY + 9, 4, C_RED);
    GFX->setTextColor(C_RED, C_CARD);
    GFX->drawString("OFF", 80, statY + 9);
  } else if (_bmConnected && _bmEncrypted) {
    GFX->fillCircle(70, statY + 9, 4, C_GREEN);
    GFX->setTextColor(C_GREEN, C_CARD);
    GFX->drawString("PAIRED", 80, statY + 9);
  } else if (_bmConnected && !_bmEncrypted) {
    bool pulse = (millis() / 300) % 2;
    GFX->fillCircle(70, statY + 9, 4, pulse ? C_ORANGE : C_DIM);
    GFX->setTextColor(C_ORANGE, C_CARD);
    GFX->drawString("PAIRING...", 80, statY + 9);
  } else {
    bool pulse = (millis() / 500) % 2;
    GFX->fillCircle(70, statY + 9, 4, pulse ? C_BLE_MOUSE_ACC : C_DIM);
    GFX->setTextColor(pulse ? C_BLE_MOUSE_ACC : C_DIM, C_CARD);
    GFX->drawString("SEARCHING...", 80, statY + 9);
  }

  char sensBuf[16];
  snprintf(sensBuf, sizeof(sensBuf), "SENS: %.1fx", bleMouseSensitivity);
  GFX->setTextDatum(MR_DATUM);
  GFX->setTextColor(C_DIM, C_CARD);
  GFX->drawString(sensBuf, SCR_W - 8, statY + 9);

  int padR  = 55;
  int padCX = SCR_W / 2;
  int padCY = HDR_H + 110;
  int dzR   = (int)(BMOU_DEADZONE / 45.0f * padR);

  GFX->fillCircle(padCX, padCY, padR, C_CARD);
  GFX->drawCircle(padCX, padCY, padR, C_BORDER);
  GFX->drawCircle(padCX, padCY, padR - 1, C_DARKER);
  GFX->drawCircle(padCX, padCY, dzR, C_DIM);
  GFX->drawFastHLine(padCX - padR + 4, padCY, (padR - 4) * 2, C_DARKER);
  GFX->drawFastVLine(padCX, padCY - padR + 4, (padR - 4) * 2, C_DARKER);

  float pitch = I.pitch;
  float roll  = I.roll;
  int dotX = padCX + constrain((int)(roll  * (padR / 45.0f)), -(padR - 6), padR - 6);
  int dotY = padCY - constrain((int)(pitch * (padR / 45.0f)), -(padR - 6), padR - 6);

  if (bleMouseActive && _bmConnected) {
    GFX->drawLine(padCX, padCY, dotX, dotY, C_BLE_MOUSE_ACC);
    GFX->fillCircle(dotX, dotY, 5, C_BLE_MOUSE_ACC);
    GFX->drawCircle(dotX, dotY, 6, C_WHITE);
  } else {
    GFX->fillCircle(padCX, padCY, 4, C_DIM);
  }

  char xyBuf[24];
  int8_t dispX = (int8_t)constrain((int)(I.roll  * bleMouseSensitivity), -127, 127);
  int8_t dispY = (int8_t)constrain((int)(I.pitch * bleMouseSensitivity), -127, 127);
  snprintf(xyBuf, sizeof(xyBuf), "X: %+3d  Y: %+3d", (int)dispX, (int)dispY);
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_DIM, C_BG);
  GFX->setTextSize(1);
  GFX->drawString(xyBuf, padCX, padCY + padR + 10);

  int btnY = HDR_H + 188;

  if (bleMouseActive) {
    GFX->fillRoundRect(4, btnY, SCR_W - 8, 28, 6, C_CARD);
    GFX->drawRoundRect(4, btnY, SCR_W - 8, 28, 6, C_BORDER);
    GFX->setTextSize(1);
    GFX->setTextDatum(ML_DATUM);
    GFX->setTextColor(C_BLE_MOUSE_ACC, C_CARD);
    GFX->drawString("PREV=L", 8, btnY + 14);
    GFX->setTextDatum(MC_DATUM);
    GFX->drawString("SEL=MID", SCR_W / 2, btnY + 14);
    GFX->setTextDatum(MR_DATUM);
    GFX->drawString("NEXT=R", SCR_W - 8, btnY + 14);

    int stopY = btnY + 34;
    bool blink = ((millis() / 500) % 2 == 0);
    GFX->fillRoundRect(20, stopY, SCR_W - 40, 34, 8, C_RED);
    GFX->drawRoundRect(20, stopY, SCR_W - 40, 34, 8, C_WHITE);
    GFX->fillCircle(40, stopY + 17, 5, blink ? C_WHITE : C_RED);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(2);
    GFX->setTextColor(C_WHITE, C_RED);
    GFX->drawString("STOP", SCR_W / 2 + 8, stopY + 17);
    GFX->setTextSize(1);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->setTextDatum(MC_DATUM);
    GFX->drawString("PREV+NEXT = STOP & BACK", SCR_W / 2, stopY + 40);

  } else {
    GFX->fillRoundRect(20, btnY, SCR_W - 40, 44, 8, C_GREEN);
    GFX->drawRoundRect(20, btnY, SCR_W - 40, 44, 8, C_WHITE);
    GFX->fillCircle(40, btnY + 22, 6, C_BG);
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextSize(2);
    GFX->setTextColor(C_WHITE, C_GREEN);
    GFX->drawString("START", SCR_W / 2 + 8, btnY + 22);
    GFX->setTextSize(1);
  }

  int hintY = SCR_H - FTR_H - 6;
  GFX->fillRoundRect(4, hintY, SCR_W - 8, 16, 4, C_CARD2);
  GFX->setTextColor(C_DIM, C_CARD2);
  GFX->setTextDatum(MC_DATUM);
  GFX->drawString("Long SEL = Back", SCR_W / 2, hintY + 8);
}

#endif // BLE_MOUSE_H