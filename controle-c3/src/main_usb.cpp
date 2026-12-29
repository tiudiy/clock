// Controle USB de Super Nintendo (081F:E401) sem fio, sem abrir: o ESP32-C3 lê os fios do cabo por software
// (USB de baixa velocidade) e manda os botões para o relógio por ESP-NOW.
// Ligação: vermelho no 5V, preto no G, branco (D-) no 4, verde (D+) no 3.
#include <ESP32-USB-Soft-Host.h>
#include "pad_tx.h"

static const int PIN_DP = 3, PIN_DM = 4;
static volatile uint16_t usbMask = 0;
static volatile uint32_t reports = 0;
static volatile bool plugged = false, detected = false;
static volatile uint16_t vid = 0, pid = 0;
static uint8_t raw[8];

static uint16_t decode(const uint8_t* r) {      // medido no Mac em 2026-12-29
  uint16_t m = 0;
  if (r[1] < 0x40) m |= 1;  if (r[1] > 0xC0) m |= 2;  if (r[0] < 0x40) m |= 4;  if (r[0] > 0xC0) m |= 8;
  if (r[5] & 0x20) m |= 16; if (r[5] & 0x40) m |= 32; if (r[5] & 0x10) m |= 64; if (r[5] & 0x80) m |= 128;
  if (r[6] & 0x01) m |= 256; if (r[6] & 0x02) m |= 512; if (r[6] & 0x10) m |= 1024; if (r[6] & 0x20) m |= 2048;
  return m;
}
static void onReport(uint8_t, int, int, hid_msg_t* h) {
  if (!h || h->len < 7) return;
  memcpy(raw, h->data, h->len < 8 ? h->len : 8);
  uint16_t m = decode(h->data);
  if (m != usbMask) Serial.printf("usb %03x\n", m);   // direto daqui: o loop pode estar ocupado procurando o relógio
  usbMask = m; reports = reports + 1; plugged = true;
}
static void onDetect(uint8_t, usb_dev_descriptor_t* d) { if (d) { vid = d->idVendor; pid = d->idProduct; } detected = true; plugged = true; }
static void onGone(uint8_t) { usbMask = 0; plugged = false; }

// Em repouso, um controle de baixa velocidade deixa o D- alto e o D+ baixo. Se vier ao contrário, os fios de dados estão trocados.
static int lines(int a, int b) {
  pinMode(a, INPUT_PULLDOWN); pinMode(b, INPUT_PULLDOWN); delay(2);
  int na = 0, nb = 0;
  for (int i = 0; i < 100; i++) { na += digitalRead(a); nb += digitalRead(b); delayMicroseconds(137); }
  return (na > 90 ? 2 : 0) | (nb > 90 ? 1 : 0);  // bit 1: a, bit 0: b
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  int l = 0;
  for (int i = 0; i < 40 && (l = lines(PIN_DP, PIN_DM)) != 1 && l != 2; i++) delay(50);
  bool swapped = l == 2;
  Serial.printf("fios: D+=%d D-=%d %s\n", l >> 1, l & 1, l == 1 ? "ok" : swapped ? "trocados, corrigido no programa" : "controle nao encontrado");
  padBegin();
  usb_pins_config_t pins; for (int& p : pins.pins) p = -1;
  pins.port0.dp = swapped ? PIN_DM : PIN_DP; pins.port0.dm = swapped ? PIN_DP : PIN_DM;
  USH.setOnHIDReport(onReport); USH.setOndetectCb(onDetect); USH.setOnDisconnectCb(onGone);
  if (!USH.init(pins)) Serial.println("erro ao iniciar o USB por software");
  usbNotifyOnChangeOnly(0, true);               // o controle manda a cada 10 ms; só interessa quando muda
}

void loop() {
  static uint32_t t = 0;
  if (detected) { detected = false; Serial.printf("controle %04X:%04X\n", vid, pid); }
  if (millis() - t > 2000) {
    t = millis();
    Serial.printf("usb=%d relatorios=%lu relogio=%d  %02x %02x %02x %02x %02x %02x %02x %02x\n", plugged, (unsigned long)reports, linked, raw[0], raw[1], raw[2], raw[3], raw[4], raw[5], raw[6], raw[7]);
  }
  padUpdate(usbMask);
  delay(1);
}
