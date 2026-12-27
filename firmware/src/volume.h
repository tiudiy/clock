// volume.h — controle de volume do Spotify (−, barra que arrasta e +), usado na gaveta e na tela Música.
// Incluído no main.cpp antes de pages.h.
#pragma once

struct Rect { int x, y, w, h; bool in(int px, int py, int m = 0) const { return px >= x - m && px < x + w + m && py >= y - m && py < y + h + m; } };

struct VolCtl {
  Rect menos, mais, barra; int blocos, hMin;   // blocos: quantos quadradinhos tem a barra; hMin: altura do primeiro
  bool drag = false; int dragVol = 0;
  VolCtl(Rect a, Rect b, Rect c, int n, int h) : menos(a), mais(b), barra(c), blocos(n), hMin(h) {}
  int at(int x) const { return constrain((int)lroundf((x - barra.x) * 20.0f / barra.w) * 5, 0, 100); }
  int shown() const { return drag ? dragVol : spot::view().vol; }   // -1 = o aparelho não deixa mudar
  bool down(int x, int y) { drag = spot::view().vol >= 0 && barra.in(x, y, 4); if (drag) dragVol = at(x); return drag; }
  void move(int x) { if (drag) dragVol = at(x); }
  bool up() { if (!drag) return false; drag = false; spot::setVol(dragVol); audio::sfx("tap"); return true; }
  bool tap(int x, int y) {
    int v = spot::view().vol; if (v < 0) return false;
    if (menos.in(x, y, 4)) spot::setVol(max(0, v - 10)); else if (mais.in(x, y, 4)) spot::setVol(min(100, v + 10)); else return false;
    audio::sfx("tap"); return true;
  }
  void draw(LGFX_Sprite& s, int ox = 0) const {
    int v = shown(); bool has = v >= 0; uint16_t c = has ? px::uiTxt() : px::uiDim();
    for (const Rect* r : { &menos, &mais }) {
      px::box(s, r->x + ox, r->y, r->w, r->h, px::uiPanel(), px::uiLine()); int cx = r->x + ox + r->w / 2, cy = r->y + r->h / 2;
      s.fillRect(cx - 7, cy - 2, 14, 4, c); if (r == &mais) s.fillRect(cx - 2, cy - 7, 4, 14, c);
    }
    int st = barra.w / blocos, base = barra.y + barra.h / 2 + 9;
    for (int i = 0; i < blocos; i++) { int h = hMin + i * 12 / (blocos - 1) / 2 * 2; s.fillRect(barra.x + ox + i * st, base - h, st - 2, h, has && v * blocos > i * 100 ? C(0x1ed760) : px::uiLine()); }
  }
};
