#ifndef AUDIO_H
#define AUDIO_H

#include "GlobalDefs.h"
#include <driver/i2s.h>
#include <SD.h>

// ── INMP441 Microphone (I2S_NUM_0) ───────────────────────────────
#define I2S_SD_PIN      41
#define I2S_WS_PIN      42
#define I2S_SCK_PIN     2
#define I2S_PORT        I2S_NUM_0
#define I2S_SAMPLE_RATE 32000
#define I2S_BITS        16
#define I2S_CHANNELS    1

// ── Audio processing ──────────────────────────────────────────────
#define NOISE_GATE_THRESHOLD  150      // RMS units below which noise gate activates
#define LPF_ALPHA             0.18f    // Low-pass filter coefficient
#define GAIN_BOOST            1.6f     // Gain when signal is above noise gate
#define RMS_SMOOTHING         0.85f    // Exponential moving average coefficient

// ── MAX98357A Amplifier (I2S_NUM_1) ──────────────────────────────
// BCLK = I2S_AMP_BCLK (shared with INMP441 SCK)
// LRCLK= I2S_AMP_LRCLK (shared with INMP441 WS)
// DIN  = I2S_AMP_DIN
// MIC and AMP drivers are never installed simultaneously.
// i2sKillAll() enforces mutual exclusion on every mode switch.

// ── Recorder API ─────────────────────────────────────────────────
bool audioInit();
void audioEnter();      // Install MIC driver exclusively
void audioLeave();      // Finalize recording, uninstall all drivers
void audioStartRec();
void audioStopRec();
void audioTick();       // Call from loop while in Audio mode
void audioUpdateViz();

// ── Playback API (MAX98357A) ──────────────────────────────────────
#define AUDIO_VOL_MIN   0.1f
#define AUDIO_VOL_MAX   2.0f
#define AUDIO_VOL_DEF   1.0f

extern float audioVolume;

void audioScanFiles();
bool audioStartPlay(const char* path);  // Installs AMP driver, kills MIC driver
void audioStopPlay();                   // Uninstalls AMP driver, restores MIC driver
void audioPlayTick();
void audioSetVolume(float vol);

#endif
