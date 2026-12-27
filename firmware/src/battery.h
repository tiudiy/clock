// battery.h — carga da bateria de lítio (conector JP1), lida no IO9 por um divisor que entrega metade da tensão.
#pragma once
#include <Arduino.h>
#include "config.h"
#include "state.h"
#include "charge.h"

namespace bat {
static const float DIVISOR = 2.0f;     // manual da ES3C28P: tensão da bateria = leitura x 2
static const float SEM_BAT = 2.5f;     // abaixo disso não há bateria ligada ao pino
static int pinMv = 0;                  // última leitura no pino, em mV (média de 32 amostras)
static float volts = 0;                // tensão da bateria, suavizada
static ChargeDetector chg;             // carregando? (USB da tela ou plaquinha)
static bool usb = false;               // USB da tela ligado num computador
static const int NLOG = 1800;          // última hora, uma leitura a cada 2 s
static uint16_t hist[NLOG]; static int nLog = 0;   // bits 0-12 mV, 13 USB, 14 carregando
static int pct = -1;                   // carga estimada em %; -1 = sem leitura

// Curva típica de uma célula de lítio de 3,7 V em repouso. É estimativa: com o USB ligado a tensão sobe.
static int fromVolts(float v) {
  static const float V[] = { 3.30f, 3.50f, 3.61f, 3.69f, 3.73f, 3.77f, 3.79f, 3.82f, 3.87f, 3.95f, 4.02f, 4.11f, 4.18f };
  static const int   P[] = { 0,     3,     5,     10,    20,    30,    40,    50,    60,    70,    80,    90,    100 };
  const int n = sizeof(P) / sizeof(P[0]);
  if (v <= V[0]) return 0;
  for (int i = 1; i < n; i++) if (v < V[i]) return (int)lroundf(P[i - 1] + (P[i] - P[i - 1]) * (v - V[i - 1]) / (V[i] - V[i - 1]));
  return 100;
}
static void update() {                 // chamar no loop: lê a cada 2 s
  static uint32_t last = 0;
  if (last && millis() - last < 2000) return;
  last = millis() | 1;
  uint32_t sum = 0; for (int i = 0; i < 32; i++) sum += analogReadMilliVolts(PIN_BAT_ADC);
  pinMv = sum / 32;
  float v = pinMv * DIVISOR / 1000.0f;
  usb = HWCDC::isPlugged();
  static int lastBright = -1; if (S.bright != lastBright) { lastBright = S.bright; chg.clear(); }
  if (v < SEM_BAT) { volts = v; pct = -1; chg = ChargeDetector(); return; }
  bool was = chg.on; chg.add(v * 1000, usb);
  if (chg.on != was) Serial.printf("[bateria] %s, %.3f V, usb %d\n", chg.on ? "carregando" : "na bateria", v, usb);
  hist[nLog++ % NLOG] = (uint16_t)min(8191, (int)lroundf(v * 1000)) | (usb ? 0x2000 : 0) | (chg.on ? 0x4000 : 0);
  volts = pct < 0 ? v : volts + (v - volts) * 0.1f;
  int p = fromVolts(volts);
  if (pct < 0 || abs(p - pct) >= 2 || p == 0 || p == 100) pct = p;   // folga para o número não ficar pulando
}
static String csv() {                  // registro para conferir os limites: segundos atrás, mV, USB, carregando
  int n = min(nLog, NLOG); String o; o.reserve(n * 16 + 64); o = "# ligado ha " + String(millis() / 1000) + " s\nseg,mv,usb,carregando\n";
  for (int i = n; i > 0; i--) { uint16_t h = hist[(nLog - i) % NLOG]; o += "-" + String((i - 1) * 2) + "," + String(h & 0x1FFF) + "," + String((h >> 13) & 1) + "," + String((h >> 14) & 1) + "\n"; }
  return o;
}
}
