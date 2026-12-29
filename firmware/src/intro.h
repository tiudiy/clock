// intro.h — abertura ao ligar: o operário corre e atira as letras de TIUDIY para cima, CLOCK cai logo abaixo, com som.
// Cada quadro depende só do tempo (ms), então dá para parar em qualquer ponto: {"intro":ms} em /api/games/cmd mostra
// um quadro parado, {"intro":-1} toca tudo e {"intro":-2} volta ao normal. Incluído no main.cpp depois de games.h.
#pragma once

namespace intro {

static const uint8_t GL[][7] = {   // 5 x 7, bit 4 = coluna da esquerda
  { 31, 4, 4, 4, 4, 4, 4 }, { 31, 4, 4, 4, 4, 4, 31 }, { 17, 17, 17, 17, 17, 17, 14 }, { 30, 17, 17, 17, 17, 17, 30 }, { 17, 17, 10, 4, 4, 4, 4 },   // T I U D Y
  { 14, 17, 16, 16, 16, 17, 14 }, { 16, 16, 16, 16, 16, 16, 31 }, { 14, 17, 17, 17, 17, 17, 14 }, { 17, 18, 20, 24, 20, 18, 17 } };                  // C L O K
static const uint8_t W1[] = { 0, 1, 2, 3, 1, 4 }, W2[] = { 5, 6, 7, 5, 8 };
static const int C1 = 7, X1 = 38, Y1 = 44, C2 = 5, X2 = 88, Y2 = 112;          // tamanho do bloco e canto de cada palavra
static const float FLY = 0.26f, FIN = 3.25f, END = 4.95f;
static float up(int i) { return 0.45f + 0.32f * i; }                             // hora em que a letra i sai da mão
static float land1(int i) { return up(i) + FLY; }
static float land2(int i) { return 2.55f + 0.13f * i; }
static float rnd1(uint32_t n) { n = (n << 13) ^ n; n = n * (n * n * 15731u + 789221u) + 1376312589u; return (n & 0x7fffffff) / 2147483648.0f; }   // sorteio fixo

static void glyph(LGFX_Sprite& s, int g, int x, int y, int c, uint32_t mid, uint32_t hi, uint32_t lo, float shine) {
  auto on = [&](int r, int q) { return r >= 0 && r < 7 && q >= 0 && q < 5 && (GL[g][r] >> (4 - q) & 1); };
  for (int r = 0; r < 7; r++) for (int q = 0; q < 5; q++) if (on(r, q)) s.fillRect(x + q * c - 2, y + r * c - 2, c + 4, c + 5, C(0x0a0e1c));
  for (int r = 0; r < 7; r++) for (int q = 0; q < 5; q++) if (on(r, q)) {
    int px = x + q * c, py = y + r * c; bool sh = shine > -900 && fabsf(px + py * 0.6f - shine) < 11;
    s.fillRect(px, py, c, c, sh ? 0xFFFF : C(mid));
    if (sh) continue;
    if (!on(r - 1, q)) s.fillRect(px, py, c, 2, C(hi));
    if (!on(r + 1, q)) s.fillRect(px, py + c - 2, c, 2, C(lo));
  }
}
static void sparks(LGFX_Sprite& s, float dt, float x, float y, uint32_t col, uint32_t seed) {
  if (dt < 0 || dt > 0.4f) return;
  for (int k = 0; k < 9; k++) { float a = rnd1(seed * 31 + k) * 6.283f, v = 50 + 70 * rnd1(seed * 57 + k); int z = dt < 0.2f ? 4 : 2;
    s.fillRect((int)(x + cosf(a) * v * dt) / 2 * 2, (int)(y + sinf(a) * v * dt + 160 * dt * dt) / 2 * 2, z, z, k % 3 ? C(col) : 0xFFFF); }
}
static void frame(LGFX_Sprite& s, float t) {
  const int G = SB + (int)bld::GY; uint32_t ms = t * 1000;
  for (int y = 0; y < SH; y += 8) s.fillRect(0, y, SW, 8, mix565(C(0x0a1030), C(0x2a1a4a), min(1.0f, y / (float)G)));
  for (int i = 0; i < 44; i++) { int x = rnd1(i * 7 + 1) * SW, y = rnd1(i * 13 + 5) * (G - 20); float b = 0.5f + 0.5f * sinf(t * 4 + i); s.fillRect(x / 2 * 2, y / 2 * 2, 2, 2, mix565(C(0x2a3060), C(0xc8d4ff), b * (i % 4 ? 0.5f : 1))); }
  s.fillRect(0, G, SW, SH - G, C(0x101428)); s.fillRect(0, G, SW, 2, C(0x4ad8ff)); for (int x = 0; x < SW; x += 16) s.fillRect(x, G + 6, 8, 2, C(0x26305a));
  float shine = t > FIN ? -20 + (t - FIN) * 720 : -1000;
  // tremidinha a cada letra que encaixa
  int jolt = 0; for (int i = 0; i < 6; i++) { float d = t - land1(i); if (d >= 0 && d < 0.09f) jolt = d < 0.045f ? 2 : -1; }
  for (int i = 0; i < 6; i++) {
    float u = (t - up(i)) / FLY; if (u < 0) continue; u = min(u, 1.0f); float e = 1 - (1 - u) * (1 - u);
    int x = X1 + i * 6 * C1, y = (G - 92) + (int)((Y1 - (G - 92)) * e); if (u >= 1) y += jolt;
    glyph(s, W1[i], x, y, C1, 0xffb81e, 0xffeb96, 0xd07010, shine);
  }
  for (int i = 0; i < 5; i++) {
    float u = (t - land2(i) + 0.2f) / 0.2f; if (u < 0) continue; u = min(u, 1.0f);
    int x = X2 + i * 6 * C2, y = -40 + (int)((Y2 + 40) * u * u); glyph(s, W2[i], x, y, C2, 0x2ec8f0, 0xb0f4ff, 0x1478b0, shine);
    if (i == 2) {   // o O é um relógio: os ponteiros giram e param na hora do acorde
      float k = min(t, FIN) - FIN, a = k * 9 - 0.5236f, b = k * 40 + 0.5236f; int cx = x + 12, cy = y + 17;
      s.fillRect(x + C2, y + C2, 3 * C2, 5 * C2, C(0x101a3a));
      s.drawWideLine(cx, cy, cx + sinf(a) * 5, cy - cosf(a) * 6, 1, 0xFFFF); s.drawWideLine(cx, cy, cx + sinf(b) * 6, cy - cosf(b) * 10, 1, C(0xffd23c)); s.fillRect(cx - 1, cy - 1, 3, 3, C(0xff5a5a));
    }
  }
  for (int i = 0; i < 6; i++) sparks(s, t - land1(i), X1 + i * 6 * C1 + 17, Y1 + 49, 0xffc83c, i + 1);
  for (int i = 0; i < 5; i++) sparks(s, t - land2(i), X2 + i * 6 * C2 + 12, Y2 + 35, 0x4ae0ff, i + 11);
  if (t > FIN) for (int i = 0; i < 56; i++) {   // confete saindo dos dois cantos
    float d = t - FIN - rnd1(i) * 0.15f; if (d < 0) continue; bool L = i & 1; float vx = (30 + 150 * rnd1(i * 3 + 7)) * (L ? 1 : -1), vy = 170 + 170 * rnd1(i * 5 + 3);
    float x = (L ? 6 : SW - 6) + vx * d, y = G - vy * d + 210 * d * d; if (y > G - 2) continue;
    static const uint32_t K[] = { 0xffc83c, 0x4ae0ff, 0xff5a7a, 0x5af08a, 0xb08cff }; bool flat = (int)(d * 12 + i) & 1; s.fillRect((int)x / 2 * 2, (int)y / 2 * 2, 4, flat ? 2 : 4, C(K[i % 5]));
  }
  // operário: usa o boneco do relógio com uma pose emprestada
  auto keep = B.m; auto kt = B.task; int ko = S.outfit; bld::Man m; S.outfit = 0;
  float first = up(0), last = up(5); int c0 = X1 + 17, step = 6 * C1;
  m.y = bld::GY; m.face = 1; m.ph = t * 24;
  if (t < first) { m.x = -16 + (c0 + 16) * (t / first); m.moving = true; }
  else if (t < last) { m.x = c0 + step * (t - first) / 0.32f; m.moving = true; }
  else if (t < last + 0.25f) { m.x = c0 + step * 5 + 60 * (t - last); m.moving = true; }
  else { m.x = c0 + step * 5 + 15; m.face = -1; m.lookUp = true; }
  for (int i = 0; i < 6; i++) if (t > up(i) - 0.12f && t < up(i) + 0.12f) m.handsUp = true;   // atira a letra
  if (t > FIN + 1.1f) { m.lookUp = false; m.wave = 1; }
  else if (t > FIN) { m.handsUp = true; float j = fmodf(t - FIN, 0.55f) / 0.55f; m.y = bld::GY - 26 * 4 * j * (1 - j); m.air = true; m.lookUp = false; }
  B.m = m; px::man(s, B, SB, px::pal()); B.m = keep; B.task = kt; S.outfit = ko;
  if (t < 0.25f) { int h = (0.25f - t) * 4 * SH / 2; s.fillRect(0, 0, SW, h, 0); s.fillRect(0, SH - h, SW, h, 0); }   // abre como uma cortina
}
// Som de cada momento, na mesma linha do tempo
static void sound(float a, float b) {
  auto at = [&](float x) { return a < x && b >= x; };
  static const float N1[] = { 523, 659, 784, 880, 1047, 1319 };
  for (int i = 0; i < 6; i++) { if (at(up(i))) audio::tone(330 + 40 * i, 0.07f, 0.25f, 0); if (at(land1(i))) { audio::tone(N1[i], 0.22f, 0.45f); audio::tone(110, 0.07f, 0.5f, 2); } }
  for (int i = 0; i < 5; i++) if (at(land2(i))) audio::tone(i & 1 ? 1200 : 1600, 0.03f, 0.5f, 2);   // tique-taque
  if (at(FIN)) { audio::tone(262, 0.9f, 0.35f); audio::tone(523, 0.9f, 0.3f); audio::tone(659, 0.9f, 0.3f); audio::tone(784, 0.9f, 0.3f); audio::tone(1047, 1.0f, 0.3f); audio::tone(2093, 0.5f, 0.15f, 0, 130); }
}
int ask = -2;      // pedido do painel: -1 toca, 0 ou mais mostra parado nesse ms, -2 nada
static void play(bool snd, bool (*skip)()) {
  uint32_t t0 = millis(), n = 0; float was = -1;
  for (;;) {
    float t = (millis() - t0) / 1000.0f; if (t >= END) break;
    if (snd) sound(was, t); was = t;
    frame(fb, t); pushFrame(); delay(5); n++;
    if (skip && t > 0.4f && skip()) break;
  }
  Serial.printf("[abertura] %u quadros em %u ms\n", n, millis() - t0);
  frame(fb, END); pushFrame();
}

}  // namespace intro
