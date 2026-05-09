# ESP-NOW Receiver — AI Coding Prompt
## Project: GPS+IMU+HEALTH TRACKER (MD IBRAHIM) — Receiver Side

---

## HARDWARE (Receiver ESP32)

- Board      : ESP32 (any variant with WiFi — DevKit, Wroom, S3, etc.)
- Display    : SSD1306 0.96" OLED, 128×64, I2C
- I2C SDA    : GPIO 21 (standard ESP32 default — adjust if needed)
- I2C SCL    : GPIO 22
- Speaker    : Optional — passive buzzer on any GPIO for notification beep
- Storage    : Optional — SPIFFS or SD for saving received files
- LED        : Optional — any GPIO, used as transfer activity indicator

---

## ROLE

This ESP32 is the **receiver** in a one-way ESP-NOW file transfer system.
The **sender** is an ESP32-S3 running a GPS+IMU tracker firmware.
The sender picks a file from its SD card (CSV, WAV, or any binary) and
sends it over ESP-NOW in 200-byte chunks with ACK handshaking.

The receiver must:
1. Always be ready to receive (no user action needed to accept)
2. Reassemble chunks into a complete file stored in SPIFFS (or SD if available)
3. Show transfer progress on the OLED
4. Show a "New file received" notification after DONE packet
5. Let the user browse received files and delete them via two buttons

---

## COMMUNICATION PROTOCOL (must match sender exactly)

### WiFi setup
- Mode    : WIFI_AP_STA (same as sender)
- Channel : **1** (fixed — must match ENW_WIFI_CHANNEL on sender)
- On boot : broadcast own MAC via HANDSHAKE_ACK so sender can discover

### Packet format (raw ESP-NOW payload, max 250 bytes)

| Byte 0 | Meaning              | Direction          |
|--------|----------------------|--------------------|
| 0x01   | HANDSHAKE            | Sender → Receiver  |
| 0x02   | HANDSHAKE_ACK        | Receiver → Sender  |
| 0x03   | FILE_META            | Sender → Receiver  |
| 0x04   | FILE_META_ACK        | Receiver → Sender  |
| 0x05   | CHUNK                | Sender → Receiver  |
| 0x06   | CHUNK_ACK            | Receiver → Sender  |
| 0x07   | DONE                 | Sender → Receiver  |
| 0x08   | DONE_ACK             | Receiver → Sender  |
| 0x09   | ABORT                | Either direction   |

### Packet details

**HANDSHAKE (0x01)** — 1 byte total
  Sender broadcasts to FF:FF:FF:FF:FF:FF.
  Receiver replies with HANDSHAKE_ACK.

**HANDSHAKE_ACK (0x02)** — 1 byte total
  Receiver → Sender unicast (to sender MAC from incoming packet).
  After this, sender stores receiver MAC and stops scanning.

**FILE_META (0x03)** — 37 bytes total
  [0x03][char filename[32]][uint32_t totalSize (little-endian)]
  Receiver stores filename and totalSize, opens file on SPIFFS for writing.
  Replies with FILE_META_ACK.

**FILE_META_ACK (0x04)** — 1 byte total

**CHUNK (0x05)** — 4 + N bytes (N = 1..200)
  [0x05][chunkIdx byte0][chunkIdx byte1][chunkIdx byte2][data bytes...]
  chunkIdx is uint24 little-endian.
  Receiver writes data bytes to file at offset chunkIdx × 200.
  Replies with CHUNK_ACK echoing same chunkIdx bytes.

**CHUNK_ACK (0x06)** — 4 bytes
  [0x06][chunkIdx byte0][chunkIdx byte1][chunkIdx byte2]

**DONE (0x07)** — 1 byte
  Sender signals end of file. Receiver flushes and closes file.
  Replies with DONE_ACK. Shows notification on OLED.

**DONE_ACK (0x08)** — 1 byte

**ABORT (0x09)** — 1 byte
  Either side aborts. Receiver deletes incomplete file.

---

## OLED UI — 128×64 SSD1306

Use Adafruit_SSD1306 or U8g2 library.

### Screen 1 — STANDBY (default, always shown when idle)
```
┌────────────────────────────┐
│  TRACKER RECEIVER          │
│  Ready to receive          │
│                            │
│  MAC: XX:XX:XX:XX:XX:XX    │
│  Files: N stored           │
│  [BTN1]=Browse             │
└────────────────────────────┘
```

### Screen 2 — RECEIVING (shown during active transfer)
```
┌────────────────────────────┐
│  RECEIVING                 │
│  filename.csv              │
│  [=========>    ] 67%      │
│  12345 / 18432 B           │
│  Chunk 62/92               │
└────────────────────────────┘
```

### Screen 3 — DONE / NOTIFICATION
```
┌────────────────────────────┐
│  *** FILE RECEIVED ***     │
│  filename.csv              │
│  18432 bytes               │
│  Saved to SPIFFS           │
│  [BTN1]=Browse [BTN2]=OK   │
└────────────────────────────┘
```
Show this for 5 seconds or until button press.
Optional: beep buzzer 3 times on receive complete.

### Screen 4 — FILE BROWSER
```
┌────────────────────────────┐
│  FILES (3 stored)          │
│ > gps_log_001.csv   18KB   │
│   voice_003.wav     44KB   │
│   imu_data.csv       6KB   │
│  [BTN1]=Scroll [BTN2]=Del  │
└────────────────────────────┘
```
BTN1 = scroll down through file list
BTN2 short = back to standby
BTN2 long (2s) = delete selected file from SPIFFS, confirm with brief "DELETED" message

---

## BUTTON MAP

- BTN1 : GPIO 0 (or any INPUT_PULLUP pin) — Scroll / Navigate
- BTN2 : GPIO 35 (or any INPUT_PULLUP pin) — Select / Back / Delete

Use simple debounced polling (no interrupts needed).
Short press = < 800ms, Long press = ≥ 2000ms.

---

## STORAGE — SPIFFS

Use Arduino ESP32 SPIFFS (or LittleFS).
- Mount on boot: SPIFFS.begin(true)
- Received files saved to: /recv/filename.csv  (create /recv dir if not exists)
- Max files: 20 (show warning on OLED if full)
- On ABORT or error: delete partial file

File listing: iterate SPIFFS root, filter by /recv/ prefix.

---

## CODE STRUCTURE (suggested files)

```
Receiver/
  Receiver.ino        — setup(), loop(), button handler
  ENW_Receiver.h/.cpp — ESP-NOW callbacks, packet state machine,
                        file write logic
  Display.h/.cpp      — OLED screen draw functions (4 screens above)
  FileManager.h/.cpp  — SPIFFS list, delete, size query
```

---

## KEY CONSTRAINTS

1. **ACK must be sent from esp_now_recv_cb** — do NOT send ACK from loop().
   ESP-NOW receive callback runs in WiFi task context; sending from loop()
   causes race conditions. Send ACK directly inside the callback.

2. **File writes must be buffered** — do not call SPIFFS.write() per byte.
   Write the full chunk buffer (up to 200 bytes) in one call.

3. **Channel must be 1** — hardcode WiFi channel 1. Do not auto-select.

4. **OLED refresh** — update OLED display from loop() only, not from callback.
   Use a dirty flag: set flag in callback, redraw in loop().

5. **Duplicate chunk handling** — if same chunkIdx arrives twice (sender retry),
   re-send CHUNK_ACK without re-writing to file.

6. **No BLE, no serial transfer** — pure ESP-NOW only on this sketch.

---

## LIBRARIES REQUIRED

- esp_now.h         (built-in ESP32 Arduino core)
- WiFi.h            (built-in)
- SPIFFS.h          (built-in) or LittleFS.h
- Adafruit_SSD1306  (install via Library Manager)
- Adafruit_GFX      (dependency of SSD1306)

---

## EXAMPLE SKELETON

```cpp
#include <esp_now.h>
#include <WiFi.h>
#include <SPIFFS.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include "ENW_Receiver.h"
#include "Display.h"
#include "FileManager.h"

#define BTN1_PIN  0
#define BTN2_PIN  35
#define BUZZER_PIN 25   // optional

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  SPIFFS.begin(true);
  displayInit();       // SSD1306 init
  enwReceiverInit();   // WiFi AP+STA ch1 + ESP-NOW + callbacks
  fileManagerInit();   // scan /recv/
  pinMode(BTN1_PIN, INPUT_PULLUP);
  pinMode(BTN2_PIN, INPUT_PULLUP);
}

void loop() {
  handleButtons();
  enwReceiverTick();   // update dirty flag, progress calc
  displayUpdate();     // redraw OLED if dirty
}
```

---

## ENW_Receiver state machine states

```
IDLE → (FILE_META received) → RECEIVING → (DONE received) → NOTIFY → IDLE
                                         → (ABORT received) → IDLE
```

Track:
- `uint8_t  recvState`        — IDLE / RECEIVING / NOTIFY
- `char     recvFilename[32]` — current file name
- `uint32_t recvTotal`        — expected total bytes
- `uint32_t recvWritten`      — bytes written so far
- `uint32_t recvLastChunk`    — last chunk index written (for dedup)
- `File     recvFile`         — open SPIFFS file handle
- `bool     displayDirty`     — flag for OLED redraw
