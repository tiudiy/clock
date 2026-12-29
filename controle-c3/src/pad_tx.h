// pad_tx.h — lado do controle: acha o relógio e manda os botões por ESP-NOW.
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "pad_proto.h"

static const uint8_t ALL[6] = {255, 255, 255, 255, 255, 255};
RTC_DATA_ATTR static uint8_t savedCh = 0;
static uint8_t clockMac[6];
static volatile uint8_t clockCh = 0;
static volatile bool welcome = false, linked = false;
static volatile int fails = 0;
static volatile bool resend = false;
static uint8_t seq = 0;

static void onRecv(const esp_now_recv_info_t* i, const uint8_t* d, int n) {
  PadMsg m; if (n != (int)sizeof m) return; memcpy(&m, d, sizeof m);
  if (m.magic != PAD_MAGIC) return;
  if (m.type == PAD_PING && linked && !memcmp(i->src_addr, clockMac, 6)) { m.type = PAD_PONG; esp_now_send(clockMac, (const uint8_t*)&m, sizeof m); return; }
  if (m.type != PAD_WELCOME || linked || welcome) return;
  memcpy(clockMac, i->src_addr, 6); clockCh = m.mask; welcome = true;
}
static void onSent(const esp_now_send_info_t*, esp_now_send_status_t s) {
  if (!linked) return;
  if (s == ESP_NOW_SEND_SUCCESS) fails = 0; else { fails = fails + 1; resend = true; }   // sem confirmação: manda de novo já
}
static void addPeer(const uint8_t* mac) {
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t p = {}; memcpy(p.peer_addr, mac, 6); p.channel = 0; p.ifidx = WIFI_IF_STA; esp_now_add_peer(&p);
}

// O relógio fica no canal do roteador, que pode mudar: pergunta canal por canal até ele responder.
static bool tryChannel(uint8_t ch) {
  esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
  for (int k = 0; k < 2; k++) {
    PadMsg h = {PAD_MAGIC, PAD_HELLO, seq, 0}; esp_now_send(ALL, (const uint8_t*)&h, sizeof h);
    for (uint32_t t = millis(); millis() - t < 25;) {
      if (welcome) {
        if (clockCh >= 1 && clockCh <= 13 && clockCh != ch) { ch = clockCh; esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE); }
        addPeer(clockMac); fails = 0; savedCh = ch; linked = true; Serial.printf("relogio no canal %d\n", ch); return true; }
      delay(1);
    }
  }
  return false;
}
static bool findClock() {
  linked = false; welcome = false;
  if (savedCh && tryChannel(savedCh)) return true;
  for (uint8_t ch = 1; ch <= 13; ch++) if (ch != savedCh && tryChannel(ch)) return true;
  return false;
}

static void padBegin() {
  WiFi.mode(WIFI_STA); WiFi.disconnect();
  esp_wifi_set_ps(WIFI_PS_NONE);
  if (esp_now_init() != ESP_OK) { delay(1000); ESP.restart(); }
  esp_now_register_recv_cb(onRecv); esp_now_register_send_cb(onSent);
  addPeer(ALL);
}

// Chamar no loop com os botões do momento: manda na hora quando muda e repete para o relógio saber que segue ligado.
static void padUpdate(uint16_t m) {
  static uint16_t sent = 0; static uint32_t lastSend = 0, lastTry = 0; static bool force = true;
  uint32_t now = millis();
  if (linked && fails >= 8) { Serial.println("perdi o relogio"); linked = false; }
  if (!linked) {
    sent = m;
    if (now - lastTry > 500 || lastTry == 0) { findClock(); lastTry = millis(); force = true; }
    return;
  }
  if (resend) { resend = false; force = true; }
  if (force || m != sent || now - lastSend >= (m ? 40u : 500u)) {
    PadMsg p = {PAD_MAGIC, PAD_STATE, ++seq, m};
    esp_now_send(clockMac, (const uint8_t*)&p, sizeof p);
    sent = m; lastSend = now; force = false;
  }
}
