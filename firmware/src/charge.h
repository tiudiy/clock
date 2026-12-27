// charge.h — percebe se a bateria está carregando, sem fio extra. Não depende do Arduino (dá para testar no PC).
// 1) USB da tela ligado num computador: a placa vê o cabo, é certeza.
// 2) Tomada ou plaquinha de carga: só a tensão conta. Ligar dá um degrau para cima, desligar dá um para baixo,
//    e a tendência de 20 minutos confirma ou corrige.
#pragma once
#include <math.h>

struct ChargeDetector {
  // Limites em mV na bateria, uma amostra a cada 2 s. Valores estimados: ajustar com o registro de /api/bat.
  static constexpr float UP = 24, DOWN = 24, USB_DROP = 10, BUMP = 9, RISE = 5, FLAT = 1, NEAR_FULL = 4150;
  bool on = false;
  void clear() { n = 0; clearTrend(); }                      // o consumo mudou de propósito (brilho): recomeça a comparação
  void add(float mv, bool usb) {
    if (!usb && wasUsb) { pend = 8; base = n >= 4 ? mean(n - 4, 4) : mv; }
    if (usb != wasUsb) { n = 0; clearTrend(); }
    wasUsb = usb;
    if (n == 11) { for (int i = 1; i < 11; i++) b[i - 1] = b[i]; n = 10; }
    b[n++] = mv;
    if (usb) { on = true; pend = 0; return; }
    if (pend) { if (--pend == 0) { if (base - mean(n - 4, 4) >= USB_DROP) on = false; n = 0; clearTrend(); } return; }   // sem queda: o Mac dormiu, mas segue carregando
    if (n == 11) {
      float d = mean(7, 4) - mean(0, 4);
      if (d >= UP) { on = true; clear(); return; }
      if (d <= -DOWN) { on = false; clear(); return; }
      if (fabsf(d) >= BUMP) { clearTrend(); return; }        // consumo mudou (som, tela): a tendência só vale sem saltos
    }
    sum += mv; if (++ns < 30) return;                        // média de 1 minuto
    if (nm == 20) { for (int i = 1; i < 20; i++) m[i - 1] = m[i]; nm = 19; }
    m[nm++] = sum / ns; sum = 0; ns = 0;
    if (nm < 20) return;
    float a = 0, z = 0; for (int i = 0; i < 5; i++) { a += m[i]; z += m[15 + i]; }
    float t = (z - a) / 5;
    if (t >= RISE) on = true; else if (t < FLAT && z / 5 < NEAR_FULL) on = false;
  }
 private:
  float b[11] = {0}, m[20] = {0}, sum = 0, base = 0; int n = 0, nm = 0, ns = 0, pend = 0; bool wasUsb = false;
  void clearTrend() { nm = 0; ns = 0; sum = 0; }
  float mean(int i, int k) const { float s = 0; for (int j = 0; j < k; j++) s += b[i + j]; return s / k; }
};
