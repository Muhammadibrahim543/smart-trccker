#include "usb_audio.h"
#include "GlobalDefs.h"
#include <driver/i2s.h>
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// ════════════════════════════════════════════════════════════════
//  SERIAL MIC IMPLEMENTATION
//  INMP441 → I2S_NUM_0 → Serial (921600 baud) → Python
//  TinyUSB / tusb_config.h সম্পূর্ণ বাদ
// ════════════════════════════════════════════════════════════════

bool usbMicActive   = false;
bool usbMicInitDone = false;
bool usbMicEnabled  = false;  // ON/OFF toggle in menu

static TaskHandle_t sMicTaskHandle = NULL;

// ── I2S Setup ─────────────────────────────────────────────────

static bool i2sBegin() {
  i2s_config_t cfg = {
    .mode                 = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate          = SMIC_SAMPLE_RATE,
    .bits_per_sample      = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format       = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags     = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count        = 4,
    .dma_buf_len          = 256,
    .use_apll             = true,
    .tx_desc_auto_clear   = false,
    .fixed_mclk           = 0,
  };
  i2s_pin_config_t pins = {
    .bck_io_num   = SMIC_I2S_SCK,
    .ws_io_num    = SMIC_I2S_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num  = SMIC_I2S_DIN,
  };
  if (i2s_driver_install(SMIC_I2S_PORT, &cfg, 0, NULL) != ESP_OK) return false;
  if (i2s_set_pin(SMIC_I2S_PORT, &pins)                != ESP_OK) {
    i2s_driver_uninstall(SMIC_I2S_PORT);
    return false;
  }
  i2s_start(SMIC_I2S_PORT);
  return true;
}

static void i2sEnd() {
  i2s_stop(SMIC_I2S_PORT);
  i2s_driver_uninstall(SMIC_I2S_PORT);
}

// ── Serial Frame Send ──────────────────────────────────────────
// Frame: [0xAA][0x55][LEN_L][LEN_H][PCM bytes...]

static void sendFrame(const int16_t* samples, uint16_t count) {
  uint16_t byteLen = count * sizeof(int16_t);
  uint8_t hdr[4] = {
    SMIC_MAGIC_0,
    SMIC_MAGIC_1,
    (uint8_t)(byteLen & 0xFF),
    (uint8_t)((byteLen >> 8) & 0xFF)
  };
  Serial.write(hdr, 4);
  Serial.write((const uint8_t*)samples, byteLen);
}

// ── FreeRTOS Task: I2S → Serial ───────────────────────────────

static void micStreamTask(void* arg) {
  static int32_t  i2sBuf[SMIC_CHUNK_SAMPLES];
  static int16_t  pcmBuf[SMIC_CHUNK_SAMPLES];

  while (usbMicActive) {
    size_t bytesRead = 0;
    esp_err_t ret = i2s_read(
      SMIC_I2S_PORT,
      i2sBuf,
      SMIC_CHUNK_SAMPLES * sizeof(int32_t),
      &bytesRead,
      pdMS_TO_TICKS(50)
    );

    if (ret != ESP_OK || bytesRead == 0) {
      vTaskDelay(pdMS_TO_TICKS(5));
      continue;
    }

    uint16_t n = bytesRead / sizeof(int32_t);

    // INMP441: 32-bit frame, audio in bits 31..14 (18-bit signed)
    // → shift right 14 দিয়ে 18-bit পাই, তারপর 16-bit এ ক্লিপ
    for (uint16_t i = 0; i < n; i++) {
      int32_t s = i2sBuf[i] >> 14;
      if      (s >  32767) s =  32767;
      else if (s < -32768) s = -32768;
      pcmBuf[i] = (int16_t)s;
    }

    sendFrame(pcmBuf, n);
  }

  vTaskDelete(NULL);
}

// ── Public API ────────────────────────────────────────────────

void usbMicSetup() {
  // Serial ইতিমধ্যে Main.ino setup() এ শুরু হয়ে গেছে।
  // এখানে শুধু state init।
  usbMicInitDone = true;
  Serial.println("[SMIC] Serial Mic ready (921600 baud)");
}

void usbMicEnter() {
  if (usbMicActive) return;
  if (!usbMicEnabled) return;  // Only start if enabled in menu

  // Serial baud change — Python সাইডেও 921600 set থাকতে হবে
  // (Main.ino তে Serial.begin(921600) থাকলে এই লাইন দরকার নেই)
  // Serial.updateBaudRate(SMIC_BAUD);

  if (!i2sBegin()) {
    Serial.println("[SMIC] I2S init failed!");
    return;
  }

  usbMicActive = true;

  xTaskCreatePinnedToCore(
    micStreamTask,
    "sMicStream",
    4096,
    NULL,
    5,           // priority
    &sMicTaskHandle,
    1            // Core 1
  );

  Serial.println("[SMIC] Streaming started");
}

void usbMicLeave() {
  if (!usbMicActive) return;

  usbMicActive = false;

  // Task নিজেই শেষ হবে — একটু অপেক্ষা
  vTaskDelay(pdMS_TO_TICKS(80));
  sMicTaskHandle = NULL;

  i2sEnd();

  Serial.println("[SMIC] Streaming stopped");
}

void usbMicTick() {
  // Task নিজেই চলছে — এখানে কিছু করতে হবে না।
  // ভবিষ্যতে: UI stats (buffer level, sample count) দেখানো যাবে।
}
