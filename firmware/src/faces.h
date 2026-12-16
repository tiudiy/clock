// faces.h — os outros mostradores: Paisagem, Neon, Analógico, Retrô e Palavras.
// Todos usam a paisagem viva (scene.h) ou o tema, e mostram a hora grande e fácil de ler.
#pragma once
#include "state.h"
#include "scene.h"

namespace faces {

static const int N = 6;
static const char* NAMES[N] = { "Construtor", "Grande", "Neon", "Analogico", "Retro", "Palavras" };
static const uint8_t SEG[10] = { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f };

// Segmento em forma de hexágono, de (x0,y0) a (x1,y1), espessura t
static void hexSeg(LGFX_Sprite& s, float x0, float y0, float x1, float y1, float t, uint16_t c) {
  float h = t / 2;
  if (y0 == y1) {
    s.fillTriangle(x0, y0, x0 + h, y0 - h, x0 + h, y0 + h, c); s.fillTriangle(x1, y1, x1 - h, y1 - h, x1 - h, y1 + h, c);
    s.fillRect(x0 + h, y0 - h, x1 - x0 - t + 1, t, c);
  } else {
    s.fillTriangle(x0, y0, x0 - h, y0 + h, x0 + h, y0 + h, c); s.fillTriangle(x1, y1, x1 - h, y1 - h, x1 + h, y1 - h, c);
    s.fillRect(x0 - h, y0 + h, t, y1 - y0 - t + 1, c);
  }
}
// Dígito de 7 segmentos (w x h), espessura t. off = cor dos segmentos apagados (0 = não desenha)
static void digit(LGFX_Sprite& s, float x, float y, float w, float h, float t, int d, uint16_t on, uint16_t off = 0, float slant = 0) {
  if (d < 0) return;
  float g = 1.2f, m = y + h / 2, sl = slant;
  float X[7][4] = {
    { x + g + sl, y, x + w - g + sl, y }, { x + w + sl, y + g, x + w + sl / 2, m - g }, { x + w + sl / 2, m + g, x + w, y + h - g },
    { x + g, y + h, x + w - g, y + h }, { x, m + g, x, y + h - g }, { x + sl / 2, y + g, x + sl / 2, m - g }, { x + g + sl / 2, m, x + w - g + sl / 2, m } };
  for (int i = 0; i < 7; i++) {
    bool lit = (SEG[d] >> i) & 1; if (!lit && !off) continue;
    float x0 = X[i][0], y0 = X[i][1], x1 = X[i][2], y1 = X[i][3];
    if (y0 != y1) { x0 = x1 = (x0 + x1) / 2; }   // segmentos verticais retos (inclinação só desloca)
    hexSeg(s, x0, y0, x1, y1, t, lit ? on : off);
  }
}
static int hour12(int h) { return S.h24 ? h : (h % 12 ? h % 12 : 12); }

// Hora grande em 7 segmentos com sombra, centrada em cx
static void bigTime(LGFX_Sprite& s, int cx, int y, int dw, int dh, int t, uint16_t col, uint16_t off, bool shadow, bool glow = false) {
  int h = hour12(NOW.tm_hour), gap = dw / 3, colW = t + 6;
  int total = dw * 4 + gap * 3 + colW + gap / 2; int x = cx - total / 2;
  int ds[4] = { h / 10, h % 10, NOW.tm_min / 10, NOW.tm_min % 10 }; if (!S.h24 && ds[0] == 0) ds[0] = -1;
  int xs[4] = { x, x + dw + gap, x + 2 * dw + 2 * gap + colW + gap / 2, x + 3 * dw + 3 * gap + colW + gap / 2 };
  for (int i = 0; i < 4; i++) {
    if (glow) { digit(s, xs[i], y, dw, dh, t + 6, ds[i], mix565(col, P.bgTop, 0.82f)); digit(s, xs[i], y, dw, dh, t + 3, ds[i], mix565(col, P.bgTop, 0.6f)); }
    if (shadow) digit(s, xs[i] + 3, y + 3, dw, dh, t, ds[i], 0x0000);
    digit(s, xs[i], y, dw, dh, t, ds[i], col, off);
    if (glow) digit(s, xs[i], y, dw, dh, max(2, t / 3), ds[i], mix565(col, 0xFFFF, 0.6f));
  }
  bool on = (millis() % 1000) < 600; int ccx = (x + 2 * dw + gap + xs[2]) / 2;
  uint16_t cc = on ? col : mix565(col, 0x0000, 0.6f);
  if (shadow) { s.fillCircle(ccx + 3, y + dh * 0.3f + 3, t * 0.55f, 0x0000); s.fillCircle(ccx + 3, y + dh * 0.7f + 3, t * 0.55f, 0x0000); }
  s.fillCircle(ccx, y + dh * 0.3f, t * 0.55f, cc); s.fillCircle(ccx, y + dh * 0.7f, t * 0.55f, cc);
}
static String wxName() { String k = wxKind(); return k == "rain" ? "chuva" : k == "snow" ? "neve" : k == "storm" ? "tempestade" : k == "cloud" ? (W.fog ? "neblina" : "nublado") : scene::isNight() ? "ceu limpo" : "ensolarado"; }
static String dateLong() { static const char* DL[] = { "domingo", "segunda", "terca", "quarta", "quinta", "sexta", "sabado" }; static const char* ML[] = { "janeiro", "fevereiro", "marco", "abril", "maio", "junho", "julho", "agosto", "setembro", "outubro", "novembro", "dezembro" }; return String(DL[NOW.tm_wday]) + ", " + NOW.tm_mday + " de " + ML[NOW.tm_mon]; }

// Ícone simples do clima
static void wxIconK(LGFX_Sprite& s, int x, int y, int r, const String& k, bool night);
static void wxIcon(LGFX_Sprite& s, int x, int y, int r, uint16_t c) { wxIconK(s, x, y, r, wxKind(), scene::isNight()); }
static void wxIconK(LGFX_Sprite& s, int x, int y, int r, const String& k, bool night) {
  if (k == "clear") { if (night) { s.fillCircle(x, y, r, C(0xeef1ff)); s.fillCircle(x + r / 2, y - r / 3, r, P.bgTop); } else { s.fillCircle(x, y, r * 0.6f, C(0xffd23c)); for (int i = 0; i < 8; i++) { float a = i * 0.785f; s.drawWideLine(x + cosf(a) * r * 0.8f, y + sinf(a) * r * 0.8f, x + cosf(a) * r * 1.1f, y + sinf(a) * r * 1.1f, 1, C(0xffd23c)); } } return; }
  uint16_t cc = k == "storm" ? C(0x8a90a0) : C(0xdde4f0);
  s.fillCircle(x - r * 0.4f, y, r * 0.5f, cc); s.fillCircle(x + r * 0.15f, y - r * 0.25f, r * 0.65f, cc); s.fillCircle(x + r * 0.7f, y + r * 0.05f, r * 0.45f, cc); s.fillRect(x - r * 0.4f, y, r * 1.1f, r * 0.5f, cc);
  if (k == "rain" || k == "storm") for (int i = 0; i < 3; i++) s.drawLine(x - r * 0.3f + i * r * 0.4f, y + r * 0.7f, x - r * 0.4f + i * r * 0.4f, y + r * 1.1f, C(0x8fc0ff));
  if (k == "storm") s.fillTriangle(x, y + r * 0.5f, x + r * 0.3f, y + r * 0.5f, x - r * 0.1f, y + r * 1.2f, C(0xffd23c));
  if (k == "snow") for (int i = 0; i < 3; i++) s.fillCircle(x - r * 0.3f + i * r * 0.4f, y + r * 0.9f, 1.5f, 0xFFFF);
}

// ─── 1. Grande: a hora enorme, a data e o clima ──────────────────────────
static void paisagem(LGFX_Sprite& s, int Y) {
  scene::drawBack(s, Y);
  bigTime(s, 160, Y + 14, 52, 72, 11, 0xFFFF, 0, true);
  txt(s, dateLong(), 160, Y + 106, 0xFFFF, 1, top_center);
  scene::drawFront(s, Y);
  int by = Y + 176; s.fillRoundRect(8, by, 304, 34, 10, mix565(0x0000, P.bgTop, 0.3f));
  wxIcon(s, 30, by + 15, 11, 0xFFFF);
  txt(s, String(W.temp) + "o", 50, by + 8, 0xFFFF, 1);
  txt(s, wxName() + " em " + S.city, 92, by + 6, P.txt, 0);
  txt(s, "max " + String(W.hiT[0]) + "o  min " + String(W.loT[0]) + "o  vento " + String(W.wind) + " km/h", 92, by + 19, P.sub, 0);
}

// ─── 2. Neon: dígitos acesos com brilho, fundo escuro do tema ─────────────
static void neon(LGFX_Sprite& s, int Y) {
  vgrad(s, 0, Y, SW, CH, mix565(P.bgTop, 0x0000, 0.4f), P.bgBot);
  for (int x = 0; x < SW; x += 16) s.drawFastVLine(x, Y, CH, mix565(P.bgTop, P.pri, 0.06f));
  for (int y = 0; y < CH; y += 16) s.drawFastHLine(0, Y + y, SW, mix565(P.bgTop, P.pri, 0.06f));
  bigTime(s, 160, Y + 34, 56, 100, 12, P.pri, mix565(P.bgTop, P.pri, 0.1f), false, true);
  float f = NOW.tm_sec / 60.0f + (millis() % 1000) / 60000.0f;
  s.fillRoundRect(40, Y + 152, 240, 4, 2, mix565(P.bgTop, P.pri, 0.2f)); s.fillRoundRect(40, Y + 152, 240 * f, 4, 2, P.acc);
  txt(s, dateLong(), 160, Y + 12, P.sub, 0, top_center, false);
  wxIcon(s, 116, Y + 186, 10, P.txt);
  txt(s, String(W.temp) + "o  " + wxName(), 134, Y + 180, P.txt, 0, top_left, false);
}

// ─── 3. Analógico: mostrador redondo sobre a paisagem ────────────────────
static void hand(LGFX_Sprite& s, float cx, float cy, float a, float len, float back, float w, uint16_t c) {
  float dx = sinf(a), dy = -cosf(a);
  s.drawWideLine(cx - dx * back + 2, cy - dy * back + 2, cx + dx * len + 2, cy + dy * len + 2, w, 0x0000);
  s.drawWideLine(cx - dx * back, cy - dy * back, cx + dx * len, cy + dy * len, w, c);
}
static void analogico(LGFX_Sprite& s, int Y) {
  scene::drawBack(s, Y);
  float cx = 160, cy = Y + 104, R = 96;
  for (int i = 0; i < 60; i++) { float a = i * 0.10472f, r0 = i % 5 ? R - 6 : R - 13; s.drawWideLine(cx + sinf(a) * r0, cy - cosf(a) * r0, cx + sinf(a) * (R - 3), cy - cosf(a) * (R - 3), i % 5 ? 0.6f : 1.8f, i % 15 ? 0xFFFF : P.pri); }
  static const char* NUM[] = { "12", "3", "6", "9" };
  for (int i = 0; i < 4; i++) { float a = i * 1.5708f; s.setFont(&fonts::FreeSansBold12pt7b); s.setTextDatum(middle_center); s.setTextColor(0xFFFF); s.drawString(NUM[i], cx + sinf(a) * (R - 30), cy - cosf(a) * (R - 30)); }
  txt(s, String(W.temp) + "o " + wxName(), cx, cy + 30, P.sub, 0, top_center, false);
  txt(s, String(DIAS[NOW.tm_wday]) + " " + NOW.tm_mday, cx, cy - 42, P.pri, 0, top_center, false);
  float sec = NOW.tm_sec + (millis() % 1000) / 1000.0f, mn = NOW.tm_min + sec / 60, hr = (NOW.tm_hour % 12) + mn / 60;
  hand(s, cx, cy, hr * 0.5236f, 50, 8, 4, 0xFFFF);
  hand(s, cx, cy, mn * 0.10472f, 78, 10, 2.6f, 0xFFFF);
  hand(s, cx, cy, NOW.tm_sec * 0.10472f, 84, 16, 0.9f, P.acc);
  s.fillCircle(cx, cy, 5, P.acc); s.fillCircle(cx, cy, 2, 0xFFFF);
  scene::drawFront(s, Y);
}

// ─── 4. Retrô: cartões de virar ──────────────────────────────────────────
static void card(LGFX_Sprite& s, int x, int y, int w, int h, const String& t) {
  s.fillRoundRect(x + 2, y + 3, w, h, 8, 0x0000);
  s.fillRoundRect(x, y, w, h / 2, 8, C(0x2a2a30)); s.fillRect(x, y + h / 4, w, h / 4, C(0x2a2a30));
  s.fillRoundRect(x, y + h / 2, w, h / 2, 8, C(0x222226)); s.fillRect(x, y + h / 2, w, h / 4, C(0x222226));
  s.setFont(&fonts::Font8); s.setTextDatum(middle_center); s.setTextColor(C(0xf2efe6)); s.drawString(t, x + w / 2, y + h / 2 + 2);
  s.drawFastHLine(x, y + h / 2, w, C(0x0c0c0e)); s.fillRect(x - 2, y + h / 2 - 4, 3, 8, C(0x55555c)); s.fillRect(x + w - 1, y + h / 2 - 4, 3, 8, C(0x55555c));
}
static void retro(LGFX_Sprite& s, int Y) {
  vgrad(s, 0, Y, SW, CH, C(0x3a2a22), C(0x1a1210));
  for (int y = 0; y < CH; y += 6) s.drawFastHLine(0, Y + y, SW, C(0x2e211b));
  int h = hour12(NOW.tm_hour);
  card(s, 14, Y + 30, 140, 116, pad2(h)); card(s, 166, Y + 30, 140, 116, pad2(NOW.tm_min));
  txt(s, dateLong(), 160, Y + 10, C(0xe8d8b8), 0, top_center, false);
  if (!S.h24) txt(s, NOW.tm_hour < 12 ? "AM" : "PM", 22, Y + 34, C(0xe8d8b8), 0, top_left, false);
  wxIcon(s, 118, Y + 178, 10, 0xFFFF);
  txt(s, String(W.temp) + "o  " + wxName() + "  " + S.city, 136, Y + 172, C(0xe8d8b8), 0, top_left, false);
  float f = NOW.tm_sec / 60.0f; s.fillRect(14, Y + 200, 292 * f, 2, C(0xd88a3a));
}

// ─── 5. Palavras: a hora escrita em português ────────────────────────────
static String horaNome(int h, bool art) {
  static const char* H[] = { "MEIA-NOITE", "UMA", "DUAS", "TRES", "QUATRO", "CINCO", "SEIS", "SETE", "OITO", "NOVE", "DEZ", "ONZE", "MEIO-DIA" };
  h %= 24; if (h == 0) return H[0]; if (h == 12) return H[12];
  int k = h % 12; String n = H[k]; if (!art) return n; return String(k == 1 ? "A " : "AS ") + n;
}
static void palavras(LGFX_Sprite& s, int Y) {
  scene::drawBack(s, Y);
  int h = NOW.tm_hour, m = (NOW.tm_min + 2) / 5 * 5; if (m == 60) { m = 0; h++; }
  static const char* MN[] = { "", "CINCO", "DEZ", "QUINZE", "VINTE", "VINTE E CINCO", "MEIA" };
  String l1, l2, l3; bool one = (h % 12 == 1) || h % 12 == 0;
  if (m == 0) { l1 = one ? "E" : "SAO"; l2 = horaNome(h, false); l3 = h % 12 ? "EM PONTO" : ""; }
  else if (m <= 30) { l1 = one ? "E" : "SAO"; l2 = horaNome(h, false); l3 = String("E ") + MN[m / 5]; }
  else { l1 = String(MN[(60 - m) / 5]); l2 = String("PARA ") + horaNome(h + 1, (h + 1) % 12 != 0); l3 = ""; }
  s.setTextDatum(top_center);
  auto line = [&](const String& t, int y, uint16_t c, bool big) {
    s.setFont(big ? &fonts::FreeSansBold18pt7b : &fonts::FreeSansBold12pt7b);
    if (s.textWidth(t) > 290) s.setFont(&fonts::FreeSansBold12pt7b);
    s.setTextColor(0x0000); s.drawString(t, 162, y + 2); s.setTextColor(c); s.drawString(t, 160, y);
  };
  line(l1, Y + 26, P.sub, false); line(l2, Y + 58, 0xFFFF, true); if (l3.length()) line(l3, Y + 100, P.pri, true);
  txt(s, pad2(hour12(NOW.tm_hour)) + ":" + pad2(NOW.tm_min) + "  " + String(W.temp) + "o " + wxName(), 160, Y + 136, P.sub, 0, top_center, false);
  scene::drawFront(s, Y);
  txt(s, dateLong(), 160, Y + 184, 0xFFFF, 1, top_center);
}

static void draw(LGFX_Sprite& s, int face, int Y) {
  switch (face) { case 1: paisagem(s, Y); break; case 2: neon(s, Y); break; case 3: analogico(s, Y); break; case 4: retro(s, Y); break; default: palavras(s, Y); }
}

}  // namespace faces
