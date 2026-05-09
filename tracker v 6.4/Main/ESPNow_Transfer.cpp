// ════════════════════════════════════════════════════════════════
//  ESPNow_Transfer.cpp — Sender side ESP-NOW file transfer
//  GPS + IMU + HEALTH TRACKER  (MD IBRAHIM)
// ════════════════════════════════════════════════════════════════

#include "ESPNow_Transfer.h"
#include "GlobalDefs.h"
#include "Pages.h"

// ════════════════════════════════════════════════════════════════
//  GLOBALS  (definitions — externs declared in GlobalDefs.h)
// ════════════════════════════════════════════════════════════════
uint8_t  enwPage          = ENW_PAGE_BROWSE;
uint8_t  enwState         = ENW_IDLE;
ENWFile  enwFiles[ENW_MAX_FILES];
uint8_t  enwFileCnt       = 0;
uint8_t  enwFileIdx       = 0;
char     enwCurrentPath[ENW_MAX_PATH] = "/";
uint32_t enwBytesSent     = 0;
uint32_t enwBytesTotal    = 0;
uint8_t  enwProgress      = 0;
char     enwStatusMsg[48] = "Ready";
bool     enwPeerFound     = false;
uint8_t  enwReceiverMAC[6] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF}; // broadcast default

// ── Internal transfer state ────────────────────────────────────
static File       _sendFile;
static char       _sendPath[ENW_MAX_PATH];
static uint32_t   _chunkIdx      = 0;
static uint32_t   _totalChunks   = 0;
static uint8_t    _retryCount    = 0;
static uint32_t   _ackWaitStart  = 0;
static bool       _waitingAck    = false;
static bool       _enwInitDone   = false;
static bool       _ackReceived   = false;

// ════════════════════════════════════════════════════════════════
//  ESP-NOW CALLBACKS
// ════════════════════════════════════════════════════════════════

void enwOnSent(const uint8_t* mac, esp_now_send_status_t status) {
  // Delivery layer confirm — actual ACK comes via enwOnRecv
  if (status != ESP_NOW_SEND_SUCCESS) {
    Serial.println("[ENW] Send failed at PHY layer");
  }
}

void enwOnRecv(const esp_now_recv_info* info, const uint8_t* data, int len) {
  if (!info || len < 1) return;
  const uint8_t* mac = info->src_addr;
  uint8_t pktType = data[0];

  switch (pktType) {
    case 0x02:  // HANDSHAKE_ACK — peer confirmed
      memcpy(enwReceiverMAC, mac, 6);
      enwPeerFound = true;
      snprintf(enwStatusMsg, sizeof(enwStatusMsg),
               "Peer: %02X:%02X:%02X", mac[3], mac[4], mac[5]);
      Serial.printf("[ENW] Peer found: %02X:%02X:%02X:%02X:%02X:%02X\n",
                    mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
      break;

    case 0x04:  // FILE_META_ACK
      if (enwState == ENW_SENDING) {
        _chunkIdx    = 0;
        _waitingAck  = false;
        _ackReceived = true;
        Serial.println("[ENW] META ACK — starting chunks");
      }
      break;

    case 0x06:  // CHUNK_ACK
      if (len >= 4 && enwState == ENW_SENDING) {
        uint32_t ackIdx = (uint32_t)data[1]
                        | ((uint32_t)data[2] << 8)
                        | ((uint32_t)data[3] << 16);
        if (ackIdx == _chunkIdx) {
          _chunkIdx++;
          _waitingAck  = false;
          _ackReceived = true;
          _retryCount  = 0;
          enwBytesSent = _chunkIdx * ENW_CHUNK_SIZE;
          if (enwBytesSent > enwBytesTotal) enwBytesSent = enwBytesTotal;
          enwProgress  = (uint8_t)((enwBytesSent * 100UL) / (enwBytesTotal + 1));
          snprintf(enwStatusMsg, sizeof(enwStatusMsg),
                   "Sent %lu/%lu B", enwBytesSent, enwBytesTotal);
        }
      }
      break;

    case 0x08:  // DONE_ACK
      enwState    = ENW_DONE;
      _waitingAck = false;
      enwProgress = 100;
      snprintf(enwStatusMsg, sizeof(enwStatusMsg), "Transfer complete!");
      if (_sendFile) _sendFile.close();
      Serial.println("[ENW] Transfer complete");
      break;

    case 0x09:  // ABORT from receiver
      enwAbort();
      snprintf(enwStatusMsg, sizeof(enwStatusMsg), "Aborted by receiver");
      break;
  }
}

// ════════════════════════════════════════════════════════════════
//  LIFECYCLE
// ════════════════════════════════════════════════════════════════

void enwEnter() {
  Serial.println("[ENW] Enter");
  enwPage    = ENW_PAGE_BROWSE;
  enwState   = ENW_IDLE;
  enwProgress = 0;
  snprintf(enwStatusMsg, sizeof(enwStatusMsg), "Ready");

  // WiFi AP+STA hybrid — extends ESP-NOW range
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(ENW_AP_SSID, ENW_AP_PSK, ENW_WIFI_CHANNEL);
  Serial.printf("[ENW] SoftAP up: %s  ch%d\n", ENW_AP_SSID, ENW_WIFI_CHANNEL);

  if (esp_now_init() != ESP_OK) {
    Serial.println("[ENW] esp_now_init FAILED");
    snprintf(enwStatusMsg, sizeof(enwStatusMsg), "ESP-NOW init failed");
    enwState = ENW_ERROR;
    return;
  }

  esp_now_register_send_cb(enwOnSent);
  esp_now_register_recv_cb(enwOnRecv);
  _enwInitDone = true;

  // Add broadcast peer (used for HANDSHAKE scan)
  esp_now_peer_info_t peer = {};
  memset(peer.peer_addr, 0xFF, 6);
  peer.channel = ENW_WIFI_CHANNEL;
  peer.encrypt = false;
  if (!esp_now_is_peer_exist(peer.peer_addr)) {
    esp_now_add_peer(&peer);
  }

  enwScanFiles("/");
  Serial.printf("[ENW] Found %d items in /\n", enwFileCnt);
}

void enwLeave() {
  Serial.println("[ENW] Leave");
  if (_sendFile) _sendFile.close();
  if (_enwInitDone) {
    esp_now_deinit();
    _enwInitDone = false;
  }
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  enwState    = ENW_IDLE;
  enwPeerFound = false;
}

// ════════════════════════════════════════════════════════════════
//  FILE BROWSER
// ════════════════════════════════════════════════════════════════

void enwScanFiles(const char* path) {
  strncpy(enwCurrentPath, path, ENW_MAX_PATH - 1);
  enwCurrentPath[ENW_MAX_PATH - 1] = '\0';
  enwFileCnt = 0;
  enwFileIdx = 0;

  File dir = SD.open(path);
  if (!dir || !dir.isDirectory()) {
    Serial.printf("[ENW] Cannot open: %s\n", path);
    return;
  }

  // Add ".." back entry (not for root)
  if (strcmp(path, "/") != 0) {
    strncpy(enwFiles[enwFileCnt].name, "..", 63);
    enwFiles[enwFileCnt].size  = 0;
    enwFiles[enwFileCnt].isDir = true;
    enwFileCnt++;
  }

  while (enwFileCnt < ENW_MAX_FILES) {
    File entry = dir.openNextFile();
    if (!entry) break;
    const char* n = entry.name();
    if (n[0] == '.' || n[0] == '$') { entry.close(); continue; }
    strncpy(enwFiles[enwFileCnt].name, n, 63);
    enwFiles[enwFileCnt].name[63] = '\0';
    enwFiles[enwFileCnt].size     = entry.isDirectory() ? 0 : entry.size();
    enwFiles[enwFileCnt].isDir    = entry.isDirectory();
    enwFileCnt++;
    entry.close();
  }
  dir.close();
  Serial.printf("[ENW] Scanned %d items in %s\n", enwFileCnt, path);
}

void enwNavigate(int8_t step) {
  if (enwPage == ENW_PAGE_BROWSE) {
    if (enwFileCnt == 0) return;
    enwFileIdx = (enwFileIdx + enwFileCnt + step) % enwFileCnt;
    ftrDirty = hdrDirty = true;
  } else if (enwPage == ENW_PAGE_SEND) {
    // PREV on send page = back to browser (only if idle/done/error)
    if (step == -1 && enwState != ENW_SENDING) {
      enwPage  = ENW_PAGE_BROWSE;
      enwState = ENW_IDLE;
      ftrDirty = hdrDirty = true;
    }
  }
}

void enwSelectAction() {
  if (enwPage == ENW_PAGE_BROWSE) {
    if (enwFileCnt == 0) return;
    ENWFile* f = &enwFiles[enwFileIdx];

    if (f->isDir) {
      // Navigate into directory (or back to parent)
      if (strcmp(f->name, "..") == 0) {
        // Go up one level
        char parent[ENW_MAX_PATH];
        strncpy(parent, enwCurrentPath, ENW_MAX_PATH - 1);
        // Strip trailing slash then find last slash
        int len = strlen(parent);
        if (len > 1 && parent[len - 1] == '/') parent[--len] = '\0';
        char* last = strrchr(parent, '/');
        if (last && last != parent) { *last = '\0'; } else { parent[0] = '/'; parent[1] = '\0'; }
        enwScanFiles(parent);
      } else {
        char newPath[ENW_MAX_PATH];
        int plen = strlen(enwCurrentPath);
        if (enwCurrentPath[plen - 1] == '/') {
          snprintf(newPath, ENW_MAX_PATH, "%s%s/", enwCurrentPath, f->name);
        } else {
          snprintf(newPath, ENW_MAX_PATH, "%s/%s/", enwCurrentPath, f->name);
        }
        enwScanFiles(newPath);
      }
    } else {
      // File selected — queue for send
      char fullPath[ENW_MAX_PATH];
      int plen = strlen(enwCurrentPath);
      if (enwCurrentPath[plen - 1] == '/') {
        snprintf(fullPath, ENW_MAX_PATH, "%s%s", enwCurrentPath, f->name);
      } else {
        snprintf(fullPath, ENW_MAX_PATH, "%s/%s", enwCurrentPath, f->name);
      }
      enwPage = ENW_PAGE_SEND;
      enwStartSend(fullPath);
    }
  } else if (enwPage == ENW_PAGE_SEND) {
    // SEL on send page: if done/error, go back; if idle, retry
    if (enwState == ENW_DONE || enwState == ENW_ERROR) {
      enwPage  = ENW_PAGE_BROWSE;
      enwState = ENW_IDLE;
    } else if (enwState == ENW_IDLE) {
      enwStartSend(_sendPath);
    }
  }
  ftrDirty = hdrDirty = true;
}

// ════════════════════════════════════════════════════════════════
//  PEER SCAN  (broadcast HANDSHAKE, wait for HANDSHAKE_ACK)
// ════════════════════════════════════════════════════════════════

void enwScanForPeer() {
  enwPeerFound = false;
  uint8_t bcast[6] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
  uint8_t pkt[1] = {0x01}; // HANDSHAKE
  snprintf(enwStatusMsg, sizeof(enwStatusMsg), "Scanning for peer...");
  enwState = ENW_SCANNING;
  uint32_t t0 = millis();
  while (!enwPeerFound && (millis() - t0) < ENW_SCAN_DURATION) {
    esp_now_send(bcast, pkt, 1);
    delay(200);
  }
  if (!enwPeerFound) {
    snprintf(enwStatusMsg, sizeof(enwStatusMsg), "No peer found");
    enwState = ENW_ERROR;
  } else {
    enwState = ENW_IDLE;
  }
}

// ════════════════════════════════════════════════════════════════
//  TRANSFER
// ════════════════════════════════════════════════════════════════

void enwStartSend(const char* fullPath) {
  strncpy(_sendPath, fullPath, ENW_MAX_PATH - 1);
  _sendPath[ENW_MAX_PATH - 1] = '\0';

  snprintf(enwStatusMsg, sizeof(enwStatusMsg), "Connecting...");
  enwBytesSent = 0;
  enwProgress  = 0;

  // Ensure peer is known — scan if not
  if (!enwPeerFound) {
    enwScanForPeer();
    if (!enwPeerFound) return;
  }

  // Add unicast peer
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, enwReceiverMAC, 6);
  peer.channel = ENW_WIFI_CHANNEL;
  peer.encrypt = false;
  if (!esp_now_is_peer_exist(enwReceiverMAC)) {
    esp_now_add_peer(&peer);
  }

  // Open file
  _sendFile = SD.open(fullPath, FILE_READ);
  if (!_sendFile) {
    snprintf(enwStatusMsg, sizeof(enwStatusMsg), "File open error");
    enwState = ENW_ERROR;
    return;
  }
  enwBytesTotal = _sendFile.size();
  _totalChunks  = (enwBytesTotal + ENW_CHUNK_SIZE - 1) / ENW_CHUNK_SIZE;
  _chunkIdx     = 0;
  _retryCount   = 0;
  _waitingAck   = false;
  _ackReceived  = false;

  // Send FILE_META packet
  // Format: [0x03][filename 32B][size 4B]
  uint8_t meta[37];
  meta[0] = 0x03;
  const char* fname = strrchr(fullPath, '/');
  fname = fname ? fname + 1 : fullPath;
  memset(meta + 1, 0, 32);
  strncpy((char*)(meta + 1), fname, 31);
  uint32_t sz = enwBytesTotal;
  memcpy(meta + 33, &sz, 4);
  esp_now_send(enwReceiverMAC, meta, 37);

  _waitingAck    = true;
  _ackWaitStart  = millis();
  enwState       = ENW_SENDING;
  snprintf(enwStatusMsg, sizeof(enwStatusMsg), "Sending meta...");
  Serial.printf("[ENW] Start send: %s  %lu B  %lu chunks\n",
                fullPath, enwBytesTotal, _totalChunks);
}

void enwAbort() {
  if (_sendFile) _sendFile.close();
  uint8_t pkt[1] = {0x09};
  if (enwPeerFound) esp_now_send(enwReceiverMAC, pkt, 1);
  enwState    = ENW_IDLE;
  _waitingAck = false;
  snprintf(enwStatusMsg, sizeof(enwStatusMsg), "Aborted");
}

// ════════════════════════════════════════════════════════════════
//  TICK  — state machine, call from loop()
// ════════════════════════════════════════════════════════════════

void enwTick() {
  if (enwState != ENW_SENDING) return;

  // Handle ACK timeout / retry
  if (_waitingAck) {
    if (millis() - _ackWaitStart > ENW_ACK_TIMEOUT_MS) {
      _retryCount++;
      if (_retryCount > ENW_MAX_RETRY) {
        snprintf(enwStatusMsg, sizeof(enwStatusMsg), "Timeout - failed");
        enwAbort();
        enwState = ENW_ERROR;
        return;
      }
      snprintf(enwStatusMsg, sizeof(enwStatusMsg),
               "Retry %d/%d...", _retryCount, ENW_MAX_RETRY);
      _waitingAck   = false; // will re-send below
      _ackReceived  = false;
    } else {
      return; // still waiting
    }
  }

  // All chunks sent — send DONE
  if (_chunkIdx >= _totalChunks) {
    uint8_t pkt[1] = {0x07};
    esp_now_send(enwReceiverMAC, pkt, 1);
    _waitingAck   = true;
    _ackWaitStart = millis();
    snprintf(enwStatusMsg, sizeof(enwStatusMsg), "Finalising...");
    return;
  }

  // Seek to current chunk position and read
  uint32_t seekPos = _chunkIdx * ENW_CHUNK_SIZE;
  _sendFile.seek(seekPos);

  uint8_t buf[4 + ENW_CHUNK_SIZE];
  buf[0] = 0x05; // CHUNK
  buf[1] = (uint8_t)(_chunkIdx & 0xFF);
  buf[2] = (uint8_t)((_chunkIdx >> 8) & 0xFF);
  buf[3] = (uint8_t)((_chunkIdx >> 16) & 0xFF);

  int rd = _sendFile.read(buf + 4, ENW_CHUNK_SIZE);
  if (rd <= 0) {
    // Unexpected EOF
    snprintf(enwStatusMsg, sizeof(enwStatusMsg), "Read error");
    enwAbort();
    enwState = ENW_ERROR;
    return;
  }

  esp_now_send(enwReceiverMAC, buf, 4 + rd);
  _waitingAck   = true;
  _ackWaitStart = millis();
}

// ════════════════════════════════════════════════════════════════
//  DRAW — FILE BROWSER
// ════════════════════════════════════════════════════════════════

void drawENWBrowser() {
  // Header info bar
  GFX->setTextDatum(ML_DATUM);
  GFX->setTextColor(C_ENW_ACC, C_BG);
  GFX->setTextSize(1);
  // Path display (truncated)
  char pathDisp[28];
  strncpy(pathDisp, enwCurrentPath, 27);
  pathDisp[27] = '\0';
  GFX->drawString(pathDisp, 4, 8);

  // Peer status indicator
  GFX->setTextDatum(MR_DATUM);
  if (enwPeerFound) {
    GFX->setTextColor(C_GREEN, C_BG);
    GFX->drawString("PEER OK", SCR_W - 4, 8);
  } else {
    GFX->setTextColor(C_RED, C_BG);
    GFX->drawString("NO PEER", SCR_W - 4, 8);
  }

  GFX->drawFastHLine(0, 18, SCR_W, C_ENW_ACC);

  if (enwFileCnt == 0) {
    GFX->setTextDatum(MC_DATUM);
    GFX->setTextColor(C_DIM, C_BG);
    GFX->drawString("Empty folder", SCR_W / 2, BODY_H / 2);
    return;
  }

  // Visible window: show up to 7 rows
  const int ROW_H  = 22;
  const int ROWS   = 7;
  int startIdx = 0;
  if ((int)enwFileIdx >= ROWS) startIdx = enwFileIdx - ROWS + 1;

  for (int r = 0; r < ROWS; r++) {
    int fi = startIdx + r;
    if (fi >= enwFileCnt) break;

    int ry = 22 + r * ROW_H;
    bool sel = (fi == enwFileIdx);

    uint16_t rowBg = sel ? C_ENW_ACC : C_CARD;
    uint16_t rowFg = sel ? C_BG      : C_WHITE;

    GFX->fillRect(2, ry, SCR_W - 4, ROW_H - 2, rowBg);
    if (sel) GFX->drawRect(2, ry, SCR_W - 4, ROW_H - 2, C_WHITE);

    // Type indicator
    GFX->setTextDatum(ML_DATUM);
    GFX->setTextColor(sel ? C_BG : C_ENW_ACC, rowBg);
    GFX->setTextSize(1);
    GFX->drawString(enwFiles[fi].isDir ? "[D]" : "[F]", 6, ry + ROW_H / 2);

    // Filename
    char nameBuf[24];
    strncpy(nameBuf, enwFiles[fi].name, 23);
    nameBuf[23] = '\0';
    GFX->setTextColor(rowFg, rowBg);
    GFX->drawString(nameBuf, 34, ry + ROW_H / 2);

    // File size (right-align)
    if (!enwFiles[fi].isDir) {
      char sizeBuf[12];
      uint32_t sz = enwFiles[fi].size;
      if (sz < 1024) {
        snprintf(sizeBuf, sizeof(sizeBuf), "%luB", sz);
      } else if (sz < 1048576UL) {
        snprintf(sizeBuf, sizeof(sizeBuf), "%luK", sz / 1024);
      } else {
        snprintf(sizeBuf, sizeof(sizeBuf), "%luM", sz / 1048576UL);
      }
      GFX->setTextDatum(MR_DATUM);
      GFX->setTextColor(sel ? C_BG : C_DIM, rowBg);
      GFX->drawString(sizeBuf, SCR_W - 6, ry + ROW_H / 2);
    }
  }

  // Scroll indicator
  if (enwFileCnt > ROWS) {
    int barH   = (BODY_H - 22) * ROWS / enwFileCnt;
    int barY   = 22 + (BODY_H - 22) * startIdx / enwFileCnt;
    GFX->fillRect(SCR_W - 3, 22, 3, BODY_H - 22, C_CARD);
    GFX->fillRect(SCR_W - 3, barY, 3, barH, C_ENW_ACC);
  }
}

// ════════════════════════════════════════════════════════════════
//  DRAW — SEND PROGRESS
// ════════════════════════════════════════════════════════════════

void drawENWSend() {
  int cx = SCR_W / 2;

  // File name
  GFX->setTextDatum(MC_DATUM);
  GFX->setTextColor(C_WHITE, C_BG);
  GFX->setTextSize(1);
  const char* fname = strrchr(_sendPath, '/');
  fname = fname ? fname + 1 : _sendPath;
  char fdisp[26];
  strncpy(fdisp, fname, 25);
  fdisp[25] = '\0';
  GFX->drawString(fdisp, cx, 20);

  // State label
  const char* stLabel = (enwState == ENW_IDLE)     ? "IDLE"      :
                        (enwState == ENW_SCANNING)  ? "SCANNING"  :
                        (enwState == ENW_SENDING)   ? "SENDING"   :
                        (enwState == ENW_DONE)      ? "DONE"      :
                                                      "ERROR";
  uint16_t stColor    = (enwState == ENW_DONE)  ? C_GREEN  :
                        (enwState == ENW_ERROR) ? C_RED    : C_ENW_ACC;
  GFX->setTextColor(stColor, C_BG);
  GFX->drawString(stLabel, cx, 42);

  // Progress bar background
  int barX = 16;
  int barY = 65;
  int barW = SCR_W - 32;
  int barH = 20;
  GFX->fillRoundRect(barX, barY, barW, barH, 6, C_CARD);
  GFX->drawRoundRect(barX, barY, barW, barH, 6, C_ENW_ACC);

  // Progress fill
  int fillW = (barW - 4) * enwProgress / 100;
  if (fillW > 0) {
    GFX->fillRoundRect(barX + 2, barY + 2, fillW, barH - 4, 4, C_ENW_ACC);
  }

  // Percent text
  char pct[8];
  snprintf(pct, sizeof(pct), "%d%%", enwProgress);
  GFX->setTextColor(C_WHITE, C_BG);
  GFX->drawString(pct, cx, barY + barH + 14);

  // Bytes transferred
  char byteBuf[32];
  snprintf(byteBuf, sizeof(byteBuf), "%lu / %lu B", enwBytesSent, enwBytesTotal);
  GFX->setTextColor(C_DIM, C_BG);
  GFX->drawString(byteBuf, cx, barY + barH + 30);

  // Status message
  GFX->setTextColor(C_WHITE, C_BG);
  GFX->drawString(enwStatusMsg, cx, barY + barH + 52);

  // Peer MAC
  char macBuf[24];
  snprintf(macBuf, sizeof(macBuf), "%02X:%02X:%02X:%02X:%02X:%02X",
           enwReceiverMAC[0], enwReceiverMAC[1], enwReceiverMAC[2],
           enwReceiverMAC[3], enwReceiverMAC[4], enwReceiverMAC[5]);
  GFX->setTextColor(C_DIM, C_BG);
  GFX->drawString(macBuf, cx, BODY_H - 20);

  // Hint
  if (enwState == ENW_DONE || enwState == ENW_ERROR) {
    GFX->setTextColor(C_ENW_ACC, C_BG);
    GFX->drawString("SEL = back to browser", cx, BODY_H - 6);
  }
}

// ════════════════════════════════════════════════════════════════
//  DRAW DISPATCHER
// ════════════════════════════════════════════════════════════════

void drawENWPage() {
  if (enwPage == ENW_PAGE_BROWSE) {
    drawENWBrowser();
  } else {
    drawENWSend();
  }
}
