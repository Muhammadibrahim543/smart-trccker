// ════════════════════════════════════════════════════════════════
//  AUDIO.CPP — INMP441 I2S Microphone + MAX98357A I2S Amplifier
//  MIC (I2S_NUM_0) and AMP (I2S_NUM_1) are mutually exclusive.
//  Shared BCLK/LRCLK lines: only one driver may be installed at a time.
// ════════════════════════════════════════════════════════════════

#include "Audio.h"

// ── WAV Header ──────────────────────────────────────────────────
struct WAVHeader {
  char     riff[4]       = {'R','I','F','F'};
  uint32_t chunkSize     = 0;
  char     wave[4]       = {'W','A','V','E'};
  char     fmt[4]        = {'f','m','t',' '};
  uint32_t fmtSize       = 16;
  uint16_t audioFmt      = 1;
  uint16_t numChannels   = I2S_CHANNELS;
  uint32_t sampleRate    = I2S_SAMPLE_RATE;
  uint32_t byteRate      = I2S_SAMPLE_RATE * I2S_CHANNELS * (I2S_BITS / 8);
  uint16_t blockAlign    = I2S_CHANNELS * (I2S_BITS / 8);
  uint16_t bitsPerSample = I2S_BITS;
  char     data[4]       = {'d','a','t','a'};
  uint32_t dataSize      = 0;
};

// ── Internal driver state ────────────────────────────────────────
// ONLY ONE of these may be true at any time.
static bool micDriverInstalled = false;
static bool ampDriverInstalled = false;

static File    audioFile;

// ── Playback state ────────────────────────────────────────────────
bool     audioPlaying        = false;
uint8_t  audioListenSel      = 0;
uint8_t  audioListenTotal    = 0;
char     audioListenFiles[128][48];
uint32_t audioPlayStartMs    = 0;
uint32_t audioPlayDurationMs = 0;
float    audioVolume         = AUDIO_VOL_DEF;

static File     playFile;
static uint32_t wavDataStart = 0;
static uint32_t wavDataBytes = 0;
static uint32_t wavBytesRead = 0;

#define PLAY_BUF_BYTES          4096
#define AUDIO_WRITE_BUF_SAMPLES 8192

static uint8_t  playBuf[PLAY_BUF_BYTES];
static int16_t  writeBuf[AUDIO_WRITE_BUF_SAMPLES];
static uint32_t writeBufFill = 0;

// ════════════════════════════════════════════════════════════════
//  i2sKillAll — stop all I2S activity, uninstall both drivers.
//  Must be called before installing either driver.
// ════════════════════════════════════════════════════════════════
static void i2sKillAll() {
  if (audioPlaying) {
    audioPlaying = false;
    if (playFile) playFile.close();
    wavBytesRead = 0;
  }
  if (audioRecording) {
    audioRecording = false;
  }
  if (ampDriverInstalled) {
    i2s_zero_dma_buffer(I2S_AMP_PORT);
    delay(5);
    i2s_driver_uninstall(I2S_AMP_PORT);
    ampDriverInstalled = false;
    Serial.println("[I2S] AMP driver uninstalled");
  }
  if (micDriverInstalled) {
    i2s_zero_dma_buffer(I2S_PORT);
    delay(5);
    i2s_driver_uninstall(I2S_PORT);
    micDriverInstalled = false;
    Serial.println("[I2S] MIC driver uninstalled");
  }
  delay(20);  // bus settle time
}

// ════════════════════════════════════════════════════════════════
//  MIC DRIVER — INMP441 on I2S_NUM_0
// ════════════════════════════════════════════════════════════════
static bool micDriverStart() {
  i2sKillAll();

  i2s_config_t cfg = {
    .mode                 = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate          = I2S_SAMPLE_RATE,
    .bits_per_sample      = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format       = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags     = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count        = 32,
    .dma_buf_len          = 128,
    .use_apll             = true,
    .tx_desc_auto_clear   = false,
    .fixed_mclk           = 0
  };

  i2s_pin_config_t pins = {
    .bck_io_num   = I2S_SCK_PIN,
    .ws_io_num    = I2S_WS_PIN,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num  = I2S_SD_PIN
  };

  esp_err_t err = i2s_driver_install(I2S_PORT, &cfg, 0, NULL);
  if (err != ESP_OK) { Serial.printf("[MIC] driver_install FAILED: %d\n", err); return false; }
  err = i2s_set_pin(I2S_PORT, &pins);
  if (err != ESP_OK) { Serial.printf("[MIC] set_pin FAILED: %d\n", err); i2s_driver_uninstall(I2S_PORT); return false; }

  i2s_zero_dma_buffer(I2S_PORT);
  delay(50);
  micDriverInstalled = true;
  Serial.println("[MIC] Driver installed — bus exclusive to MIC");
  return true;
}

// ════════════════════════════════════════════════════════════════
//  AMP DRIVER — MAX98357A on I2S_NUM_1
// ════════════════════════════════════════════════════════════════
static bool ampDriverStart(uint32_t sampleRate, uint8_t bits, uint8_t channels) {
  i2sKillAll();

  i2s_config_t cfg = {
    .mode                 = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate          = sampleRate,
    .bits_per_sample      = (i2s_bits_per_sample_t)bits,
    .channel_format       = (channels == 2) ? I2S_CHANNEL_FMT_RIGHT_LEFT
                                             : I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags     = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count        = 16,
    .dma_buf_len          = 256,
    .use_apll             = true,
    .tx_desc_auto_clear   = true,
    .fixed_mclk           = 0
  };

  i2s_pin_config_t pins = {
    .bck_io_num   = I2S_AMP_BCLK,
    .ws_io_num    = I2S_AMP_LRCLK,
    .data_out_num = I2S_AMP_DIN,
    .data_in_num  = I2S_PIN_NO_CHANGE
  };

  esp_err_t err = i2s_driver_install(I2S_AMP_PORT, &cfg, 0, NULL);
  if (err != ESP_OK) { Serial.printf("[AMP] driver_install FAILED: %d\n", err); return false; }
  err = i2s_set_pin(I2S_AMP_PORT, &pins);
  if (err != ESP_OK) { Serial.printf("[AMP] set_pin FAILED: %d\n", err); i2s_driver_uninstall(I2S_AMP_PORT); return false; }

  i2s_zero_dma_buffer(I2S_AMP_PORT);
  delay(20);
  ampDriverInstalled = true;
  Serial.printf("[AMP] Driver installed — bus exclusive to AMP — %luHz %ubit %uch\n",
                (unsigned long)sampleRate, bits, channels);
  return true;
}

// ════════════════════════════════════════════════════════════════
//  WAV UTILITIES
// ════════════════════════════════════════════════════════════════
static uint16_t findNextRecNum() {
  for (uint16_t i = 1; i <= 9999; i++) {
    char p[48]; snprintf(p, sizeof(p), "/VOICE/REC_%04d.wav", i);
    if (!SD.exists(p)) return i;
  }
  return 1;
}
static void writeWAVHeader(File& f) { WAVHeader h; f.write((uint8_t*)&h, sizeof(h)); }
static void finalizeWAVHeader(File& f, uint32_t dataBytes) {
  WAVHeader h; h.dataSize = dataBytes; h.chunkSize = 36 + dataBytes;
  f.seek(0); f.write((uint8_t*)&h, sizeof(h));
}
static void flushWriteBuf() {
  if (!audioFile || writeBufFill == 0) return;
  size_t w = audioFile.write((uint8_t*)writeBuf, writeBufFill * sizeof(int16_t));
  audioFileBytes += w; writeBufFill = 0;
}

struct WavInfo { uint32_t sampleRate; uint16_t bitsPerSample, channels; uint32_t dataOffset, dataSize; bool valid; };
static WavInfo parseWAV(File& f) {
  WavInfo info = {0,0,0,0,0,false}; f.seek(0);
  uint8_t hdr[44]; if (f.read(hdr,44)<44) return info;
  if (hdr[0]!='R'||hdr[1]!='I'||hdr[2]!='F'||hdr[3]!='F') return info;
  if (hdr[8]!='W'||hdr[9]!='A'||hdr[10]!='V'||hdr[11]!='E') return info;
  info.channels=(hdr[22]|(hdr[23]<<8)); info.sampleRate=(hdr[24]|(hdr[25]<<8)|(hdr[26]<<16)|(hdr[27]<<24));
  info.bitsPerSample=(hdr[34]|(hdr[35]<<8));
  f.seek(12);
  while (f.available()>8) {
    uint8_t tag[4],sz[4]; f.read(tag,4); f.read(sz,4);
    uint32_t cs=sz[0]|(sz[1]<<8)|(sz[2]<<16)|(sz[3]<<24);
    if (tag[0]=='d'&&tag[1]=='a'&&tag[2]=='t'&&tag[3]=='a') { info.dataOffset=f.position(); info.dataSize=cs; info.valid=true; return info; }
    f.seek(f.position()+cs);
  }
  return info;
}

// ════════════════════════════════════════════════════════════════
//  PUBLIC — LIFECYCLE
// ════════════════════════════════════════════════════════════════
bool audioInit() {
  if (sdOK && !SD.exists("/VOICE")) SD.mkdir("/VOICE");
  return true;
}
void audioEnter() {
  if (!micDriverInstalled) micDriverStart();
}
void audioLeave() {
  if (audioRecording) {
    audioRecording = false;
    flushWriteBuf();
    if (audioFile) { finalizeWAVHeader(audioFile, audioFileBytes); audioFile.close(); }
  }
  i2sKillAll();
  Serial.println("[AUDIO] Left — all I2S drivers stopped");
}

// ════════════════════════════════════════════════════════════════
//  PUBLIC — RECORDING
// ════════════════════════════════════════════════════════════════
void audioStartRec() {
  if (!sdOK || audioRecording) return;
  if (audioPlaying) { audioPlaying=false; if(playFile) playFile.close(); wavBytesRead=0; }
  if (!micDriverInstalled) { if (!micDriverStart()) return; }

  audioRecNum = findNextRecNum();
  snprintf(audioFilePath, sizeof(audioFilePath), "/VOICE/REC_%04d.wav", audioRecNum);
  audioFile = SD.open(audioFilePath, FILE_WRITE);
  if (!audioFile) { Serial.println("[MIC] Failed to create file"); return; }

  writeWAVHeader(audioFile);
  audioFileBytes=0; writeBufFill=0; audioRecStartMs=millis(); audioRecording=true;
  i2s_zero_dma_buffer(I2S_PORT);
  Serial.printf("[MIC] Recording: %s\n", audioFilePath);
}
void audioStopRec() {
  if (!audioRecording) return;
  audioRecording = false;
  flushWriteBuf();
  if (audioFile) { finalizeWAVHeader(audioFile, audioFileBytes); audioFile.close(); }
  Serial.printf("[MIC] Saved: %s (%.1f KB, %lus)\n", audioFilePath,
    audioFileBytes/1024.0f, (unsigned long)((millis()-audioRecStartMs)/1000));
}

// ════════════════════════════════════════════════════════════════
//  PUBLIC — RECORDING TICK
// ════════════════════════════════════════════════════════════════
static int32_t i2sBuf32[1024];
static float   lpfState = 0.0f;
static float   rmsLevel = 0.0f;

static inline int16_t applyLPF(int16_t s) {
  lpfState = lpfState*(1.0f-LPF_ALPHA) + (float)s*LPF_ALPHA;
  return (int16_t)lpfState;
}
static inline void updateRMS(int16_t s) {
  rmsLevel = rmsLevel*RMS_SMOOTHING + (float)abs(s)*(1.0f-RMS_SMOOTHING);
}

void audioTick() {
  if (!micDriverInstalled) return;
  size_t bytesRead=0;
  esp_err_t err = i2s_read(I2S_PORT, i2sBuf32, sizeof(i2sBuf32), &bytesRead, pdMS_TO_TICKS(10));
  if (err!=ESP_OK || bytesRead==0) return;

  uint32_t samples = bytesRead / sizeof(int32_t);
  int32_t  vizSum  = 0;

  for (uint32_t s=0; s<samples; s++) {
    int16_t v = (int16_t)(i2sBuf32[s] >> 14);
    updateRMS(v);
    int16_t filtered = applyLPF(v);
    int16_t out;
    if (rmsLevel < NOISE_GATE_THRESHOLD) {
      out = (int16_t)(filtered >> 2);
    } else {
      int32_t b = (int32_t)(filtered * GAIN_BOOST);
      if (b> 32767) b= 32767; if (b<-32768) b=-32768;
      out = (int16_t)b;
    }
    vizSum += abs(out);
    if (audioRecording && writeBufFill < AUDIO_WRITE_BUF_SAMPLES)
      writeBuf[writeBufFill++] = out;
  }
  if (samples>0) { audioVizBuf[audioVizIdx % AUDIO_VIZ_BARS]=(int16_t)(vizSum/samples); audioVizIdx++; }
  if (audioRecording && writeBufFill >= AUDIO_WRITE_BUF_SAMPLES) flushWriteBuf();
}

// ════════════════════════════════════════════════════════════════
//  PUBLIC — PLAYBACK
// ════════════════════════════════════════════════════════════════
void audioScanFiles() {
  audioListenTotal=0; if (!sdOK) return;
  File dir=SD.open("/VOICE"); if (!dir||!dir.isDirectory()) { if(dir) dir.close(); return; }
  File entry=dir.openNextFile();
  while (entry && audioListenTotal<128) {
    if (!entry.isDirectory()) {
      const char* nm=entry.name(); const char* ext=strrchr(nm,'.');
      if (ext && strcasecmp(ext,".wav")==0) { snprintf(audioListenFiles[audioListenTotal],48,"/VOICE/%s",nm); audioListenTotal++; }
    }
    entry.close(); entry=dir.openNextFile();
  }
  dir.close();
  if (audioListenSel>=audioListenTotal && audioListenTotal>0) audioListenSel=audioListenTotal-1;
  Serial.printf("[AMP] Scanned %d WAV files\n", audioListenTotal);
}

bool audioStartPlay(const char* path) {
  if (audioPlaying) { audioPlaying=false; if(playFile) playFile.close(); wavBytesRead=0; }

  playFile = SD.open(path, FILE_READ);
  if (!playFile) { Serial.printf("[AMP] Cannot open: %s\n", path); return false; }

  WavInfo info = parseWAV(playFile);
  if (!info.valid) { Serial.println("[AMP] Bad WAV header"); playFile.close(); return false; }

  uint8_t bits = (info.bitsPerSample==8||info.bitsPerSample==32) ? 16 : (uint8_t)info.bitsPerSample;

  // ampDriverStart calls i2sKillAll internally — MIC driver will be stopped
  if (!ampDriverStart(info.sampleRate, bits, info.channels)) { playFile.close(); return false; }

  playFile.seek(info.dataOffset);
  wavDataStart=info.dataOffset; wavDataBytes=info.dataSize; wavBytesRead=0;
  audioPlaying=true; audioPlayStartMs=millis();
  uint32_t byteRate = info.sampleRate * info.channels * (bits/8);
  audioPlayDurationMs = byteRate ? (info.dataSize*1000UL/byteRate) : 0;

  Serial.printf("[AMP] Playing: %s (%luHz %ubit %uch ~%lus)\n",
    path,(unsigned long)info.sampleRate,bits,info.channels,(unsigned long)(audioPlayDurationMs/1000));
  return true;
}

void audioStopPlay() {
  if (!audioPlaying) return;
  audioPlaying = false;
  if (ampDriverInstalled) {
    i2s_zero_dma_buffer(I2S_AMP_PORT);
    delay(5);
    i2s_driver_uninstall(I2S_AMP_PORT);
    ampDriverInstalled = false;
  }
  if (playFile) playFile.close();
  wavBytesRead = 0;
  Serial.println("[AMP] Stopped — AMP driver uninstalled");
  // Restore MIC driver for the audio page
  if (!micDriverInstalled) micDriverStart();
}

void audioPlayTick() {
  if (!audioPlaying || !ampDriverInstalled) return;
  if (!playFile || wavBytesRead >= wavDataBytes) { audioStopPlay(); return; }

  uint32_t remaining = wavDataBytes - wavBytesRead;
  uint32_t toRead    = min((uint32_t)PLAY_BUF_BYTES, remaining);
  int n = playFile.read(playBuf, toRead);
  if (n<=0) { audioStopPlay(); return; }
  wavBytesRead += n;

  if (audioVolume != 1.0f) {
    int16_t* pcm = (int16_t*)playBuf;
    int count    = n / sizeof(int16_t);
    for (int i=0; i<count; i++) {
      int32_t sc = (int32_t)(pcm[i] * audioVolume);
      if (sc> 32767) sc= 32767; if (sc<-32768) sc=-32768;
      pcm[i]=(int16_t)sc;
    }
  }

  size_t written=0;
  i2s_write(I2S_AMP_PORT, playBuf, n, &written, portMAX_DELAY);
}

// ════════════════════════════════════════════════════════════════
//  PUBLIC — VOLUME + VIZ
// ════════════════════════════════════════════════════════════════
void audioSetVolume(float vol) {
  if (vol<AUDIO_VOL_MIN) vol=AUDIO_VOL_MIN;
  if (vol>AUDIO_VOL_MAX) vol=AUDIO_VOL_MAX;
  audioVolume=vol;
  Serial.printf("[AMP] Volume: %.0f%%\n", audioVolume*100.0f);
}
void audioUpdateViz() { /* updated inside audioTick() */ }
