#ifndef USB_AUDIO_H
#define USB_AUDIO_H

// ════════════════════════════════════════════════════════════════
//  SERIAL MIC — INMP441 I2S → Serial (UART) → Python Virtual Mic
//  TinyUSB / Native USB একদম নেই
//  Arduino CDC Serial (115200 নয় — 921600 baud, binary PCM)
// ════════════════════════════════════════════════════════════════

// ── I2S Configuration ─────────────────────────────────────────
#define SMIC_I2S_PORT      I2S_NUM_0
#define SMIC_I2S_SCK       2      // BCLK
#define SMIC_I2S_WS        42     // LRCK
#define SMIC_I2S_DIN       41     // Data In
#define SMIC_SAMPLE_RATE   16000  // 16 kHz
#define SMIC_CHUNK_SAMPLES 256    // প্রতি chunk এ কতটি sample

// ── Serial Protocol ───────────────────────────────────────────
// Frame format (binary):
//   [0xAA 0x55]  2-byte magic header
//   [LEN_L LEN_H] 2-byte payload length (little-endian, bytes)
//   [PCM data...] LEN bytes of int16_t samples (little-endian)
#define SMIC_MAGIC_0  0xAA
#define SMIC_MAGIC_1  0x55
#define SMIC_BAUD     921600   // Python সাইডে একই baud set করতে হবে

// ── State ─────────────────────────────────────────────────────
extern bool usbMicActive;
extern bool usbMicInitDone;
extern bool usbMicEnabled;  // ON/OFF toggle

// ── Public API ────────────────────────────────────────────────
void usbMicSetup();   // setup() এ একবার
void usbMicEnter();   // mode entry
void usbMicLeave();   // mode exit
void usbMicTick();    // loop() এ প্রতিবার

#endif // USB_AUDIO_H
