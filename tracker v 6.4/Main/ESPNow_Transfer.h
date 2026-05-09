#ifndef ESPNOW_TRANSFER_H
#define ESPNOW_TRANSFER_H

// ════════════════════════════════════════════════════════════════
//  ESP-NOW FILE TRANSFER  — ESPNow_Transfer.h
//  Sender side: SD file browser + chunked ESP-NOW delivery
//
//  Architecture:
//    • WiFi mode: AP+STA hybrid (WiFi.mode(WIFI_AP_STA))
//      — SoftAP extends ESP-NOW range by acting as relay anchor
//      — SoftAP SSID: "TRACKER_ENW"  PSK: "12345678"
//    • ESP-NOW channel: channel 1 (fixed, must match receiver)
//    • Chunk size: 200 bytes (safe under 250-byte ESP-NOW limit)
//    • Protocol: ACK per chunk — sender waits ENW_ACK_TIMEOUT_MS
//      before retry. Max retries = ENW_MAX_RETRY
//    • Receiver MAC: stored in enwReceiverMAC[6]
//      Set manually or via beacon scan (see enwScanForPeer())
//
//  Packet structure (raw ESP-NOW payload, max 250 bytes):
//    Byte 0    : packet type
//                  0x01 = HANDSHAKE  (sender → receiver, no data)
//                  0x02 = HANDSHAKE_ACK (receiver → sender)
//                  0x03 = FILE_META  (filename + total size)
//                  0x04 = FILE_META_ACK
//                  0x05 = CHUNK      (chunk index + data)
//                  0x06 = CHUNK_ACK  (echo chunk index)
//                  0x07 = DONE       (end of file marker)
//                  0x08 = DONE_ACK
//                  0x09 = ABORT
//    Bytes 1-3 : chunk index (uint24, little-endian) for CHUNK/ACK
//    Bytes 4+  : payload
//
//  FILE_META payload (after byte 0):
//    char[32]  : filename (null-terminated)
//    uint32_t  : total file size in bytes
//
//  CHUNK payload (after bytes 0-3):
//    uint8_t[N]: raw file bytes (N = 1..200)
//
//  Both sender and receiver share the same channel and must be
//  paired before transfer. Call enwScanForPeer() or hard-code MAC.
// ════════════════════════════════════════════════════════════════

#include "GlobalDefs.h"
#include <esp_now.h>
#include <WiFi.h>
#include <SD.h>

// ── Tuning constants ──────────────────────────────────────────────
#define ENW_CHUNK_SIZE      200      // bytes per ESP-NOW data packet
#define ENW_ACK_TIMEOUT_MS  400      // ms to wait for chunk ACK
#define ENW_MAX_RETRY       5        // retries before ENW_ERROR
#define ENW_WIFI_CHANNEL    1        // must match receiver
#define ENW_AP_SSID         "TRACKER_ENW"
#define ENW_AP_PSK          "12345678"
#define ENW_SCAN_DURATION   3000     // ms to scan for peer beacon

// ── Lifecycle ─────────────────────────────────────────────────────
void enwEnter();           // init WiFi AP+STA + ESP-NOW, scan SD files
void enwLeave();           // stop ESP-NOW, tear down WiFi AP, free state
void enwTick();            // call from loop() while in MODE_ESPNOW

// ── Navigation (called from handleButtons) ─────────────────────
void enwNavigate(int8_t step);   // PREV(-1) / NEXT(+1) in file browser
void enwSelectAction();           // SEL short press: enter dir or queue send

// ── Internal transfer API ─────────────────────────────────────────
void enwScanFiles(const char* path);  // populate enwFiles[] from SD
void enwScanForPeer();                // broadcast beacon, wait for ACK MAC
void enwStartSend(const char* fullPath);
void enwAbort();

// ── ESP-NOW callbacks (registered internally, do not call directly)
void enwOnSent(const uint8_t* mac, esp_now_send_status_t status);
void enwOnRecv(const uint8_t* mac, const uint8_t* data, int len);

// ── Draw functions (called from Pages.cpp drawENWPage) ────────────
void drawENWPage();      // dispatcher → drawENWBrowser or drawENWSend
void drawENWBrowser();   // SD file list with scrollable cursor
void drawENWSend();      // transfer progress bar + status

#endif // ESPNOW_TRANSFER_H
