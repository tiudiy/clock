// drawer.h — gaveta do Spotify na tela da hora: entra pela direita, por cima do relógio, com música, controles e volume.
// Abre na bolinha do canto ou no nome da música que passa embaixo; fecha no X, tocando fora, arrastando para a
// direita ou sozinha depois de um tempo sem toque. Incluído no main.cpp depois de pages.h.
#pragma once

namespace gaveta {

static const int GW = 212, X0 = SW - GW, PAD = 10, IW = GW - 2 * PAD;   // largura, borda esquerda aberta, margem, miolo
static const int DOT_X = 304, DOT_Y = SB + 14;                          // bolinha
static const uint32_t IDLE_MS = 15000;
static const Rect R_X    = { X0 + GW - 40, SB + 4, 36, 30 };
static const Rect R_PREV = { X0 + PAD,       SB + 100, 58, 38 };
static const Rect R_PLAY = { X0 + PAD + 67,  SB + 100, 58, 38 };
static const Rect R_NEXT = { X0 + PAD + 134, SB + 100, 58, 38 };
static VolCtl vol({ X0 + PAD, SB + 158, 36, 32 }, { X0 + PAD + 156, SB + 158, 36, 32 }, { X0 + PAD + 44, SB + 158, 104, 32 }, 13, 6);

static bool open = false; static float k = 0;      // k: 0 fechada, 1 aberta
static uint32_t lastUse = 0;
static int px0 = 0, py0 = 0;

static bool available() { return page == 0 && timeOk && (simOn ? spot::demoPlay : S.spRef.length() > 0); }
static bool stripOn() { return S.face == 0 && px::musicOn(); }
// Lugares que abrem a gaveta: a bolinha e, com música tocando, a faixa de baixo
static bool hot(int x, int y) {
  if (open || !available()) return false;
  return (x >= DOT_X - 24 && y >= SB && y < DOT_Y + 13 /* logo abaixo fica o atalho dos jogos */) || (stripOn() && y >= SB + px::BAR_Y - 4);
}
static void show() { open = true; vol.drag = false; lastUse = millis(); if (!simOn) spot::wake = true; audio::sfx("tap"); }
static void hide(bool snd = true) { if (open && snd) audio::sfx("tap"); open = false; vol.drag = false; }
static void reset() { open = false; vol.drag = false; k = 0; }

// Toques com a gaveta aberta. type: 0 encostou, 1 arrastou, 2 soltou
static void pointer(int type, int x, int y) {
  lastUse = millis();
  if (type == 0) { px0 = x; py0 = y; vol.down(x, y); return; }
  if (type == 1) { vol.move(x); return; }
  if (vol.up()) return;
  int dx = x - px0, dy = y - py0;
  if (dx > 40 && dx > abs(dy)) { hide(); return; }
  if (abs(dx) >= 14 || abs(dy) >= 14) return;
  if (x < X0 || R_X.in(x, y, 6)) { hide(); return; }
  if (R_PREV.in(x, y, 4)) spot::cmd(3);
  else if (R_PLAY.in(x, y, 4)) spot::toggle();
  else if (R_NEXT.in(x, y, 4)) spot::cmd(2);
  else { vol.tap(x, y); return; }
  audio::sfx("tap");
}

// Ícones em blocos de 2 px. cx,cy = centro
static void tri(LGFX_Sprite& s, int cx, int cy, int dir, uint16_t c) { for (int i = 0; i < 7; i++) s.fillRect(cx + dir * (i * 2 - 6) - 1, cy - (14 - i * 2), 2, (14 - i * 2) * 2, c); }
static void note(LGFX_Sprite& s, int x, int y, uint16_t c) { s.fillRect(x, y, 2, 8, c); s.fillRect(x + 6, y, 2, 6, c); s.fillRect(x, y, 8, 2, c); s.fillRect(x - 2, y + 6, 4, 4, c); s.fillRect(x + 4, y + 4, 4, 4, c); }
static void dot(LGFX_Sprite& s, bool playing) {
  uint16_t g = playing ? C(0x1ed760) : C(0x5f8f72), o = C(0x0a1424); int x = DOT_X, y = DOT_Y;
  auto disc = [&](int r, uint16_t c) { s.fillRect(x - r + 4, y - r, 2 * r - 8, 2 * r, c); s.fillRect(x - r, y - r + 4, 2 * r, 2 * r - 8, c); s.fillRect(x - r + 2, y - r + 2, 2 * r - 4, 2 * r - 4, c); };
  disc(12, o); disc(10, g); note(s, x - 3, y - 5, o);
}

static void draw(LGFX_Sprite& s, float dt) {
  if (!available()) { reset(); return; }
  if (open && !simOn && !ptrDown() && millis() - lastUse > IDLE_MS) hide(false);
  k = open ? min(1.0f, k + dt / 0.2f) : max(0.0f, k - dt / 0.16f);
  spot::Now n = spot::view();
  if (k <= 0) { dot(s, n.playing); return; }
  float e = 1 - (1 - k) * (1 - k); int ox = (int)(GW * (1 - e)) / 2 * 2, x0 = X0 + ox, xi = x0 + PAD, Y = SB;
  uint16_t g = C(0x1ed760), bg = px::uiBgC(), ink = C(0x0a0e18);
  s.fillRect(x0 - 4, Y, 4, CH, 0x0000); s.fillRect(x0, Y, SW - x0, CH, bg); s.fillRect(x0, Y, 2, CH, g);
  auto bt = [&](const Rect& r, bool primary) { px::box(s, r.x + ox, r.y, r.w, r.h, primary ? g : px::uiPanel(), primary ? mix565(g, 0x0000, 0.35f) : px::uiLine()); return primary ? ink : px::uiTxt(); };
  // cabeçalho
  px::srcIcon(s, xi, Y + 7, 7, g);
  px::ptxt(s, n.playing ? "TOCANDO" : "PAUSADO", xi + 32, Y + 12, px::uiTxt(), 2);
  { uint16_t c = bt(R_X, false); int cx = R_X.x + ox + R_X.w / 2, cy = R_X.y + R_X.h / 2; for (int i = -4; i <= 3; i++) { s.fillRect(cx + i * 2, cy + i * 2, 2, 2, c); s.fillRect(cx + i * 2, cy - i * 2 - 2, 2, 2, c); } }
  // música
  if (n.title.length()) { String T = n.title; T.toUpperCase(); pg::marquee(s, T, xi, Y + 42, IW, px::uiTxt(), 2); pg::marquee(s, n.artist, xi, Y + 62, IW, g, 1); }
  else { px::ptxt(s, "NADA TOCANDO", xi, Y + 42, px::uiSub(), 2); px::ptxt(s, "Abra o Spotify em um aparelho", xi, Y + 62, px::uiDim(), 1); }
  uint32_t pr = spot::progress(n);
  s.fillRect(xi, Y + 76, IW, 4, px::uiLine()); if (n.dur) s.fillRect(xi, Y + 76, (int)((float)IW * pr / n.dur) / 2 * 2, 4, g);
  px::ptxt(s, px::mmssMs(pr), xi, Y + 85, px::uiSub(), 1); px::ptxt(s, px::mmssMs(n.dur), xi + IW, Y + 85, px::uiSub(), 1, top_right);
  // controles
  { uint16_t c = bt(R_PREV, false); int cx = R_PREV.x + ox + R_PREV.w / 2, cy = R_PREV.y + R_PREV.h / 2; s.fillRect(cx - 10, cy - 12, 4, 24, c); tri(s, cx + 3, cy, -1, c); }
  { uint16_t c = bt(R_PLAY, true); int cx = R_PLAY.x + ox + R_PLAY.w / 2, cy = R_PLAY.y + R_PLAY.h / 2; if (n.playing) { s.fillRect(cx - 9, cy - 12, 6, 24, c); s.fillRect(cx + 3, cy - 12, 6, 24, c); } else tri(s, cx + 1, cy, 1, c); }
  { uint16_t c = bt(R_NEXT, false); int cx = R_NEXT.x + ox + R_NEXT.w / 2, cy = R_NEXT.y + R_NEXT.h / 2; s.fillRect(cx + 6, cy - 12, 4, 24, c); tri(s, cx - 3, cy, 1, c); }
  // volume
  int v = vol.shown(); bool has = v >= 0;
  px::ptxt(s, "VOLUME", xi, Y + 146, has ? px::uiSub() : px::uiDim(), 1); px::ptxt(s, has ? String(v) + "%" : String("--"), xi + IW, Y + 146, has ? px::uiTxt() : px::uiDim(), 1, top_right);
  vol.draw(s, ox);
  // recado: erro do último comando ou o aparelho que está tocando
  const char* er = spot::noteNow(); String d = er ? String(er) : !has && n.dev.length() ? "Volume so no aparelho" : n.dev.length() ? "Em " + n.dev : String("");
  if (d.length()) pg::marquee(s, d, xi, Y + 199, IW, er ? C(0xffa81e) : px::uiSub(), 1);
}

}  // namespace gaveta
