// pages.h — as telas extras, no jeito do Sulphon: Céu, Foco, Timer, Cronômetro, Mundo,
// Calendário e Respirar. Incluído no main.cpp depois de btn(), que desenha os botões de toque.
#pragma once

namespace pg {

static const char* DL[] = { "domingo", "segunda", "terca", "quarta", "quinta", "sexta", "sabado" };
static const char* ML[] = { "janeiro", "fevereiro", "marco", "abril", "maio", "junho", "julho", "agosto", "setembro", "outubro", "novembro", "dezembro" };
static void big(LGFX_Sprite& s, const String& t, int x, int y, uint16_t c, const lgfx::IFont* f = &fonts::FreeSansBold24pt7b, textdatum_t d = middle_center) { s.setFont(f); s.setTextDatum(d); s.setTextColor(c); s.drawString(t, x, y); }
static String mmss(long sec) { if (sec < 0) sec = 0; return pad2(sec / 60) + ":" + pad2(sec % 60); }
// Arco de 0 a deg graus a partir do topo, no sentido horário
static void arcTop(LGFX_Sprite& s, int x, int y, int r0, int r1, float deg, uint16_t c) {
  deg = clampf(deg, 0, 360); if (deg < 0.5f) return;
  s.fillArc(x, y, r0, r1, 270, 270 + min(90.0f, deg), c);
  if (deg > 90) s.fillArc(x, y, r0, r1, 0, deg - 90, c);
}
static void ring(LGFX_Sprite& s, int x, int y, int r, int w, float f, uint16_t on, uint16_t off) {
  s.fillArc(x, y, r - w, r, 0, 360, off);
  arcTop(s, x, y, r - w, r, 360 * clampf(f, 0, 1), on);
  float a = (-90 + 360 * clampf(f, 0, 1)) * 0.01745f; s.fillCircle(x + cosf(a) * (r - w / 2.0f), y + sinf(a) * (r - w / 2.0f), w * 0.75f, 0xFFFF);
}

// ─── Foco (pomodoro 25/5) ────────────────────────────────────────────────
static bool focusRun = false, focusBreak = false; static float focusLeft = 25 * 60; static int focusDone = 0, focusDay = -1;
// ─── Timer ───────────────────────────────────────────────────────────────
static float timerSet = 5 * 60, timerLeft = 5 * 60; static bool timerRun = false;
// ─── Cronômetro ──────────────────────────────────────────────────────────
static bool swRun = false; static float swT = 0; static float laps[4]; static int nLaps = 0;

static void update(float dt) {
  if (focusDay != NOW.tm_yday) { focusDay = NOW.tm_yday; focusDone = 0; }
  if (focusRun) { focusLeft -= dt; if (focusLeft <= 0) {
    if (!focusBreak) { focusDone++; focusBreak = true; focusLeft = 5 * 60; agenda::notify("agenda", "Pausa de 5 minutos", "foco " + String(focusDone) + " feito"); }
    else { focusBreak = false; focusLeft = 25 * 60; agenda::notify("agenda", "Hora de focar", "25 minutos"); }
    audio::sfx("chime"); } }
  if (timerRun) { timerLeft -= dt; if (timerLeft <= 0) { timerLeft = 0; timerRun = false; agenda::ring("Timer"); } }
  if (swRun) swT += dt;
}

static void sky(LGFX_Sprite& s, int Y) {
  scene::drawBack(s, Y, false);
  // Arco do sol
  float cx = 100, cy = Y + 112, R = 78; uint16_t dim = mix565(P.bgTop, P.sub, 0.35f);
  for (int a = 180; a <= 360; a += 6) s.drawPixel(cx + cosf(a * 0.01745f) * R, cy + sinf(a * 0.01745f) * R, dim);
  s.drawFastHLine(cx - R - 6, cy, 2 * R + 12, dim);
  float h = hourF(), f = clampf((h - W.rise) / (W.set - W.rise), 0, 1); bool up = h > W.rise && h < W.set;
  float a = (180 + f * 180) * 0.01745f;
  if (up) { s.fillCircle(cx + cosf(a) * R, cy + sinf(a) * R, 10, mix565(P.bgTop, C(0xffc83c), 0.3f)); s.fillCircle(cx + cosf(a) * R, cy + sinf(a) * R, 7, C(0xffc83c)); }
  auto hm = [](float v) { int hh = (int)v, mm = (int)((v - hh) * 60 + 0.5f); if (mm == 60) { hh++; mm = 0; } return pad2(hh) + ":" + pad2(mm); };
  txt(s, hm(W.rise), 22, Y + 122, P.txt, 1, top_left, false); txt(s, "nascer", 22, Y + 142, P.sub, 0, top_left, false);
  txt(s, hm(W.set), 178, Y + 122, P.txt, 1, top_right, false); txt(s, "por do sol", 178, Y + 142, P.sub, 0, top_right, false);
  float len = W.set - W.rise; int lh = (int)len, lm = (int)((len - lh) * 60);
  txt(s, String(lh) + "h " + pad2(lm) + "m de luz", 100, Y + 168, P.pri, 1, top_center, false);
  // Lua
  float p = scene::moonPhase(); int ill = lroundf((1 - cosf(p * 6.2832f)) * 50);
  uint16_t bg = mix565(P.bgTop, 0x0000, 0.25f);
  s.fillCircle(256, Y + 70, 30, mix565(bg, C(0x2a3050), 0.8f)); scene::moon(s, 256, Y + 70, 28, mix565(bg, C(0x2a3050), 0.8f));
  const char* nm = p < 0.03f || p > 0.97f ? "lua nova" : p < 0.22f ? "crescente" : p < 0.28f ? "quarto cresc." : p < 0.47f ? "crescente" : p < 0.53f ? "lua cheia" : p < 0.72f ? "minguante" : p < 0.78f ? "quarto ming." : "minguante";
  txt(s, String(ill) + "%", 256, Y + 112, P.txt, 1, top_center, false); txt(s, nm, 256, Y + 134, P.sub, 0, top_center, false);
  int toFull = (int)lroundf(fmodf(0.5f - p + 1, 1) * 29.53f); txt(s, toFull ? String("cheia em ") + String(toFull) + " dias" : String("cheia hoje"), 256, Y + 168, P.sub, 0, top_center, false);
}

static void focus(LGFX_Sprite& s, int Y) {   // Pomodoro em pixel art: anel em blocos, marcas em volta e tempo grande
  s.fillRect(0, Y, SW, CH, px::uiBgC());
  uint16_t gry = C(0x8a8a92), wh = C(0xe8e8ec), org = C(0xff5a2a), pnk = C(0xff1e8c), dk = C(0x3a1610);
  float total = focusBreak ? 5 * 60 : 25 * 60, done = 1 - focusLeft / total; int cyc = focusDone % 4 + 1;
  px::ptxt(s, "CICLO " + String(cyc) + "/4", 8, Y + 6, wh, 2); px::ptxt(s, focusBreak ? "PAUSA DE 5 MIN" : "FOCO DE 25 MIN", 8, Y + 24, gry, 1);
  px::ptxt(s, "HOJE " + String(focusDone), 312, Y + 6, wh, 2, top_right); px::ptxt(s, String(focusDone * 25) + " MIN", 312, Y + 24, gry, 1, top_right);
  int cx = 160, cy = Y + 92;
  for (int i = 0; i < 48; i++) {   // marcas
    float a = i * 6.2832f / 48 - 1.5708f; bool big = i % 12 == 0; int r1 = 70, r2 = big ? 80 : 76;
    for (int r = r1; r <= r2; r += 2) s.fillRect((cx + (int)(cosf(a) * r)) / 2 * 2, (cy + (int)(sinf(a) * r)) / 2 * 2, 2, 2, big ? org : mix565(org, 0x0000, 0.45f));
  }
  for (int i = 0; i < 90; i++) {   // anel: feito em laranja→rosa, o resto escuro
    float t = i / 90.0f, a = t * 6.2832f - 1.5708f; uint16_t c = t <= done ? mix565(org, pnk, t) : dk;
    s.fillRect((cx + (int)(cosf(a) * 60)) / 2 * 2 - 3, (cy + (int)(sinf(a) * 60)) / 2 * 2 - 3, 6, 6, c);
  }
  String t = mmss((long)ceilf(focusLeft)); s.setFont(&fonts::Font0); s.setTextSize(4); s.setTextDatum(middle_center);
  s.setTextColor(org); for (int d = 0; d < 4; d++) s.drawString(t, cx + (d == 0 ? -2 : d == 1 ? 2 : 0), cy - 4 + (d == 2 ? -2 : d == 3 ? 2 : 0));
  s.setTextColor(wh); s.drawString(t, cx, cy - 4); s.setTextSize(1);
  px::ptxt(s, focusRun ? (focusBreak ? "DESCANSO" : "FOCANDO") : "PARADO", cx, cy + 22, gry, 1, top_center);
  btn(14, Y + 178, 140, 30, focusRun ? "pausar" : "comecar", []() { focusRun = !focusRun; }, true);
  btn(166, Y + 178, 140, 30, "zerar", []() { focusRun = false; focusBreak = false; focusLeft = 25 * 60; });
}

static void timer(LGFX_Sprite& s, int Y) {
    px::uiBg(s, Y, "", timerRun ? "RODANDO" : timerLeft <= 0 ? "ACABOU" : "PRONTO");
  px::seg7(s, mmss((long)ceilf(timerLeft)), 160, Y + 36, 40, 76, 2, px::acc(), px::accOff(), px::accHi(), top_center);
  float f = timerSet > 0 ? 1 - timerLeft / timerSet : 0;   // progresso em blocos
  for (int i = 0; i < 29; i++) s.fillRect(15 + i * 10, Y + 126, 8, 8, i < (int)(f * 29 + 0.001f) ? px::acc() : px::accOff());
  if (timerRun) { time_t e = time(nullptr) + (time_t)timerLeft; struct tm t; localtime_r(&e, &t); px::ptxt(s, "TERMINA " + pad2(t.tm_hour) + ":" + pad2(t.tm_min), 160, Y + 146, px::uiSub(), 2, top_center); }
  else px::ptxt(s, "+1 / +5 MIN E INICIAR", 160, Y + 150, px::uiDim(), 1, top_center);
  auto add = [](float m) { if (timerRun) return; timerSet = timerLeft = min(99.0f * 60, (timerLeft <= 0 ? 0 : timerLeft) + m * 60); };
  btn(8, Y + 178, 70, 30, "+1 min", [add]() { add(1); });
  btn(84, Y + 178, 70, 30, "+5 min", [add]() { add(5); });
  btn(160, Y + 178, 82, 30, timerRun ? "pausar" : "iniciar", []() { if (timerLeft > 0) timerRun = !timerRun; }, true);
  btn(248, Y + 178, 64, 30, "zerar", []() { timerRun = false; timerSet = timerLeft = 0; });
}

static void stopwatch(LGFX_Sprite& s, int Y) {
    px::uiBg(s, Y, "", swRun ? "RODANDO" : "PARADO");
  long cs = (long)(swT * 100); long sec = cs / 100;
  String hms = sec >= 3600 ? String(sec / 3600) + ":" + pad2(sec / 60 % 60) + ":" + pad2(sec % 60) : pad2(sec / 60) + ":" + pad2(sec % 60);
  int w = sec >= 3600 ? 28 : 38, mw = px::seg7W(hms, w), cw = px::seg7W(pad2(cs % 100), 16), x0 = (320 - (mw + 10 + cw)) / 2;
  px::seg7(s, hms, x0, Y + 32, w, 68, 2, px::acc(), px::accOff(), px::accHi());
  px::seg7(s, pad2(cs % 100), x0 + mw + 10, Y + 72, 16, 28, 1, px::acc(), px::accOff(), px::accHi());
  px::ptxt(s, "VOLTAS", 8, Y + 110, px::uiSub(), 1); px::dots(s, 52, 312, Y + 113, px::uiLine());
  for (int i = 0; i < nLaps; i++) {
    float lt = laps[i], prev = i + 1 < nLaps ? laps[i + 1] : 0; float d = lt - prev;
    String v = pad2((int)d / 60) + ":" + pad2((int)d % 60) + "." + pad2((int)(d * 100) % 100);
    int x = 10 + (i % 2) * 154, y = Y + 124 + (i / 2) * 22;
    px::ptxt(s, "V" + String(nLaps - i), x, y, px::acc(), 2); px::ptxt(s, v, x + 36, y, px::uiTxt(), 2);
  }
  if (!nLaps) px::ptxt(s, "TOQUE EM VOLTA COM ELE RODANDO", 160, Y + 132, px::uiDim(), 1, top_center);
  btn(10, Y + 178, 96, 30, swRun ? "parar" : "iniciar", []() { swRun = !swRun; }, true);
  btn(112, Y + 178, 96, 30, "volta", []() { if (!swRun) return; for (int i = 3; i > 0; i--) laps[i] = laps[i - 1]; laps[0] = swT; nLaps = min(4, nLaps + 1); });
  btn(214, Y + 178, 96, 30, "zerar", []() { swRun = false; swT = 0; nLaps = 0; });
}

// Mundo: três cidades, com horário de verão onde existe
struct City { const char* name; const char* tz; };
static const City CITIES[] = { { "Lisboa", "WET0WEST,M3.5.0/1,M10.5.0" }, { "Nova York", "EST5EDT,M3.2.0,M11.1.0" }, { "Toquio", "JST-9" } };
static struct tm cityT[3]; static uint32_t cityAt = 0;
static void world(LGFX_Sprite& s, int Y) {
  px::uiBg(s, Y, "", "3 CIDADES");
  if (millis() - cityAt > 1000) {
    cityAt = millis(); time_t now = time(nullptr);
    for (int i = 0; i < 3; i++) { setenv("TZ", CITIES[i].tz, 1); tzset(); localtime_r(&now, &cityT[i]); }
    setenv("TZ", S.tz.c_str(), 1); tzset();
  }
  for (int i = 0; i < 3; i++) {
    int y = Y + 28 + i * 62; struct tm& t = cityT[i];
    int dd = t.tm_yday - NOW.tm_yday; if (dd > 1) dd = -1; if (dd < -1) dd = 1;
    int diff = dd * 24 + t.tm_hour - NOW.tm_hour;
    String nm = CITIES[i].name; nm.toUpperCase();
    px::ptxt(s, nm, 10, y + 8, px::uiTxt(), 2);
    px::ptxt(s, (diff >= 0 ? "+" : "") + String(diff) + "H  " + String(DIAS[t.tm_wday]), 10, y + 30, px::uiSub(), 1);
    bool day = t.tm_hour >= 6 && t.tm_hour < 18;
    if (day) px::pxSun(s, 162, y + 22, 2); else px::pxMoon(s, 162, y + 22, 2, px::uiBgC());
    String hm = pad2(S.h24 ? t.tm_hour : (t.tm_hour % 12 ? t.tm_hour % 12 : 12)) + ":" + pad2(t.tm_min);
    px::seg7(s, hm, 310, y + 4, 22, 40, 1, px::acc(), px::accOff(), px::accHi(), top_right);
    if (i < 2) px::dots(s, 10, 312, y + 56, px::uiLine());
  }
}

// Calendário do mês, com os dias que têm alarme ou lembrete
static int calOff = 0;
static void calendar(LGFX_Sprite& s, int Y) {
    struct tm m = NOW; m.tm_mday = 1; m.tm_mon += calOff; m.tm_hour = 12; mktime(&m);
  int year = m.tm_year + 1900, mon = m.tm_mon, first = m.tm_wday;
  int dim = (mon == 1) ? ((year % 4 == 0 && year % 100) || year % 400 == 0 ? 29 : 28) : (mon == 3 || mon == 5 || mon == 8 || mon == 10) ? 30 : 31;
  String title = String(ML[mon]) + " " + year; title.toUpperCase();
  px::uiBg(s, Y, title);
  s.fillRect(240, Y, 80, 24, px::uiBgC());
  btn(248, Y + 2, 30, 20, "<", []() { calOff--; }); btn(284, Y + 2, 30, 20, ">", []() { calOff++; });
  static const char* WD = "DSTQQSS";
  for (int i = 0; i < 7; i++) { char c[2] = { WD[i], 0 }; px::ptxt(s, c, 34 + i * 42, Y + 30, i == 0 ? px::acc() : px::uiSub(), 1, top_center); }
  for (int d = 1; d <= dim; d++) {
    int cell = first + d - 1, cx = 34 + (cell % 7) * 42, cy = Y + 44 + (cell / 7) * 28;
    bool today = calOff == 0 && d == NOW.tm_mday;
    uint32_t key = year * 10000 + (mon + 1) * 100 + d; int wd = cell % 7; bool has = false;
    for (auto& e : agenda::events) if (e.days ? (e.days >> wd) & 1 : e.date == key) { has = true; break; }
    if (today) px::box(s, cx - 17, cy - 3, 34, 24, px::acc(), px::accEdge());
    px::ptxt(s, String(d), cx, cy + 2, today ? C(0x0a0e18) : (wd == 0 ? px::acc() : px::uiTxt()), 2, top_center);
    if (has && !today) s.fillRect(cx - 1, cy + 18, 2, 2, px::acc());
  }
}

// Respirar: caixa 4-4-4-4 (um ponto percorre o quadrado; o miolo cresce e encolhe)
static void breathe(LGFX_Sprite& s, int Y) {
  px::uiBg(s, Y, "", "CAIXA 4-4-4-4");
  float t = fmodf(millis() / 1000.0f, 16), ph = fmodf(t, 4) / 4; int st = (int)(t / 4);
  float k = st == 0 ? ph : st == 1 ? 1 : st == 2 ? 1 - ph : 0; k = k * k * (3 - 2 * k);
  static const char* TX[] = { "INSPIRE", "SEGURE", "EXPIRE", "SEGURE" };
  int cx = 160, cy = Y + 100, H = 64; float q = (st + ph) / 4;
  auto at = [&](float u, int& x, int& y) { float e = fmodf(u, 1) * 4; int sd = (int)e; float f = e - sd;
    if (sd == 0) { x = cx - H + (int)(f * 2 * H); y = cy - H; } else if (sd == 1) { x = cx + H; y = cy - H + (int)(f * 2 * H); }
    else if (sd == 2) { x = cx + H - (int)(f * 2 * H); y = cy + H; } else { x = cx - H; y = cy + H - (int)(f * 2 * H); } };
  for (int i = 0; i < 64; i++) { int x, y; at(i / 64.0f, x, y); s.fillRect(x / 2 * 2 - 1, y / 2 * 2 - 1, 2, 2, i / 64.0f <= q ? px::acc() : px::uiLine()); }
  int r = 10 + (int)(k * 44) / 2 * 2; px::box(s, cx - r, cy - r, 2 * r, 2 * r, mix565(px::acc(), 0x0000, 0.25f + 0.35f * k), px::acc());
  if (r > 14) s.fillRect(cx - r + 6, cy - r + 6, r / 2, 4, px::accHi());
  int x, y; at(q, x, y); s.fillRect(x / 2 * 2 - 4, y / 2 * 2 - 4, 8, 8, px::accHi());
  px::ptxt(s, TX[st], 160, Y + 186, px::uiTxt(), 2, top_center);
  px::ptxt(s, String(4 - (int)(ph * 4)), 306, Y + 180, px::acc(), 3, top_right);
}


// ─── Jogo: Pula-pedra ─ toque na tela para o bonequinho pular pedras, caixas e barras ───
static bool jgRun = false, jgOver = false; static float jgY = 0, jgVy = 0, jgSpd = 120, jgT = 0; static int jgScore = 0, jgBest = 0;
struct JgOb { float x; int kind; bool passed; }; static JgOb jgOb[3] = { { 400, 0, false }, { 560, 1, false }, { 720, 2, false } }; static uint32_t jgLast = 0;
static void jgStart() { jgRun = true; jgOver = false; jgY = 0; jgVy = 0; jgSpd = 120; jgScore = 0; jgT = 0; for (int i = 0; i < 3; i++) jgOb[i] = { 360.0f + i * 160 + rnd(0, 60), (int)rnd(0, 2.99f), false }; }
static void jogo(LGFX_Sprite& s, int Y) {
  uint32_t now = millis(); float dt = jgLast ? min(0.05f, (now - jgLast) / 1000.0f) : 0; jgLast = now;
  px::Pal p = px::pal(); px::drawBack(s, Y, p);
  { int by = Y + px::BAR_Y; s.fillRect(0, by, SW, SH - by, C(0x14223a)); s.fillRect(0, by, SW, 2, C(0x0a1424));
    px::ptxt(s, "RECORDE " + String(jgBest), 8, by + 6, C(0xfff0c0), 2); px::ptxt(s, "TOQUE = PULO", 312, by + 9, C(0x8a98ac), 1, top_right); }
  const int GYc = (int)bld::GY, X = 64;
  if (jgRun) {
    jgT += dt; jgSpd = min(260.0f, 120.0f + jgScore * 4);
    jgVy += 1500 * dt; jgY += jgVy * dt; if (jgY > 0) { jgY = 0; jgVy = 0; }
    for (auto& o : jgOb) {
      o.x -= jgSpd * dt;
      if (!o.passed && o.x < X - 14) { o.passed = true; jgScore++; audio::tone(660 + jgScore * 10, 0.05f, 0.3f); }
      if (o.x < -30) { float mx = 0; for (auto& q : jgOb) mx = max(mx, q.x); o = { max(340.0f, mx + rnd(120, 230)), (int)rnd(0, 2.99f), false }; }
      int w = o.kind == 0 ? 10 : o.kind == 1 ? 16 : 26, h = o.kind == 0 ? 8 : o.kind == 1 ? 16 : 8;
      if (o.x < X + 6 && o.x + w > X - 6 && -jgY < h - 2) { jgRun = false; jgOver = true; if (jgScore > jgBest) jgBest = jgScore; audio::sfx("oops"); }
    }
  }
  for (auto& o : jgOb) {
    int x = (int)o.x / 2 * 2, gy = Y + GYc;
    if (o.kind == 0) { s.fillRect(x, gy - 8, 10, 8, C(0x1a1420)); s.fillRect(x + 2, gy - 6, 6, 6, C(0x8a8a92)); s.fillRect(x + 2, gy - 6, 2, 2, C(0xc0c0c8)); }
    else if (o.kind == 1) { s.fillRect(x, gy - 16, 16, 16, C(0x3a2412)); s.fillRect(x + 2, gy - 14, 12, 12, C(0x9a6a3a)); s.fillRect(x + 2, gy - 9, 12, 2, C(0x6b4320)); }
    else { px::hexBar(s, x + 13, gy - 5, 26, false, 2, C(0x3a2206)); px::hexBar(s, x + 13, gy - 5, 22, false, 1, p.day ? C(0xffbe1e) : p.mid); }
  }
  // bonequinho correndo
  px::lookNow = 0; uint16_t ov = C(px::LOOKS[0].legs), sh = px::pc('o'), sk = px::pc('s');
  int hipY = Y + GYc - 12 + (int)jgY / 2 * 2; float ph = jgT * 14; bool up = jgY < -1;
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 2; i++) {
    float q = ph + i * 3.14159f; int fx = up ? X - 2 + i * 6 : X + (int)(sinf(q) * 5), fy = up ? hipY + 8 : Y + GYc - 2 - (int)(max(0.0f, cosf(q)) * 3);
    px::limb(s, X + (i ? 2 : -2), hipY, fx, fy, 4, ov, pass == 0);
    if (pass) { s.fillRect(fx / 2 * 2 - 2, fy / 2 * 2 - 1, 8, 5, C(0x1a1420)); s.fillRect(fx / 2 * 2 - 1, fy / 2 * 2, 6, 3, C(0x6b4320)); }
  }
  px::sprite(s, X, hipY, 1, false, false);
  int shY = hipY - 9, sw = up ? -8 : (int)(sinf(ph) * 4);
  for (int pass = 0; pass < 2; pass++) { px::limb(s, X - 4, shY, X - 6 + sw, shY + (up ? -6 : 9), 4, sh, pass == 0); px::limb(s, X + 4, shY, X + 6 - sw, shY + (up ? -6 : 9), 4, sh, pass == 0); }
  // placar e mensagens
  px::box(s, 236, Y + 4, 80, 22, C(0x14223a), C(0x0a1424)); px::ptxt(s, String(jgScore), 308, Y + 8, 0xFFFF, 2, top_right); px::ptxt(s, "PTS", 242, Y + 12, C(0x8a98ac), 1);
  if (!jgRun) {
    px::box(s, 60, Y + 50, 200, 76, C(0x14223a), px::acc());
    px::ptxt(s, jgOver ? "FIM!" : "PULA-PEDRA", 160, Y + 60, px::acc(), 2, top_center);
    px::ptxt(s, jgOver ? String(jgScore) + " PONTOS  RECORDE " + String(jgBest) : String("PULE PEDRAS E CAIXAS"), 160, Y + 84, 0xFFFF, 1, top_center);
    px::ptxt(s, "TOQUE PARA JOGAR", 160, Y + 104, ((now / 500) % 2) ? 0xFFFF : C(0x8a98ac), 1, top_center);
  }
  buttons.push_back({ 0, Y, SW, CH, []() { if (!jgRun) jgStart(); else if (jgY >= 0) { jgVy = -470; audio::sfx("jump"); } } });
}

// ─── Música (Spotify) ────────────────────────────────────────────────────
static float vinylA = 0; static uint32_t vinylLast = 0;
static void marquee(LGFX_Sprite& s, String t, int x, int y, int w, uint16_t c, int size) {
  t = ascii(t); int cw = 6 * size, tw = t.length() * cw;
  s.setClipRect(x, y - 2, w, 8 * size + 4);
  if (tw <= w) px::ptxt(s, t, x, y, c, size);
  else { int off = (int)((millis() / (size > 1 ? 30 : 45)) % (tw + 40)); px::ptxt(s, t, x - off, y, c, size); px::ptxt(s, t, x - off + tw + 40, y, c, size); }
  s.clearClipRect();
}
static void musica(LGFX_Sprite& s, int Y) {
  spot::Now n = spot::snap();
  px::uiBg(s, Y, "", n.ok ? (n.playing ? "TOCANDO" : "PAUSADO") : "SPOTIFY");
  uint16_t g = C(0x1ed760);
  if (!S.spRef.length()) {   // ainda não conectado: passo a passo curto
    px::box(s, 10, Y + 24, 300, 150, px::uiPanel(), px::uiLine());
    px::ptxt(s, "CONECTE O SPOTIFY", 160, Y + 38, g, 2, top_center);
    px::ptxt(s, "1. Abra o painel no navegador:", 22, Y + 68, px::uiTxt(), 1);
    px::ptxt(s, "http://" + net::ip, 34, Y + 82, px::acc(), 2);
    px::ptxt(s, "2. Integracoes > Spotify", 22, Y + 108, px::uiTxt(), 1);
    px::ptxt(s, "3. Siga os passos do guia", 22, Y + 124, px::uiTxt(), 1);
    px::ptxt(s, "(precisa de conta Premium)", 22, Y + 146, px::uiSub(), 1);
    px::ptxt(s, ascii(spot::status), 160, Y + 190, px::uiDim(), 1, top_center);
    return;
  }
  // disco girando
  uint32_t now = millis(); if (vinylLast && n.playing) vinylA += (now - vinylLast) * 0.0035f; vinylLast = now;
  int cx = 52, cy = Y + 66;
  s.fillCircle(cx, cy, 38, C(0x101014)); s.drawCircle(cx, cy, 38, px::uiLine());
  for (int r = 18; r < 36; r += 6) s.drawCircle(cx, cy, r, C(0x26262c));
  for (int k = 0; k < 2; k++) { float a = vinylA + k * 3.1416f; s.drawLine(cx + cosf(a) * 20, cy + sinf(a) * 20, cx + cosf(a) * 34, cy + sinf(a) * 34, C(0x4a4a56)); }
  s.fillCircle(cx, cy, 13, g); s.fillCircle(cx, cy, 3, C(0x101014));
  // braço da agulha
  s.fillRect(cx + 34, cy - 40, 4, 4, px::uiSub()); s.drawWideLine(cx + 36, cy - 38, n.playing ? cx + 22 : cx + 34, n.playing ? cy - 6 : cy - 10, 1.5f, px::uiSub());
  // textos
  int tx = 104, tw = 206;
  if (n.title.length()) {
    String T = n.title; T.toUpperCase();
    marquee(s, T, tx, Y + 34, tw, px::uiTxt(), 2);
    marquee(s, n.artist, tx, Y + 60, tw, g, 1);
    if (n.album.length()) marquee(s, n.album, tx, Y + 76, tw, px::uiSub(), 1);
    if (n.episode) px::ptxt(s, "PODCAST", tx, Y + 92, px::uiDim(), 1);
  } else px::ptxt(s, "NADA TOCANDO", tx, Y + 40, px::uiSub(), 2);
  // barra de progresso
  uint32_t pr = spot::progress(n);
  int by = Y + 116; s.fillRect(12, by, 296, 6, px::uiLine());
  if (n.dur) s.fillRect(12, by, (int)(296.0f * pr / n.dur) / 2 * 2, 6, g);
  px::ptxt(s, px::mmssMs(pr), 12, by + 10, px::uiSub(), 1); px::ptxt(s, px::mmssMs(n.dur), 308, by + 10, px::uiSub(), 1, top_right);
  // controles (precisa de Premium)
  btn(40, Y + 146, 68, 36, "|<", []() { spot::cmd(3); });
  btn(126, Y + 146, 68, 36, n.playing ? "||" : ">", []() { spot::cmd(1); }, true);
  btn(212, Y + 146, 68, 36, ">|", []() { spot::cmd(2); });
  px::ptxt(s, ascii(spot::status).substring(0, 50), 160, Y + 194, px::uiDim(), 1, top_center);
}

}  // namespace pg
