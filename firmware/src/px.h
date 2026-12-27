// px.h — visual pixel art (1.4): dígitos de 7 segmentos com brilho, fundo mínimo que reage ao tempo,
// operário em sprite, caixa de segmentos e barra de baixo com temperatura e alarme.
// Usa o estado do Construtor (bld::Builder) e do céu (scene) — aqui é só desenho.
#pragma once
#include "builder.h"
#include "scene.h"
#include "agenda.h"

namespace px {

static const int U = 2;                  // um "pixel" do desenho = 2 x 2 na tela
static const int BAR_Y = 194;            // barra de baixo (coordenadas da área de conteúdo)

// ─── Paleta dos dígitos pelo tempo ─────────────────────────────────────────
struct Pal { uint16_t core, mid, edge, glow, dim, dimEdge, text; bool day, halo; };
static bool dayMode() { return !scene::isNight(); }   // de dia sempre tem céu; o tempo muda a cor do céu
static bool musicOn() { spot::Now n = spot::view(); return n.ok && n.playing && n.title.length(); }
static String mmssMs(uint32_t ms) { uint32_t s = ms / 1000; return String(s / 60) + ":" + pad2(s % 60); }
static Pal palRaw(bool day) {
  String k = wxKind(); Pal p;
  if (day) p = { C(0xfff4c8), C(0xffbe1e), C(0xe88400), C(0x2a1a08), C(OFF_DAY_DEF), C(OFF_DAY_EDGE), C(0xfff0c0), true, false };
  else if (k == "storm") p = { C(0xb8fbff), C(0x5ce4ff), C(0x9a5cff), C(0x2a1250), C(0x1e1632), 0, C(0x8fdcff), false, true };
  else if (k == "snow") p = { C(0xffffff), C(0xa8e6ff), C(0x58c4ee), C(0x0c2c44), C(0x0c1a26), 0, C(0xbfeaff), false, true };
  else p = { C(0xeaffff), C(0x46e6ff), C(0x18b4dc), C(0x05303a), C(OFF_NIGHT_DEF), 0, C(0x9fe8f4), false, true };
  // cor escolhida no painel para os segmentos apagados (de dia ganha uma borda um pouco mais escura)
  int32_t u = day ? S.offDay : S.offNight;
  if (u >= 0) { p.dim = C((uint32_t)u); if (day) p.dimEdge = mix565(p.dim, 0x0000, 0.25f); }
  return p;
}
// Na troca dia/noite as cores dos números se misturam por ~3 s em vez de pular
static Pal pal() {
  bool d = dayMode(); static bool lastD = d; static uint32_t t0 = 0;
  if (d != lastD) { lastD = d; t0 = millis() | 1; }
  Pal a = palRaw(d); if (!t0) return a;
  float k = (millis() - t0) / (simOn ? 400.0f : 3000.0f); if (k >= 1) { t0 = 0; return a; }
  Pal b = palRaw(!d);
  a.core = mix565(b.core, a.core, k); a.mid = mix565(b.mid, a.mid, k); a.edge = mix565(b.edge, a.edge, k); a.glow = mix565(b.glow, a.glow, k);
  a.dim = mix565(b.dim, a.dim, k); a.dimEdge = mix565(b.dimEdge, a.dimEdge, k); a.text = mix565(b.text, a.text, k);
  return a;
}

// Barra hexagonal em degraus (o segmento): largura da linha r = len - 2U|r|
static void hexBar(LGFX_Sprite& s, int cx, int cy, int len, bool vert, int halfT, uint16_t col) {
  for (int r = -halfT; r <= halfT; r++) {
    int w = len - 2 * U * abs(r); if (w <= 0) continue;
    if (!vert) s.fillRect(cx - w / 2, cy + r * U - U / 2, w, U, col);
    else s.fillRect(cx + r * U - U / 2, cy - w / 2, U, w, col);
  }
}
static int segLen(bool vert) { return vert ? (int)(bld::DH / 2 - 12) : (int)(bld::DW - 14); }

// Desenha um segmento numa das camadas: 0 halo, 1 apagado, 2 borda, 3 miolo
static void seg(LGFX_Sprite& s, int cx, int cy, bool vert, bool lit, int layer, const Pal& p, int len = 0) {
  if (!len) len = segLen(vert);
  if (layer == 0 && lit && p.halo) { hexBar(s, cx, cy, len + 8, vert, 4, p.glow); return; }
  if (layer == 1 && !lit) { if (p.dimEdge) hexBar(s, cx, cy, len + 4, vert, 3, p.dimEdge); hexBar(s, cx, cy, len, vert, 2, p.dim); return; }
  if (layer == 2 && lit) { hexBar(s, cx, cy, len + 4, vert, 3, p.day ? C(0x3a2206) : p.edge); return; }
  if (layer == 3 && lit) {
    hexBar(s, cx, cy, len, vert, 2, p.mid);
    if (!vert) { s.fillRect(cx - (len - 10) / 2, cy - U - 1, len - 10, U, p.core); s.fillRect(cx - (len - 16) / 2, cy - 1, len - 16, U, mix565(p.core, p.mid, 0.4f)); }
    else { s.fillRect(cx - U - 1, cy - (len - 10) / 2, U, len - 10, p.core); s.fillRect(cx - 1, cy - (len - 16) / 2, U, len - 16, mix565(p.core, p.mid, 0.4f)); }
  }
}

// ─── Fontes em pixel ───────────────────────────────────────────────────────
static void ptxt(LGFX_Sprite& s, const String& t, int x, int y, uint16_t col, float size, textdatum_t d = top_left) {
  s.setFont(&fonts::Font0); s.setTextSize(size); s.setTextDatum(d); s.setTextColor(col); s.drawString(ascii(t), x, y); s.setTextSize(1);
}
static void degree(LGFX_Sprite& s, int x, int y, int u, uint16_t col) { s.fillRect(x, y, 3 * u, u, col); s.fillRect(x, y + 2 * u, 3 * u, u, col); s.fillRect(x, y, u, 3 * u, col); s.fillRect(x + 2 * u, y, u, 3 * u, col); }

// ─── Ícones do tempo em pixel (u = tamanho do pixel) ───────────────────────
static void pxSun(LGFX_Sprite& s, int x, int y, int u, bool rays = true) {
  uint16_t c = C(0xffd23c), h = C(0xfff2a0), o = C(0xf0a018);
  s.fillRect(x - 2 * u, y - 3 * u, 4 * u, 6 * u, c); s.fillRect(x - 3 * u, y - 2 * u, 6 * u, 4 * u, c);
  s.fillRect(x - 2 * u, y - 2 * u, 2 * u, u, h); s.fillRect(x + u, y + u, 2 * u, u, o); s.fillRect(x, y + 2 * u, 2 * u, u, o);
  if (!rays) return;
  s.fillRect(x - u / 2, y - 6 * u, u, 2 * u, c); s.fillRect(x - u / 2, y + 4 * u, u, 2 * u, c);
  s.fillRect(x - 6 * u, y - u / 2, 2 * u, u, c); s.fillRect(x + 4 * u, y - u / 2, 2 * u, u, c);
  s.fillRect(x - 5 * u, y - 5 * u, u, u, c); s.fillRect(x + 4 * u, y - 5 * u, u, u, c); s.fillRect(x - 5 * u, y + 4 * u, u, u, c); s.fillRect(x + 4 * u, y + 4 * u, u, u, c);
}
static void pxMoon(LGFX_Sprite& s, int x, int y, int u, uint16_t bg) {
  uint16_t c = C(0xf6e08a);
  s.fillRect(x - 2 * u, y - 4 * u, 4 * u, 8 * u, c); s.fillRect(x - 3 * u, y - 3 * u, 6 * u, 6 * u, c); s.fillRect(x - 4 * u, y - 2 * u, 8 * u, 4 * u, c);
  s.fillRect(x - u, y - 4 * u, 4 * u, 6 * u, bg); s.fillRect(x, y - 3 * u, 4 * u, 6 * u, bg); s.fillRect(x + u, y - 2 * u, 3 * u, 6 * u, bg);
}
static void pxCloud(LGFX_Sprite& s, int x, int y, int u, uint16_t lit, uint16_t shade) {   // x,y = canto de baixo à esquerda
  s.fillRect(x, y - 3 * u, 12 * u, 3 * u, lit); s.fillRect(x + u, y - 5 * u, 6 * u, 2 * u, lit); s.fillRect(x + 3 * u, y - 7 * u, 4 * u, 2 * u, lit);
  s.fillRect(x + 7 * u, y - 5 * u, 4 * u, 2 * u, lit); s.fillRect(x, y - u, 12 * u, u, shade); s.fillRect(x + 4 * u, y - 7 * u, 2 * u, u, mix565(lit, 0xFFFF, 0.5f));
}
// Nuvem grande do céu (estilo das referências): base larga, três "bolotas", luz em cima e sombra pontilhada embaixo
static void skyCloud(LGFX_Sprite& s, int x, int y, int u, uint16_t lit, uint16_t shade, uint16_t hi) {   // x,y = canto de baixo à esquerda
  s.fillRect(x, y - 3 * u, 20 * u, 3 * u, lit);
  s.fillRect(x + 2 * u, y - 6 * u, 7 * u, 3 * u, lit); s.fillRect(x + 3 * u, y - 7 * u, 5 * u, u, lit);
  s.fillRect(x + 8 * u, y - 9 * u, 7 * u, 6 * u, lit); s.fillRect(x + 9 * u, y - 10 * u, 5 * u, u, lit);
  s.fillRect(x + 14 * u, y - 5 * u, 5 * u, 2 * u, lit); s.fillRect(x + 15 * u, y - 6 * u, 3 * u, u, lit);
  s.fillRect(x + 9 * u, y - 10 * u, 3 * u, u, hi); s.fillRect(x + 8 * u, y - 9 * u, u, 2 * u, hi); s.fillRect(x + 3 * u, y - 7 * u, 2 * u, u, hi);
  s.fillRect(x + u, y - u, 18 * u, u, shade);
  for (int i = 0; i < 18; i += 2) s.fillRect(x + u + i * u, y - 2 * u, u, u, shade);
}
// Raio em degraus (tempestade, de dia ou de noite)
static void bolt(LGFX_Sprite& s, int y0) {
  uint32_t sd = scene::boltSeed; auto r = [&sd]() { sd = sd * 1103515245 + 12345; return ((sd >> 16) & 1023) / 1023.0f; };
  int x = ((int)scene::boltX) / 2 * 2, y = y0 + 18; uint16_t yc = C(0xffe14a), yg = C(0x5a4a10);
  for (int i = 0; i < 9; i++) { int nx = x + (r() < 0.5f ? -4 : 4); s.fillRect(x - 2, y - 2, 8, 10, yg); s.fillRect(x, y, 4, 6, yc); s.fillRect(nx, y + 6, 4, 2, yc); x = nx; y += 8; }
}
static void pxIcon(LGFX_Sprite& s, int cx, int cy, int u, const String& k, bool night, uint16_t bg = 0) {
  uint16_t cl = C(0xd8e6f4), cs = C(0x8aa0b8), dk = C(0x6a7a90), dks = C(0x3e4a5c);
  if (k == "clear") { if (night) pxMoon(s, cx, cy, u, bg); else pxSun(s, cx, cy, u); return; }
  if (k == "cloud" || k == "fog") { if (!night) pxSun(s, cx - 3 * u, cy - 2 * u, u * 2 / 3 > 0 ? u * 2 / 3 : 1, false); pxCloud(s, cx - 6 * u, cy + 3 * u, u, cl, cs); return; }
  bool storm = k == "storm";
  pxCloud(s, cx - 6 * u, cy + u, u, storm ? dk : C(0xa8b8cc), storm ? dks : cs);
  if (k == "snow") { for (int i = 0; i < 3; i++) { s.fillRect(cx - 4 * u + i * 4 * u, cy + 3 * u + (i % 2) * u, u, u, 0xFFFF); } return; }
  uint16_t rc = C(0x5ab0ff); for (int i = 0; i < 4; i++) { int x = cx - 5 * u + i * 3 * u, y = cy + 2 * u + (i % 2) * u; s.fillRect(x + u, y, u, u, rc); s.fillRect(x, y + u, u, u, rc); }
  if (storm) { uint16_t y = C(0xffe14a); s.fillRect(cx, cy + u, 2 * u, u, y); s.fillRect(cx - u, cy + 2 * u, 2 * u, u, y); s.fillRect(cx - u, cy + 3 * u, 3 * u, u, y); s.fillRect(cx, cy + 4 * u, u, 2 * u, y); }
}

// ─── Fundo ─────────────────────────────────────────────────────────────────
static void drawBack(LGFX_Sprite& s, int y0, const Pal& p) {
  String k = wxKind(); uint32_t ms = millis();
  if (p.day) {   // céu de pixel em faixas com pontilhado entre elas
    // cor do céu pelo tempo: azul limpo, acinzenta com nuvens, cinza na chuva, chumbo na tempestade
    float g = min(1.0f, scene::overcast * 0.8f), dark = g * 0.5f;
    uint32_t top = scene::mixRGB(0x3a8ee0, 0x7f93aa, g), hor = scene::mixRGB(0xc8e8fb, 0xcdd5de, g);
    if (k == "fog") { top = 0x9aa6b4; hor = 0xd8dde2; dark = 0.3f; }
    else if (k == "rain") { top = 0x5a6878; hor = 0xa4b0bc; dark = 0.55f; }
    else if (k == "storm") { top = 0x2e3644; hor = 0x667284; dark = 0.8f; }
    else if (k == "snow") { top = 0x8494a8; hor = 0xc8d2dc; dark = 0.2f; }
    if (k == "storm" && scene::flash > 0.75f) { top = scene::mixRGB(top, 0xe8eeff, 0.55f); hor = scene::mixRGB(hor, 0xffffff, 0.55f); }
    bool wet = k == "rain" || k == "storm" || k == "snow";
    // nascer e pôr do sol: horizonte alaranjado e alto arroxeado (some com céu fechado)
    float hh = hourF(), gold = max(1 - clampf(fabsf(hh - W.set) / 1.5f, 0, 1), 1 - clampf(fabsf(hh - W.rise) / 1.0f, 0, 1)) * (1 - g * 0.7f);
    if (wet || k == "fog") gold *= 0.3f;
    if (gold > 0) { top = scene::mixRGB(top, 0x4a5ab8, gold * 0.6f); hor = scene::mixRGB(hor, 0xffa060, gold * 0.85f); }
    // o céu escurece aos poucos conforme o sol se põe (ou clareia no nascer), de acordo com o horário da cidade
    float dusk = 1 - scene::dayAt(hh);
    if (dusk > 0) { top = scene::mixRGB(top, 0x141c48, clampf(dusk * 1.1f, 0, 0.9f)); hor = scene::mixRGB(hor, 0x3a2a58, clampf((dusk - 0.2f) * 1.6f, 0, 0.85f)); }
    for (int b = 0; b < 12; b++) {
      int y = b * 16; uint16_t c = C(scene::mixRGB(top, hor, b / 11.0f)), c2 = C(scene::mixRGB(top, hor, (b + 1) / 11.0f));
      s.fillRect(0, y0 + y, SW, 16, c);
      for (int x = (b % 2) * 2; x < SW; x += 4) { s.fillRect(x, y0 + y + 12, 2, 2, c2); s.fillRect(x + 2, y0 + y + 14, 2, 2, c2); }
    }
    // primeiras estrelas aparecem no fim do entardecer
    if (dusk > 0.4f && !wet && k != "fog") for (int i = 0; i < 20; i++) {
      if (scene::hash1(i + 250) > (dusk - 0.4f) * 2.2f) continue;
      int x = (int)(scene::hash1(i + 50) * 318) / 2 * 2, y = (int)(scene::hash1(i + 150) * (bld::TOP - 6)) / 2 * 2;
      if (((ms / 500 + i * 7) % 11) != 0) s.fillRect(x, y0 + y, 2, 2, C(scene::mixRGB(top, 0xc8d0e8, clampf((dusk - 0.4f) * 2.5f, 0, 1))));
    }
    // sol no arco do dia (só no alto, acima dos dígitos); desce e some depois do pôr do sol
    float f = clampf((hh - W.rise) / (W.set - W.rise), 0, 1), sunDrop = max(max(0.0f, hh - W.set), max(0.0f, W.rise - hh)) * 60;
    if (scene::overcast < 0.85f && !wet && k != "fog" && sunDrop < 26) pxSun(s, 20 + (int)(f * 280) / 2 * 2, y0 + 22 + (int)sunDrop / 2 * 2 - (int)(sinf(f * 3.1416f) * 8) / 2 * 2, 2);
    // nuvens de pixel
    { float nd = clampf(dusk - 0.2f, 0, 0.7f);
      uint16_t cl = C(scene::mixRGB(scene::mixRGB(scene::mixRGB(0xffffff, 0x9aa4b0, dark), 0xffd0a8, gold * 0.6f), 0x4a4a6e, nd)), cs = C(scene::mixRGB(scene::mixRGB(scene::mixRGB(0xc4daf0, 0x5e6a7a, dark), 0xd88a8a, gold * 0.5f), 0x2a2a46, nd)), ch = C(scene::mixRGB(scene::mixRGB(0xffffff, 0xc4ccd6, dark), 0x6a6a8a, nd));
      for (int i = 0; i < scene::nClouds; i++) { auto& c = scene::clouds[i]; int x = ((int)c.x) / 2 * 2, y = y0 + ((int)c.y) / 2 * 2 + 14;
        if (c.layer) skyCloud(s, x, y, 2, cl, cs, ch); else pxCloud(s, x, y, 2, cl, cs); } }
    if (k == "storm" && scene::flash > 0.4f) bolt(s, y0);
    // pássaros
    if (!wet && scene::birdX > -60 && scene::birdX < 380) for (int i = 0; i < 3; i++) {
      int bx = (int)(scene::birdX - i * 14) / 2 * 2, by = y0 + (int)(scene::birdY + (i % 2) * 6) / 2 * 2, w = ((int)(scene::birdT * 8) + i) % 2;
      uint16_t bc = C(0x1c2430); s.fillRect(bx - 4, by - w * 2, 2, 2, bc); s.fillRect(bx - 2, by, 2, 2, bc); s.fillRect(bx, by - 2, 2, 2, bc); s.fillRect(bx + 2, by - w * 2, 2, 2, bc);
    }
    // grama
    bool sn = k == "snow"; float gd = clampf(dusk * 1.15f, 0, 0.85f);
    auto G = [&](uint32_t c) { return C(scene::mixRGB(c, 0x0c1a14, gd)); };
    uint16_t gTuft = sn ? G(0xb8c6d4) : G(0x3c8a22);
    s.fillRect(0, y0 + bld::GY, SW, BAR_Y - bld::GY, sn ? G(0xdfe8f0) : (wet ? G(0x4a9a2c) : G(0x58b032))); s.fillRect(0, y0 + bld::GY, SW, 2, sn ? G(0xffffff) : G(0x8ad84a));
    for (int i = 0; i < 26; i++) { int x = (int)(scene::hash1(i + 900) * 316) / 2 * 2, sw = (int)(sinf(ms / 600.0f + i) * min(2.0f, W.wind / 8.0f)) * 2;
      s.fillRect(x, y0 + bld::GY - 4, 2, 4, gTuft); s.fillRect(x + 2 + sw / 2, y0 + bld::GY - 6, 2, 2, gTuft); s.fillRect(x - 2, y0 + bld::GY - 2, 2, 2, gTuft); }
    for (int x = 0; x < SW; x += 6) s.fillRect(x + (x / 6 % 2) * 2, y0 + bld::GY + 4 + (x / 6 % 3) * 2, 2, 2, sn ? G(0xc4d0dc) : G(0x46982a));
    return;
  }
  // Noite, chuva, neve ou tempestade: fundo preto, poucos elementos
  uint16_t bg = (scene::flash > 0.75f) ? C(0x1c2440) : 0x0000;
  float tw = (scene::flash > 0.75f || k == "storm") ? 0 : scene::twilight(hourF()) * (k == "clear" || k == "cloud" ? 1.0f : 0.5f);
  if (tw > 0.02f) {   // logo depois do pôr do sol (ou antes do nascer) o céu ainda tem um resto de azul e lilás
    uint32_t top = scene::mixRGB(0x000000, 0x22285e, tw), hor = scene::mixRGB(0x000000, 0x6a4466, tw);
    for (int b = 0; b < 12; b++) {
      int y = b * 16; uint16_t c = C(scene::mixRGB(top, hor, b / 11.0f)), c2 = C(scene::mixRGB(top, hor, (b + 1) / 11.0f));
      s.fillRect(0, y0 + y, SW, 16, c);
      for (int x = (b % 2) * 2; x < SW; x += 4) { s.fillRect(x, y0 + y + 12, 2, 2, c2); s.fillRect(x + 2, y0 + y + 14, 2, 2, c2); }
    }
    bg = C(top);
  } else s.fillRect(0, y0, SW, CH, bg);
  if (k != "storm") {   // estrelas que piscam (vão aparecendo conforme escurece)
    int ns = k == "clear" || k == "cloud" ? 34 : 14;
    for (int i = 0; i < ns; i++) {
      if (scene::hash1(i + 250) < tw * 0.6f) continue;
      int x = (int)(scene::hash1(i + 50) * 318) / 2 * 2, y = (int)(scene::hash1(i + 150) * (bld::TOP - 6)) / 2 * 2; bool on = ((ms / 500 + i * 7) % 11) != 0;
      uint16_t c = i % 5 == 0 ? C(0xffe9a0) : C(0x9aa8c8); if (!on) continue;
      if (i % 9 == 0) { s.fillRect(x, y0 + y - 2, 2, 6, c); s.fillRect(x - 2, y0 + y, 6, 2, c); } else s.fillRect(x, y0 + y, 2, 2, c);
    }
    if (scene::isNight()) { float ph = scene::moonPhase(); int mx = 60 + (int)(fmodf(hourF() + 6, 24) / 24 * 200) / 2 * 2; pxMoon(s, mx, y0 + 20, 2, bg); (void)ph; }
  } else {   // nuvem de tempestade no alto
    uint16_t c1 = C(0x2a3450), c2 = C(0x3a4868), c3 = C(0x4c5c80);
    for (int i = 0; i < 22; i++) { int x = i * 16 - 8 + (int)(scene::hash1(i) * 8) / 2 * 2, w = 20 + (int)(scene::hash1(i + 30) * 14) / 2 * 2, h = 6 + (int)(scene::hash1(i + 60) * 10) / 2 * 2;
      s.fillRect(x, y0, w, h + 8, c1); s.fillRect(x + 2, y0 + h + 2, w - 4, 4, c2); s.fillRect(x + 4, y0 + 2, w - 10, 2, c3); }
    if (scene::flash > 0.4f) bolt(s, y0);
  }
  if (tw > 0.02f) s.fillRect(0, y0 + bld::GY, SW, BAR_Y - bld::GY, C(scene::mixRGB(0x000000, 0x1a2e17, tw)));   // chão ainda visível no crepúsculo
  s.fillRect(0, y0 + bld::GY, SW, 2, mix565(p.dim, 0xFFFF, 0.08f));   // linha do chão
}

// Chuva em traços, neve em pixels, respingos e neve acumulada nos segmentos
static void drawFront(LGFX_Sprite& s, int y0, bld::Builder& B, const Pal& p) {
  String k = wxKind(); uint32_t ms = millis();
  if (k == "snow") for (int i = 0; i < scene::nDrops; i++) { int x = ((int)scene::drops[i][0]) / 2 * 2, y = ((int)scene::drops[i][1]) / 2 * 2 + y0; if (i % 7 == 0) { s.fillRect(x - 2, y, 6, 2, 0xFFFF); s.fillRect(x, y - 2, 2, 6, 0xFFFF); } else s.fillRect(x, y, 2, 2, 0xFFFF); }
  else if (k == "rain" || k == "storm") {
    uint16_t rc = p.day ? C(0xd8eaff) : (k == "storm" ? C(0x3a8ce0) : C(0x4aa8e0)); float sl = scene::windS() * (2 + W.wind * 0.08f);
    for (int i = 0; i < scene::nDrops; i++) { int x = ((int)scene::drops[i][0]) / 2 * 2, y = ((int)scene::drops[i][1]) / 2 * 2 + y0; for (int j = 0; j < 4; j++) s.fillRect(x + (int)(sl * j / 2) / 2 * 2, y + j * 2, 2, 2, rc); }
    // respingos em cima dos segmentos acesos de cima
    for (int d = 0; d < 4; d++) {
      if (!B.slots[d * 7]) continue; int ph = (ms / 80 + d * 5) % 10; if (ph > 4) continue;
      int sx = (int)(bld::DX[d] + 12 + scene::hash1(d * 31 + (int)(ms / 800)) * (bld::DW - 24)) / 2 * 2, sy = y0 + (int)bld::TOP - 2;
      uint16_t c = C(0x9fe8ff); s.fillRect(sx - ph * 2, sy - ph * 2, 2, 2, c); s.fillRect(sx + ph * 2, sy - ph * 2, 2, 2, c); if (ph < 2) s.fillRect(sx, sy - 2, 2, 2, c);
    }
    for (int i = 0; i < 10; i++) if (scene::splash[i][2] > 0) { int x = ((int)scene::splash[i][0]) / 2 * 2, a = (int)((1 - scene::splash[i][2]) * 3) * 2; s.fillRect(x - a - 2, y0 + bld::GY - 2 - a, 2, 2, rc); s.fillRect(x + a, y0 + bld::GY - 2 - a, 2, 2, rc); }
  }
  if (k == "fog") {   // neblina: faixas pontilhadas que andam devagar
    uint16_t fc = p.day ? C(0xeef2f6) : C(0x4a5262); int off = (int)(ms / 90) % 16;
    for (int band = 0; band < 3; band++) {
      int yb = y0 + 34 + band * 56 + (int)(sinf(ms / 4000.0f + band) * 4) / 2 * 2;
      for (int r = 0; r < 12; r++) { int y = yb + r * 2, dens = (r < 3 || r > 8) ? 10 : 6;
        for (int x = ((r * 3 + band * 5) % dens) * 2 - off; x < SW; x += dens * 2 / 2 * 2) if (x >= 0) s.fillRect(x, y, 2, 2, fc); }
    }
  }
  if (k == "snow") for (int i = 0; i < 28; i++) {   // neve acumulada em cima dos segmentos acesos
    if (!B.slots[i]) continue; bld::Slot sl = bld::slot(i / 7, i % 7); int x = (int)sl.x, y = (int)sl.y + y0;
    if (!sl.vert) { int L = segLen(false); s.fillRect(x - L / 2 + 2, y - 8, L - 4, 3, 0xFFFF); s.fillRect(x - L / 2 + 6, y - 10, 10, 2, 0xFFFF); s.fillRect(x + 4, y - 10, 8, 2, C(0xe8f4ff)); }
    else if (i % 7 == 1 || i % 7 == 5) { int L = segLen(true); s.fillRect(x - 4, y - L / 2 - 4, 8, 3, 0xFFFF); }
  }
}

// ─── Caixa de segmentos ────────────────────────────────────────────────────
static void crate(LGFX_Sprite& s, int y0, const Pal& p) {
  int x = bld::CR_X0, y = y0 + (int)bld::CR_TOP, w = bld::CR_X1 - bld::CR_X0, h = (int)(bld::GY - bld::CR_TOP);
  // segmentos saindo da caixa (inclinados, em degraus)
  for (int k = 0; k < 3; k++) { int bx = x + 8 + k * 10, by = y - 2; for (int j = 0; j < 6; j++) { s.fillRect(bx + j * 2 - 1, by - j * 2 - 1, 6, 6, p.day ? C(0x3a2206) : p.glow); } for (int j = 0; j < 6; j++) s.fillRect(bx + j * 2, by - j * 2, 4, 4, j > 3 ? p.core : p.mid); }
  s.fillRect(x, y, w, h, C(0x3a2412)); s.fillRect(x + 2, y + 2, w - 4, h - 4, C(0x9a6a3a));
  for (int r = 0; r < 3; r++) s.fillRect(x + 2, y + 2 + r * 7, w - 4, 2, C(0x6b4320));
  s.fillRect(x + 2, y + 2, 4, h - 4, C(0x7a5028)); s.fillRect(x + w - 6, y + 2, 4, h - 4, C(0x7a5028)); s.fillRect(x + 6, y + 3, w - 14, 1, C(0xc08a50));
}

// ─── Operário em sprite ────────────────────────────────────────────────────
// ─── Roupas do bonequinho ──────────────────────────────────────────────────
// Cabeça e tronco em sprite 10 x 13 (olhando para a direita); braços (o), pernas e botas por cor.
// Construtor quando está montando a hora; fora disso a roupa segue o tempo e o horário.
struct Look { const char* head[13]; uint32_t y, Y, w, o, b, B, c, h, r, legs, boot; };
static const Look LOOKS[] = {
  { { "..kkkkk...", ".kywyyyk..", "kyyyyyyyk.", "kYYYYYYYYk", ".khsssssk.", ".khsssesk.", ".kssssssk.", "..ksssmk..", "...kook...", "..kobbok..", "..kbcbbk..", "..kbbbbk..", "..kBbbBk.." },
    0xffc61e, 0xe09a12, 0xfff2a0, 0xf0a030, 0x3a64c0, 0x2a4a90, 0xffd23c, 0x6b4320, 0, 0x3a64c0, 0x6b4320 },   // construtor
  { { "..kkkkk...", ".kyywyyk..", "kyyyyyyyk.", "kyYYYYYYyk", ".kysssssk.", ".kysssesk.", ".kysssssk.", "..kyssmk..", "...kyyk...", "..kyyyyk..", "..kycyyk..", "..kyyyyk..", "..kYyyYk.." },
    0xffd23c, 0xd8a010, 0xfff2a0, 0xffd23c, 0xffd23c, 0xd8a010, 0x2a2a2a, 0x6b4320, 0, 0x2a3a6a, 0x2a8a3a },   // capa de chuva
  { { "....kkkk..", "...kyyyykw", "..kyywyyk.", ".kYYYYYYk.", ".khsssssk.", ".khsssesk.", ".kssssssk.", "..ksssmk..", "...kbbk...", "..kbbbbk..", "..kcccck..", "..kbbbbk..", "..kcccck.." },
    0x5a7ad8, 0x3a5ab8, 0xffffff, 0x8ab4f0, 0x8ab4f0, 0x6a94d0, 0xe8f0ff, 0x6b4320, 0, 0x8ab4f0, 0xe86a9a },   // pijama
  { { "....kwk...", "..kkyykk..", ".kyyyyyyk.", ".kwwwwwwk.", ".khsssssk.", ".khsssesk.", ".kssssssk.", "..ksssmk..", "..krrrrk..", "..korbok..", "..kocbok..", "..kobbok..", "..kBbbBk.." },
    0xd83a3a, 0xa82a2a, 0xffffff, 0x9a5a2a, 0x8a4a22, 0x6a3416, 0xe8d8b0, 0x6b4320, 0x2aa860, 0x3a3a4a, 0x4a2a14 },   // inverno
  { { "..........", "..kkkkk...", ".kyywyyk..", ".kYYYYYYYY", ".khsssssk.", ".khskkkkk.", ".kssssssk.", "..ksssmk..", "...kook...", "..kooook..", "..kooook..", "..kbbbbk..", "..kbBBbk.." },
    0xff8a2a, 0xd8661a, 0xffd0a0, 0xff6a4a, 0x3a8ad8, 0x2a6ab0, 0xffffff, 0x6b4320, 0, 0xffcc99, 0x8a5a32 },   // verão
  { { ".....kkw..", "...kkyykw.", "..kyyyyyk.", ".kwwwwwwwk", ".khsssssk.", ".khsssesk.", ".kwwwwwwk.", "..kwwwwk..", "...kyyk...", "..kyyyyk..", "..kcccck..", "..kyyyyk..", "..kYyyYk.." },
    0xd83030, 0xa82020, 0xffffff, 0xd83030, 0xd83030, 0xa82020, 0x1a1420, 0x6b4320, 0, 0xd83030, 0x1a1420 },   // papai noel
};
static const int NLOOKS = sizeof(LOOKS) / sizeof(LOOKS[0]);
static const char* LOOK_NAMES[] = { "construtor", "capa de chuva", "pijama", "inverno", "verao", "papai noel" };
static int lookNow = 0;
static uint16_t pc(char c) {
  const Look& L = LOOKS[lookNow];
  switch (c) {
    case 'k': return C(0x1a1420); case 'y': return C(L.y); case 'Y': return C(L.Y); case 'w': return C(L.w);
    case 's': return C(0xffcc99); case 'S': return C(0xe8a070); case 'e': return C(0x1a1420); case 'h': return C(L.h);
    case 'm': return C(0xa04030); case 'o': return C(L.o); case 'b': return C(L.b); case 'B': return C(L.B); case 'c': return C(L.c); case 'r': return C(L.r);
  }
  return 0;
}
// Qual roupa agora: construtor trabalhando; pijama de madrugada; capa na chuva; inverno no frio; verão no calor
static int pickLook(bld::Builder& B) {
  if (S.outfit >= 0 && S.outfit < NLOOKS) return S.outfit;
  bld::Man& m = B.m; String k = wxKind(); float h = hourF();
  bool working = m.carry || (B.task != bld::T_IDLE && B.task != bld::T_NONE && B.task != bld::T_SLEEP);
  if (m.sleeping || (scene::isNight() && (h >= 21.5f || h < 6) && !working)) return 2;
  if (working) return 0;
  if (k == "rain" || k == "storm") return 1;
  if (k == "snow" || W.temp <= 12) return 3;
  if (NOW.tm_mon == 11 && NOW.tm_mday >= 20 && NOW.tm_mday <= 25) return 5;
  if (!scene::isNight() && W.temp >= 30 && (k == "clear" || k == "cloud")) return 4;
  return 0;
}
static void sprite(LGFX_Sprite& s, int hipX, int hipY, int face, bool blink, bool look) {
  int left = hipX - 10, top = hipY - 26;
  for (int r = 0; r < 13; r++) for (int c = 0; c < 10; c++) {
    char ch = LOOKS[lookNow].head[r][face > 0 ? c : 9 - c]; if (ch == '.') continue;
    if (ch == 'e' && blink) ch = 's';
    s.fillRect(left + c * 2, top + r * 2 - ((ch == 'e' && look) ? 2 : 0), 2, 2, pc(ch));
  }
  if (blink) s.fillRect(left + (face > 0 ? 12 : 4), top + 11, 4, 1, pc('k'));
}
// Membro em blocos: de (ax,ay) a (bx,by), largura w, primeiro o contorno
static void limb(LGFX_Sprite& s, int ax, int ay, int bx, int by, int w, uint16_t col, bool outline) {
  int n = max(abs(bx - ax), abs(by - ay)) / 2; if (n < 1) n = 1;
  for (int i = 0; i <= n; i++) {
    int x = (ax + (bx - ax) * i / n) / 2 * 2, y = (ay + (by - ay) * i / n) / 2 * 2;
    if (outline) s.fillRect(x - w / 2 - 1, y - w / 2 - 1, w + 2, w + 2, pc('k')); else s.fillRect(x - w / 2, y - w / 2, w, w, col);
  }
}
static void prop(LGFX_Sprite& s, bld::Builder& B, int hx, int hy, int shX, int shY, int face, int y0, const Pal& p) {
  bld::Man& m = B.m; uint16_t k = pc('k');
  switch (m.prop) {
    case 0: s.fillRect(hx - 2, hy - 5, 6, 6, k); s.fillRect(hx - 1, hy - 4, 4, 4, 0xFFFF); s.fillRect(hx - 1, hy - 4, 4, 1, C(0x6b3a1a)); break;
    case 1: s.fillRect(hx - 6, hy - 3, 12, 6, k); s.fillRect(hx - 5, hy - 2, 10, 4, C(0xb8c0cc)); s.fillRect(hx - 4, hy - 2, 3, 2, C(0x4ac86a)); break;
    case 2: s.fillRect(shX + face * 4 - 9, shY - 8, 18, 14, k); s.fillRect(shX + face * 4 - 8, shY - 7, 16, 12, C(0xf4f2ea)); for (int r = 0; r < 4; r++) s.fillRect(shX + face * 4 - 6, shY - 5 + r * 3, 12, 1, C(0x9a9a9a)); break;
    case 3: limb(s, hx, hy, hx + face * 8, y0 + (int)bld::GY - 4, 2, C(0x8a5a32), false); s.fillRect(hx + face * 8 - 4, y0 + (int)bld::GY - 4, 8, 4, C(0xd8b060)); break;
    case 4: s.fillRect(hx - 3, hy - 4, 8, 6, C(0x2a8a3a)); s.fillRect(hx + 4, hy - 6, 4, 2, C(0x2a8a3a)); break;
    case 5: s.fillRect(shX + face * 2 - 6, shY + 6, 12, 8, C(0xb8652a)); s.fillRect(shX + face * 2 - 1, shY + 8, 3, 3, k); limb(s, shX + face * 6, shY + 8, shX + face * 18, shY + 2, 2, C(0x6b3a1a), false); break;
    case 6: {   // guarda-chuva
      int ux = hx, uy = hy - 26; limb(s, hx, hy, ux, uy, 2, C(0x444444), false);
      uint16_t c = C(0x4a5878), cl = C(0x6a7aa0);
      for (int r = 0; r < 5; r++) { int w = 12 + r * 6; s.fillRect(ux - w / 2, uy + r * 2 - 2, w, 2, r == 0 ? cl : c); }
      s.fillRect(ux - 18, uy + 8, 36, 2, k); break; }
    case 7: s.fillRect(hx - 2, hy - 2, 4, 6, C(0xd8a060)); s.fillRect(hx - 3, hy - 6, 6, 4, C(0xff9ad0)); break;
    case 8: s.fillRect(shX - 6, shY - 3, 12, 4, P.acc); break;
    case 9: s.fillRect(hx - 12, hy - 22, 24, 16, k); s.fillRect(hx - 11, hy - 21, 22, 14, C(0x4f8cff)); ptxt(s, "!", hx, hy - 14, 0xFFFF, 1, middle_center); limb(s, hx, hy, hx, hy - 6, 2, C(0x8a5a32), false); break;
    case 10: {   // pipa: linha em degraus, losango vermelho e rabiola
      int kx = ((int)B.kiteX) / 2 * 2, ky = y0 + ((int)B.kiteY) / 2 * 2; uint16_t ln = C(0xd8d8e0);
      int mx = (hx + kx) / 2 - (int)(scene::windS() * 8), my = (hy + ky) / 2 + 14, px0 = hx, py0 = hy;
      for (int i = 1; i <= 10; i++) { float t = i / 10.0f; int qx = (int)((1 - t) * (1 - t) * hx + 2 * t * (1 - t) * mx + t * t * kx), qy = (int)((1 - t) * (1 - t) * hy + 2 * t * (1 - t) * my + t * t * ky);
        int n = max(abs(qx - px0), abs(qy - py0)) / 2; for (int j = 0; j <= n; j++) s.fillRect((px0 + (qx - px0) * j / max(n, 1)) / 2 * 2, (py0 + (qy - py0) * j / max(n, 1)) / 2 * 2, 1, 1, ln); px0 = qx; py0 = qy; }
      uint16_t r1 = C(0xe83a3a), r2 = C(0xb81e2a), hl = C(0xff7a6a);
      for (int r = -7; r <= 7; r++) { int w = (7 - abs(r)) * 2; if (w <= 0) continue; s.fillRect(kx - w / 2 - 1, ky + r * 2 - 1, w + 2, 2, k); s.fillRect(kx - w / 2, ky + r * 2 - 1, w / 2, 2, r < 0 ? hl : r1); s.fillRect(kx, ky + r * 2 - 1, w / 2, 2, r2); }
      s.fillRect(kx - 1, ky - 13, 2, 26, r2);
      for (int i = 1; i <= 6; i++) { int tx = kx - (int)(scene::windS() * i * 4), ty = ky + 14 + i * 4 + (int)(sinf(B.kiteT * 4 + i) * (2 + W.gust * 0.1f)) / 2 * 2; s.fillRect(tx / 2 * 2, ty / 2 * 2, 2, 2, i % 2 ? r1 : C(0xffd23c)); }
      break; }
    case 11: { float ph = fmodf(B.ballT, 0.7f) / 0.7f; int bx = m.x + face * 6, by = y0 + (int)(m.y - 16 - sinf(ph * 3.1416f) * 30); bx = bx / 2 * 2; by = by / 2 * 2;
      s.fillRect(bx - 4, by - 2, 8, 4, k); s.fillRect(bx - 2, by - 4, 4, 8, k); s.fillRect(bx - 3, by - 2, 6, 4, 0xFFFF); s.fillRect(bx - 2, by - 3, 4, 6, 0xFFFF); s.fillRect(bx - 1, by - 1, 2, 2, k); break; }
    case 12: s.fillRect(hx - 3, hy - 3, 6, 6, k); s.fillRect(hx - 2, hy - 2, 4, 4, C(0x8a8a92)); break;
  }
}
static void man(LGFX_Sprite& s, bld::Builder& B, int y0, const Pal& p) {
  bld::Man& m = B.m; int face = m.face >= 0 ? 1 : -1; uint32_t ms = millis();
  int X = ((int)m.x) / 2 * 2, Y = y0 + ((int)m.y) / 2 * 2;
  lookNow = pickLook(B);
  uint16_t k = pc('k'), ov = C(LOOKS[lookNow].legs), sh = pc('o'), sk = pc('s'), boot = C(LOOKS[lookNow].boot);
  // sombra
  if (!m.air && m.y >= bld::GY - 1) s.fillRect(X - 8, y0 + (int)bld::GY - 1, 16, 2, p.day ? C(0x3c8a22) : mix565(p.dim, 0, 0.3f));
  if (m.sleeping) {   // saco de dormir, touca e Z
    s.fillRect(X - 20, Y - 9, 40, 9, k); s.fillRect(X - 19, Y - 8, 38, 7, C(0x3a64c0)); s.fillRect(X - 19, Y - 8, 38, 2, C(0x5a84e0));
    s.fillRect(X + 12, Y - 15, 10, 10, k); s.fillRect(X + 13, Y - 14, 8, 8, sk); s.fillRect(X + 13, Y - 18, 8, 4, C(0x6a8cd8)); s.fillRect(X + 21, Y - 20, 4, 4, 0xFFFF);
    return;
  }
  bool onTop = m.y < bld::GY - 1 && !m.air;
  int crouch = (int)(max(m.crouch, 0.0f) * 3) / 2 * 2;
  int hipY = Y - 12 + crouch, hipX = X;
  if (m.sit > 0.5f) hipY = onTop ? Y - 4 : Y - 4;
  if (m.moving) hipY -= ((int)(fabsf(sinf(m.ph)) * 2)) / 2 * 2;
  if (m.dizzy > 0) hipX += ((ms / 120) % 2) * 2 - 1;
  // pernas
  int fx[2], fy[2];
  for (int i = 0; i < 2; i++) {
    int sgn = i ? 1 : -1;
    if (m.grabbed || m.air) { fx[i] = X + sgn * 4 + (int)(sinf(m.ph + i * 3.14f) * 3); fy[i] = hipY + 9; }
    else if (m.kick > 0 && i == 1) { fx[i] = X + face * 10; fy[i] = hipY + 6; }
    else if (m.sit > 0.5f && onTop) { fx[i] = X + face * (4 + i * 3); fy[i] = hipY + 12; }   // pernas penduradas no segmento
    else if (m.sit > 0.5f) { fx[i] = X + face * (8 + i * 3); fy[i] = Y - 2; }
    else if (m.moving) { float ph = m.ph + i * 3.14159f; fx[i] = X + (int)(sinf(ph) * 5); fy[i] = Y - 2 - (int)(max(0.0f, cosf(ph)) * 3); }
    else { fx[i] = X + sgn * 3; fy[i] = Y - 2; }
  }
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 2; i++) limb(s, hipX + (i ? 2 : -2), hipY, fx[i], fy[i], 4, ov, pass == 0);
  for (int i = 0; i < 2; i++) { int bx = fx[i] / 2 * 2, by = fy[i] / 2 * 2; s.fillRect(bx - 3 + face, by - 1, 8, 5, k); s.fillRect(bx - 2 + face, by, 6, 3, boot); }
  // mãos
  int shY = hipY - 9, shX = hipX, hdY = hipY - 18, h0x, h0y, h1x, h1y; int sw = m.moving ? (int)(sinf(m.ph) * 4) : 0;
  h0x = shX - 6 - sw * face; h0y = shY + 9; h1x = shX + 6 + sw * face; h1y = shY + 9;
  if (m.carry || m.handsUp) { h0x = shX - 6; h0y = hdY - 12; h1x = shX + 6; h1y = hdY - 12; }
  if (m.wave > 0) { h1x = shX + face * 10 + (int)(sinf(ms / 60.0f) * 3); h1y = shY - 10; }
  if (m.grabbed) { int w = (ms / 90) % 2 ? 2 : -2; h0x = shX - 11; h0y = shY - 6 + w; h1x = shX + 11; h1y = shY - 6 - w; }
  if (m.prop == 0 || m.prop == 4 || m.prop == 7) { h1x = shX + face * 8; h1y = shY + 3; }
  if (m.prop == 1) { h0x = X + face * 2 - 6; h0y = Y - 12; h1x = X + face * 2 + 4; h1y = Y - 12; }
  if (m.prop == 2) { h0x = shX + face * 4 - 8; h0y = shY; h1x = shX + face * 4 + 8; h1y = shY; }
  if (m.prop == 3) { h0x = shX + face * 4; h0y = shY + 3; h1x = shX + face * 6; h1y = shY + 9; }
  if (m.prop == 5) { h0x = shX + face * 10; h0y = shY + 6; h1x = shX + face * 2; h1y = shY + 9 + ((ms / 120) % 2) * 2; }
  if (m.prop == 6) { h0x = shX + face * 5; h0y = shY + 1; h1x = shX + face * 6; h1y = shY - 1; }
  if (m.prop == 8) { h0x = shX - 3; h0y = shY + 1; h1x = shX + 3; h1y = shY + 1; }
  if (m.prop == 9) { h0x = shX - 3; h0y = hdY - 14; h1x = shX + 3; h1y = hdY - 16; }
  if (m.prop == 10) { h0x = shX + face * 5; h0y = shY + 4; h1x = shX + face * 10; h1y = shY - 4; }
  if (m.prop == 11) { h0x = shX - 10; h0y = shY + 4; h1x = shX + 10; h1y = shY + 4; }
  if (m.throwArm > 0) { h1x = shX - face * (4 + (int)(8 * m.throwArm)); h1y = shY - 2 - (int)(8 * m.throwArm); }
  else if (m.throwArm < 0) { h1x = shX + face * 13; h1y = shY - 3; }
  if (m.shy) { h1x = shX + face * 2; h1y = hdY - 12; }
  bool behind = m.prop == 6 || m.prop == 10 || m.prop == 3;
  if (behind) prop(s, B, h1x, h1y, shX, shY, face, y0, p);
  // corpo
  sprite(s, hipX, hipY, face, (ms / 120) % 32 == 0, m.lookUp);
  if (musicOn() && lookNow != 0 && !m.grabbed) {   // fone de ouvido quando tem música tocando
    int l = hipX - 10, t = hipY - 26, cx = face > 0 ? l + 6 : l + 8;
    s.fillRect(l + 2, t - 2, 16, 2, k); s.fillRect(l, t, 2, 8, k); s.fillRect(l + 18, t, 2, 8, k);
    s.fillRect(cx - 2, t + 8, 6, 8, k); s.fillRect(cx - 1, t + 9, 4, 6, C(0x1ed760));
  }
  // braços
  for (int pass = 0; pass < 2; pass++) { limb(s, shX - 4, shY, h0x, h0y, 4, sh, pass == 0); limb(s, shX + 4, shY, h1x, h1y, 4, sh, pass == 0); }
  s.fillRect(h0x / 2 * 2 - 2, h0y / 2 * 2 - 2, 4, 4, sk); s.fillRect(h1x / 2 * 2 - 2, h1y / 2 * 2 - 2, 4, 4, sk);
  if (!behind && m.prop >= 0) prop(s, B, h1x, h1y, shX, shY, face, y0, p);
  if (m.carry) { int cx = (h0x + h1x) / 2 / 2 * 2, cy = (h0y + h1y) / 2 / 2 * 2 - 4; seg(s, cx, cy, false, true, 0, p, 26); seg(s, cx, cy, false, true, 2, p, 26); seg(s, cx, cy, false, true, 3, p, 26); }
  // balão de fala
  if (m.emoteT > 0 && m.emote[0]) {
    int bx = hipX + 6, by = hdY - 34; s.fillRect(bx, by, 26, 16, k); s.fillRect(bx + 2, by + 2, 22, 12, 0xFFFF); s.fillRect(bx + 2, by + 16, 4, 2, k); s.fillRect(bx + 2, by + 14, 2, 2, 0xFFFF);
    ptxt(s, m.emote, bx + 13, by + 8, k, 1, middle_center);
  }
}

// ─── Barra de baixo: temperatura e condição à esquerda, alarme à direita ──
static String condName() {
  String k = wxKind();
  if (k == "rain") return "CHUVA"; if (k == "storm") return "TEMPESTADE"; if (k == "snow") return "NEVE"; if (k == "fog") return "NEBLINA";
  if (k == "cloud") return "NUBLADO"; return scene::isNight() ? "LIMPO" : "SOL";
}
static String nextAlarm() {
  if (simOn) return "18:00";
  int nowM = NOW.tm_hour * 60 + NOW.tm_min, best = 1 << 20; String nm;
  for (auto& e : agenda::events) if (e.alarm) { for (int dd = 0; dd < 8; dd++) { int wd = (NOW.tm_wday + dd) % 7; if (e.days ? !((e.days >> wd) & 1) : dd > 0) continue; int m = dd * 1440 + e.min - nowM; if (m > 0 && m < best) { best = m; nm = pad2(e.min / 60) + ":" + pad2(e.min % 60); } } }
  return nm;
}
static void bell(LGFX_Sprite& s, int x, int y, uint16_t c) { s.fillRect(x + 4, y, 4, 2, c); s.fillRect(x + 2, y + 2, 8, 8, c); s.fillRect(x, y + 10, 12, 2, c); s.fillRect(x + 4, y + 12, 4, 2, c); }
static void bottomBar(LGFX_Sprite& s, int y0, const Pal& p) {
  int y = y0 + BAR_Y; uint16_t bg = p.day ? C(0x14223a) : 0x0000;
  s.fillRect(0, y, SW, SH - y, bg); s.fillRect(0, y, SW, 2, p.day ? C(0x0a1424) : mix565(p.dim, 0xFFFF, 0.12f));
  pxIcon(s, 14, y + 12, 1, wxKind(), scene::isNight(), bg);
  String t = String(W.temp); ptxt(s, t, 28, y + 6, p.text, 2); int tx = 28 + t.length() * 12; degree(s, tx + 1, y + 6, 1, p.text); ptxt(s, "C " + condName(), tx + 6, y + 6, p.text, 2);
  spot::Now n = spot::view();
  if (n.ok && n.playing && n.title.length()) {   // tocando no Spotify: nota e nome da música passando
    int x0 = tx + 18 + 24; if (x0 < 80) x0 = 80;
    s.fillRect(tx + 18, y + 4, SW - tx - 18, 18, bg);   // esconde o nome do tempo, fica só a temperatura
    uint16_t g = C(0x1ed760);
    s.fillRect(x0 - 14, y + 6, 2, 10, g); s.fillRect(x0 - 12, y + 6, 6, 2, g); s.fillRect(x0 - 8, y + 6, 2, 8, g); s.fillRect(x0 - 18, y + 14, 6, 4, g); s.fillRect(x0 - 12, y + 12, 6, 4, g);
    String t = ascii(n.title + "  -  " + n.artist); t.toUpperCase();
    int w = SW - 6 - x0, tw = t.length() * 12;
    s.setClipRect(x0, y + 2, w, 20);
    if (tw <= w) ptxt(s, t, x0, y + 6, p.text, 2);
    else { int off = (int)((millis() / 30) % (tw + 48)); ptxt(s, t, x0 - off, y + 6, p.text, 2); ptxt(s, t, x0 - off + tw + 48, y + 6, p.text, 2); }
    s.clearClipRect();
    if (n.dur) s.fillRect(0, y, (int)(SW * (float)spot::progress(n) / n.dur), 2, g);
    return;
  }
  String a = nextAlarm(); uint16_t ac = a.length() ? p.text : mix565(p.text, bg, 0.6f);
  ptxt(s, a.length() ? a : String("--:--"), 314, y + 6, ac, 2, top_right); bell(s, 314 - 60 - 16, y + 6, ac);
}

// ─── O mostrador inteiro ───────────────────────────────────────────────────
static void drawClock(LGFX_Sprite& s, bld::Builder& B, int y0) {
  Pal p = pal(); drawBack(s, y0, p);
  // dígitos em 4 camadas (o brilho fica por baixo de tudo)
  for (int layer = 0; layer < 4; layer++) {
    for (int i = 0; i < 28; i++) {
      int d = i / 7; if (B.target[d] < 0 && !B.slots[i]) continue;
      bld::Slot sl = bld::slot(d, i % 7); seg(s, (int)sl.x / 2 * 2, y0 + (int)sl.y / 2 * 2, sl.vert, B.slots[i], layer, p);
    }
    // dois pontos
    bool on = true; int cx = (int)bld::COLX + 1;
    for (int j = 0; j < 2; j++) { int cy = y0 + (int)(bld::TOP + bld::DH * (j ? 0.7f : 0.3f)) / 2 * 2;
      if (layer == 0 && p.halo) s.fillRect(cx - 7, cy - 7, 14, 14, p.glow);
      if (layer == 2) s.fillRect(cx - 5, cy - 5, 10, 10, p.day ? C(0x3a2206) : p.edge);
      if (layer == 3 && on) { s.fillRect(cx - 4, cy - 4, 8, 8, p.mid); s.fillRect(cx - 2, cy - 2, 4, 4, p.core); } }
  }
  crate(s, y0, p);
  // pedrinha, barras soltas e voando
  s.fillRect((int)B.pebX / 2 * 2 - 3, y0 + (int)B.pebY / 2 * 2 - 3, 6, 4, pc('k')); s.fillRect((int)B.pebX / 2 * 2 - 2, y0 + (int)B.pebY / 2 * 2 - 2, 4, 2, C(0x9a9aa4));
  auto bar = [&](bld::Bar& b) { float c = cosf(b.a) * bld::BL, n = sinf(b.a) * bld::BL; int ax = (int)(b.x - c), ay = y0 + (int)(b.y - n), bx = (int)(b.x + c), by = y0 + (int)(b.y + n);
    limb(s, ax, ay, bx, by, 6, p.mid, true); limb(s, ax, ay, bx, by, 6, p.mid, false); limb(s, ax, ay, bx, by, 2, p.core, false); };
  for (int i = 0; i < B.nLoose; i++) bar(B.loose[i]);
  for (int i = 0; i < B.nFly; i++) bar(B.flying[i]);
  man(s, B, y0, p);
  // partículas (quadradinhos)
  for (int i = 0; i < B.nParts; i++) {
    bld::Part& q = B.parts[i]; int x = (int)q.x / 2 * 2, y = y0 + (int)q.y / 2 * 2;
    switch (q.k) {
      case 1: ptxt(s, "z", x, y, q.col, 1, middle_center); break;
      case 2: s.fillRect(x, y + 2, 4, 4, q.col); s.fillRect(x + 2, y - 4, 2, 6, q.col); break;
      case 3: s.fillRect(x - 3, y - 2, 2, 2, q.col); s.fillRect(x + 1, y - 2, 2, 2, q.col); s.fillRect(x - 3, y, 6, 2, q.col); s.fillRect(x - 1, y + 2, 2, 2, q.col); break;
      case 5: s.fillRect(x, y, 2, 2, q.col); s.fillRect(x - (int)(q.vx * 0.04f) / 2 * 2, y - (int)(q.vy * 0.04f) / 2 * 2, 2, 2, mix565(q.col, 0, 0.5f)); break;
      default: s.fillRect(x, y, 2, 2, q.col);
    }
  }
  drawFront(s, y0, B, p);
  bottomBar(s, y0, p);
}


// ─── Kit das telas internas (mesmo estilo do relógio) ──────────────────────
// Fundo preto, título em pixel com pontilhado, caixas de canto em degrau e
// números de 7 segmentos com a cor do relógio (âmbar de dia, ciano à noite/chuva).
struct UiTheme { const char* name; uint32_t bg, panel, line, txt, sub, dim, acc; };   // acc 0 = cor do relógio
static const UiTheme UIT[] = {
  { "automatica", 0x000000, 0x0c1626, 0x2a3a56, 0xe8eef6, 0x8a98ac, 0x4a5670, 0 },
  { "marinho",    0x0a1730, 0x13264a, 0x2e4a7a, 0xeef4ff, 0x9fb4d6, 0x506890, 0xffbe1e },
  { "grafite",    0x1a1c20, 0x26292f, 0x40444c, 0xf0f0f0, 0xa0a4ac, 0x5a5e66, 0x46e6ff },
  { "floresta",   0x0b1a10, 0x14301c, 0x2a5236, 0xeaffee, 0x9cc8a6, 0x4e7a5a, 0x8ad84a },
  { "vinho",      0x1e0a14, 0x341424, 0x5a2a40, 0xfff0f6, 0xd0a0b6, 0x7a4a60, 0xff7ab0 },
  { "neon",       0x140a28, 0x24123e, 0x4a2a7a, 0xfff0ff, 0xc0a0e0, 0x6a4a9a, 0xff4fd8 },
  { "ceu",        0x2a64a8, 0x1c4a86, 0x6a9ad0, 0xffffff, 0xd8e8ff, 0x9ab8de, 0xffd23c },
};
static const int NUIT = sizeof(UIT) / sizeof(UIT[0]);
static const UiTheme& uit() { return UIT[constrain(S.uiTheme, 0, NUIT - 1)]; }
static uint16_t uiBgC() { return C(uit().bg); }
static uint16_t acc() { return uit().acc ? C(uit().acc) : pal().mid; }
static uint16_t accOff() { return uit().acc ? mix565(C(uit().acc), uiBgC(), 0.78f) : pal().dim; }
static uint16_t accHi() { return uit().acc ? mix565(C(uit().acc), 0xFFFF, 0.6f) : pal().core; }
static uint16_t accEdge() { return uit().acc ? mix565(C(uit().acc), 0x0000, 0.4f) : pal().edge; }
static uint16_t uiPanel() { return C(uit().panel); }
static uint16_t uiLine() { return C(uit().line); }
static uint16_t uiTxt() { return C(uit().txt); }
static uint16_t uiSub() { return C(uit().sub); }
static uint16_t uiDim() { return C(uit().dim); }
static void dots(LGFX_Sprite& s, int x0, int x1, int y, uint16_t c) { for (int x = x0 / 2 * 2; x < x1; x += 4) s.fillRect(x, y, 2, 2, c); }
static void uiBg(LGFX_Sprite& s, int Y, const String& title, const String& right = "") {
  s.fillRect(0, Y, SW, CH, uiBgC());
  int tw = title.length() * 12; if (title.length()) ptxt(s, title, 8, Y + 5, acc(), 2);
  int rx = 312; if (right.length()) { ptxt(s, right, 312, Y + 9, uiSub(), 1, top_right); rx = 312 - (int)ascii(right).length() * 6 - 8; }
  dots(s, title.length() ? 8 + tw + 8 : 8, rx, Y + 11, uiLine());
}
// Caixa com cantos em degrau: borda de 2 px e miolo
static void box(LGFX_Sprite& s, int x, int y, int w, int h, uint16_t fill, uint16_t border) {
  s.fillRect(x + 4, y, w - 8, h, border); s.fillRect(x, y + 4, w, h - 8, border); s.fillRect(x + 2, y + 2, w - 4, h - 4, border);
  s.fillRect(x + 4, y + 2, w - 8, h - 4, fill); s.fillRect(x + 2, y + 4, w - 4, h - 8, fill);
}
// Números de 7 segmentos pequenos (mesmo desenho dos dígitos do relógio)
static const uint8_t SEG7[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };   // bits a b c d e f g
static int seg7W(const String& t, int w) { int n = 0; for (unsigned i = 0; i < t.length(); i++) { char c = t[i]; n += c == ':' ? w / 2 : c == '.' ? w / 3 : w + w / 4; } return n - w / 4; }
static void seg7(LGFX_Sprite& s, const String& t, int x, int y, int w, int h, int ht, uint16_t on, uint16_t off, uint16_t hi, textdatum_t d = top_left) {
  int tot = seg7W(t, w); if (d == top_center) x -= tot / 2; else if (d == top_right) x -= tot;
  int T = (2 * ht + 1) * U;
  for (unsigned i = 0; i < t.length(); i++) {
    char c = t[i];
    if (c == ':') { int cx = x + w / 4 - T / 2; s.fillRect(cx, y + h / 3 - T / 2, T, T, on); s.fillRect(cx, y + 2 * h / 3 - T / 2, T, T, on); x += w / 2; continue; }
    if (c == '.') { s.fillRect(x + w / 6 - T / 2, y + h - T, T, T, on); x += w / 3; continue; }
    if (c < '0' || c > '9') { x += w + w / 4; continue; }
    uint8_t m = SEG7[c - '0']; int hl = w - T - 2, vl = h / 2 - T / 2 - 2;
    int hx = x + w / 2, ya = y + T / 2, yg = y + h / 2, yd = y + h - T / 2, xl = x + T / 2, xr = x + w - T / 2, yu = y + (T + h) / 4, yl = y + (3 * h - T) / 4;
    struct S7 { int cx, cy; bool v; } P7[7] = { { hx, ya, false }, { xr, yu, true }, { xr, yl, true }, { hx, yd, false }, { xl, yl, true }, { xl, yu, true }, { hx, yg, false } };
    for (int k = 0; k < 7; k++) {
      bool lit = (m >> k) & 1; int len = P7[k].v ? vl : hl;
      hexBar(s, P7[k].cx, P7[k].cy, len, P7[k].v, ht, lit ? on : off);
      if (lit && ht >= 1) hexBar(s, P7[k].cx, P7[k].cy, len - 2 * U * ht - 4, P7[k].v, 0, hi);
    }
    x += w + w / 4;
  }
}

// ─── Aviso na tela (cartão) e alarme, em pixel ─────────────────────────────
static void srcIcon(LGFX_Sprite& s, int x, int y, int si, uint16_t col) {   // 24 x 24
  box(s, x, y, 24, 24, col, mix565(col, 0x0000, 0.45f));
  uint16_t w = 0xFFFF;
  switch (si) {
    case 1: s.fillRect(x + 5, y + 7, 14, 10, w); s.fillRect(x + 7, y + 9, 2, 2, col); s.fillRect(x + 9, y + 11, 2, 2, col); s.fillRect(x + 11, y + 12, 2, 2, col); s.fillRect(x + 13, y + 11, 2, 2, col); s.fillRect(x + 15, y + 9, 2, 2, col); break;  // envelope
    case 2: s.fillRect(x + 7, y + 5, 10, 2, w); s.fillRect(x + 5, y + 7, 2, 10, w); s.fillRect(x + 17, y + 7, 2, 10, w); s.fillRect(x + 7, y + 17, 10, 2, w); s.fillRect(x + 4, y + 18, 4, 2, w);
            s.fillRect(x + 9, y + 9, 2, 3, w); s.fillRect(x + 10, y + 12, 3, 2, w); s.fillRect(x + 13, y + 13, 2, 2, w); break;   // balão com fone
    case 3: s.fillRect(x + 5, y + 6, 14, 13, w); s.fillRect(x + 5, y + 6, 14, 4, C(0xff5a5a)); s.fillRect(x + 8, y + 4, 2, 4, w); s.fillRect(x + 14, y + 4, 2, 4, w);
            for (int r = 0; r < 2; r++) for (int c = 0; c < 3; c++) s.fillRect(x + 7 + c * 4, y + 12 + r * 3, 2, 2, col); break;   // calendário
    case 4: s.fillRect(x + 5, y + 6, 14, 10, w); s.fillRect(x + 7, y + 16, 4, 2, w); s.fillRect(x + 7, y + 18, 2, 2, w); s.fillRect(x + 8, y + 9, 8, 2, col); s.fillRect(x + 8, y + 12, 5, 2, col); break;   // balão
    case 6: s.fillRect(x + 5, y + 6, 10, 2, w); s.fillRect(x + 9, y + 8, 2, 10, w); s.fillRect(x + 15, y + 9, 5, 6, w); s.fillRect(x + 16, y + 6, 3, 2, w); break;   // T de Teams
    case 7: for (int k = 0; k < 3; k++) s.fillRect(x + 6 + k, y + 7 + k * 4, 12 - k * 2, 2, w); break;   // ondas do Spotify
    default: s.fillRect(x + 11, y + 5, 2, 9, w); s.fillRect(x + 11, y + 16, 2, 2, w); s.fillRect(x + 10, y + 5, 4, 2, w);   // !
  }
}
static void banner(LGFX_Sprite& s) {
  using namespace agenda;
  if (!showing) return;
  int si = srcIndex(cur.src); uint16_t col = C(SRC_COL[si % NSRC]);
  float kin = min(1.0f, curT / 0.3f), kout = curLife > 1e8 ? 0 : max(0.0f, (curT - curLife + 0.35f) / 0.35f);
  int h = 54, y = SB + 4 - (int)((h + 30) * (1 - kin)) - (int)((h + 30) * kout); y = y / 2 * 2;
  int x = 6, w = 308;
  s.fillRect(x + 4, y + 4, w - 4, h, 0x0000);   // sombra dura
  box(s, x, y, w, h, uiPanel(), (cur.prio >= 5 && ((int)(curT * 3) & 1)) ? 0xFFFF : col);
  s.fillRect(x + 4, y + 4, 4, h - 8, col);
  srcIcon(s, x + 14, y + 8, si, col);
  struct tm t; time_t tt = cur.at; localtime_r(&tt, &t);
  String head = String(SRC_NAME[si % NSRC]); head.toUpperCase(); if (cur.from.length()) head += " - " + ascii(cur.from);
  s.fillRect(x + 46, y + 6, w - 54, 10, uiPanel());
  while (head.length() > 1 && (int)head.length() * 6 > w - 100) head.remove(head.length() - 1);
  ptxt(s, head, x + 46, y + 8, col, 1); ptxt(s, pad2(t.tm_hour) + ":" + pad2(t.tm_min), x + w - 10, y + 8, uiSub(), 1, top_right);
  s.setFont(&fonts::Font0); s.setTextSize(2); String ti = ascii(cur.title); while (ti.length() > 1 && (int)ti.length() * 12 > w - 56) ti.remove(ti.length() - 1);
  ptxt(s, ti, x + 46, y + 20, uiTxt(), 2);
  if (cur.msg.length()) { String m = ascii(cur.msg); while (m.length() > 1 && (int)m.length() * 6 > w - 56) m.remove(m.length() - 1); ptxt(s, m, x + 46, y + 40, uiSub(), 1); }
  if (curLife < 1e8) { int bw = (int)((w - 16) * (1 - curT / curLife)) / 2 * 2; s.fillRect(x + 8, y + h - 4, bw, 2, col); }
}
static void alarm(LGFX_Sprite& s) {
  using namespace agenda;
  if (!alarmOn) return;
  bool blink = ((int)(alarmT * 2.5f)) & 1;
  uint16_t bg = uiBgC(), red = C(0xff5a5a);
  s.fillRect(0, 0, SW, SH, bg);
  for (int y = 0; y < SH; y += 8) s.fillRect(0, y, SW, 2, mix565(bg, red, blink ? 0.16f : 0.06f));
  box(s, 20, 20, 280, 200, uiPanel(), blink ? red : uiLine());
  // sino que balança
  int bx = 160 + (blink ? -4 : 4), by = 40; uint16_t bc = C(0xffd23c);
  s.fillRect(bx - 2, by, 4, 4, bc); s.fillRect(bx - 8, by + 4, 16, 4, bc); s.fillRect(bx - 10, by + 8, 20, 12, bc); s.fillRect(bx - 14, by + 20, 28, 4, bc); s.fillRect(bx - 3, by + 24, 6, 4, bc);
  if (blink) { s.fillRect(bx - 22, by + 6, 2, 6, bc); s.fillRect(bx + 20, by + 6, 2, 6, bc); s.fillRect(bx - 26, by + 10, 2, 6, bc); s.fillRect(bx + 24, by + 10, 2, 6, bc); }
  int h = S.h24 ? NOW.tm_hour : (NOW.tm_hour % 12 ? NOW.tm_hour % 12 : 12);
  seg7(s, pad2(h) + ":" + pad2(NOW.tm_min), 160, 80, 34, 60, 1, acc(), accOff(), accHi(), top_center);
  String lb = ascii(alarmLabel.length() ? alarmLabel : String("Alarme")); lb.toUpperCase(); while (lb.length() > 1 && lb.length() * 12 > 250) lb.remove(lb.length() - 1);
  ptxt(s, lb, 160, 156, uiTxt(), 2, top_center);
  ptxt(s, "TOQUE NA TELA OU BATA PALMA", 160, 178, uiSub(), 1, top_center);
  int pw = (int)(232 * min(1.0f, alarmT / 12)) / 2 * 2; s.fillRect(44, 196, 232, 6, uiLine()); s.fillRect(44, 196, pw, 6, red);
}

}  // namespace px
