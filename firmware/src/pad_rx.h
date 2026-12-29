// pad_rx.h — recebe o controle sem fio no relógio. Chamar pad::begin() com o Wi-Fi já ligado e ler pad::buttons().
// Serve no core 2.0.17 (o do relógio) e no 3.x.
#pragma once
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_idf_version.h>
#include "pad_proto.h"

namespace pad {
static const uint32_t LOST_MS = 200;        // sem notícia por esse tempo: solta tudo
static volatile uint16_t rawMask = 0;
static volatile uint32_t lastMs = 0, packets = 0, missed = 0;
static volatile bool seen = false;
static uint8_t lastSeq = 0, padMac[6];
static volatile uint32_t hellos = 0; static uint32_t restarts = 0;   // para entender uma falha de conexão
// Medição de atraso (só para o teste): ida e volta em microssegundos.
static volatile uint16_t pingId = 0;
static volatile bool pingOpen = false;
static volatile uint32_t pingUs = 0, rttN = 0, rttMax = 0, pingLost = 0;
static volatile uint32_t rttSum = 0;

static void handle(const uint8_t* mac, const uint8_t* data, int len) {
  if (len != (int)sizeof(PadMsg)) return;
  PadMsg m; memcpy(&m, data, sizeof m);
  if (m.magic != PAD_MAGIC) return;
  if (m.type == PAD_HELLO) {
    hellos = hellos + 1;
    if (!esp_now_is_peer_exist(mac)) {
      esp_now_peer_info_t p = {}; memcpy(p.peer_addr, mac, 6); p.channel = 0; p.ifidx = WiFi.getMode() == WIFI_MODE_AP ? WIFI_IF_AP : WIFI_IF_STA; p.encrypt = false;
      if (esp_now_add_peer(&p) != ESP_OK) return;
    }
    uint8_t ch = 0; wifi_second_chan_t s2; esp_wifi_get_channel(&ch, &s2);
    PadMsg r = {PAD_MAGIC, PAD_WELCOME, m.seq, ch};   // diz o canal certo: o controle também ouve de um canal vizinho
    esp_now_send(mac, (const uint8_t*)&r, sizeof r);
  } else if (m.type == PAD_STATE) {
    if (seen) { uint8_t gap = m.seq - lastSeq; if (gap == 0) return; if (gap < 100) missed = missed + (gap - 1); }
    memcpy(padMac, mac, 6); lastSeq = m.seq; rawMask = m.mask; lastMs = millis(); packets = packets + 1; seen = true;
  } else if (m.type == PAD_PONG && pingOpen && m.mask == pingId) {
    uint32_t d = micros() - pingUs; pingOpen = false; rttN = rttN + 1; rttSum = rttSum + d; if (d > rttMax) rttMax = d;
  }
}
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
static void onRecv(const esp_now_recv_info_t* i, const uint8_t* d, int n) { handle(i->src_addr, d, n); }
#else
static void onRecv(const uint8_t* mac, const uint8_t* d, int n) { handle(mac, d, n); }
#endif

static const uint8_t ALL[6] = {255, 255, 255, 255, 255, 255};
static wifi_interface_t ifx() { return WiFi.getMode() == WIFI_MODE_AP ? WIFI_IF_AP : WIFI_IF_STA; }
static bool begin() {
  WiFi.setSleep(WIFI_PS_NONE);              // com economia de energia ligada, o rádio dorme e perde mensagens
  if (esp_now_init() != ESP_OK || esp_now_register_recv_cb(onRecv) != ESP_OK) return false;
  esp_now_peer_info_t p = {}; memcpy(p.peer_addr, ALL, 6); p.channel = 0; p.ifidx = ifx(); p.encrypt = false;
  return esp_now_add_peer(&p) == ESP_OK;
}
// Começa do zero, como se o relógio tivesse acabado de ligar
static bool restart() { restarts++; esp_now_deinit(); return begin(); }
// O relógio também chama: o controle que está procurando aceita este convite em qualquer canal que consiga ouvir
static void call() {
  uint8_t ch = 0; wifi_second_chan_t s2; if (esp_wifi_get_channel(&ch, &s2) != ESP_OK) return;
  PadMsg r = {PAD_MAGIC, PAD_WELCOME, 0, ch}; esp_now_send(ALL, (const uint8_t*)&r, sizeof r);
}
// Garante que o rádio não voltou a dormir (reconectar no Wi-Fi pode religar a economia)
static void awake() { wifi_ps_type_t t; if (esp_wifi_get_ps(&t) == ESP_OK && t != WIFI_PS_NONE) esp_wifi_set_ps(WIFI_PS_NONE); }
static bool connected() { return seen && millis() - lastMs < 1500; }
static void ping() {                        // chamar a cada 100 ms
  if (!connected()) { pingOpen = false; return; }
  if (pingOpen) pingLost = pingLost + 1;
  pingId = pingId + 1;
  PadMsg p = {PAD_MAGIC, PAD_PING, 0, pingId}; pingUs = micros(); pingOpen = true;
  esp_now_send(padMac, (const uint8_t*)&p, sizeof p);
}
// O controle repete a cada 40 ms com botão apertado e a cada 500 ms parado.
static uint16_t buttons() { return seen && millis() - lastMs < LOST_MS ? rawMask : 0; }
}
