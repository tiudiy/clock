// Relógio Construtor · firmware para a ES3C28P (ESP32-S3)
// Um projeto Tiudiy, licença MIT. Inspirado no Sulphon OS v13 de Ishaan (MIT).
//
// Páginas: Relógio (o operário) · Agenda · Clima · Ajustes. Deslize para os lados para trocar.
// Painel pelo Wi-Fi: http://relogio.local (ou o IP mostrado em Ajustes).
// Sem Wi-Fi configurado, o relógio cria a rede "Relogio-Construtor": conecte e abra 192.168.4.1.

#include <Arduino.h>
#include <Wire.h>
#include <functional>
#include <esp_task_wdt.h>
#include "config.h"
#include "gfx.h"
#include "state.h"
#include "audio.h"
#include "builder.h"
#include "scene.h"
#include "faces.h"
#include "agenda.h"
#include "battery.h"
#include "net.h"
#include "px.h"

LGFX lcd;
LGFX_Sprite fb(&lcd);
static uint16_t* prevFrame = nullptr;
static bld::Builder B;
static int page = 0;
static const int NPAGES = 14;
static const char* PAGE_NAMES[] = { "RELOGIO", "TEMPO", "DETALHES", "FOCO", "TIMER", "CRONOMETRO", "AGENDA", "MUNDO", "CALENDARIO", "RESPIRAR", "MUSICA", "JOGOS", "SISTEMA", "AJUSTES" };
static float fpsNow = 0; static int8_t rssiHist[48]; static int nHist = 0;
static uint32_t ledUntil = 0; static uint32_t ledColor = 0;

// Troca letras acentuadas (UTF-8) pelas sem acento, para as fontes embutidas
String ascii(const String& in) {
  String o; o.reserve(in.length());
  static const char* MAP = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";
  for (unsigned i = 0; i < in.length(); i++) {
    uint8_t c = in[i];
    if (c < 0x80) { o += (char)c; continue; }
    if (c == 0xC3 && i + 1 < in.length()) { uint8_t d = in[++i]; if (d >= 0x80 && d <= 0xBF) o += MAP[d - 0x80]; continue; }
    if (c == 0xC2 && i + 1 < in.length()) { uint8_t d = in[++i]; if (d == 0xB0) o += 'o'; continue; }
    while (i + 1 < in.length() && (in[i + 1] & 0xC0) == 0x80) i++;   // outros símbolos: pula
  }
  return o;
}

// ─── LED do farol ─────────────────────────────────────────────────────────
static void pushFrame();
static void led(uint32_t rgb, float k) { neopixelWrite(PIN_RGB, (uint8_t)(((rgb >> 16) & 255) * k), (uint8_t)(((rgb >> 8) & 255) * k), (uint8_t)((rgb & 255) * k)); }
static void gameLed();
static void updateLed() {
  static uint32_t last = 0; if (millis() - last < 40) return; last = millis();
  if (gameFocus) { gameLed(); return; }
  if (agenda::alarmOn) { led(0xff5a5a, (millis() / 300) % 2 ? 0.8f : 0.05f); return; }
  if (millis() < ledUntil) { float k = 0.15f + 0.6f * (0.5f + 0.5f * sinf(millis() / 120.0f)); led(ledColor, k); return; }
  led(P.led, B.night() ? 0.0f : 0.04f);
}

// ─── Toque (FT6336G) ──────────────────────────────────────────────────────
static bool readRaw(int& rx, int& ry) {
  Wire.beginTransmission(TP_ADDR); Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)TP_ADDR, (uint8_t)5) != 5) return false;
  uint8_t d[5]; for (int i = 0; i < 5; i++) d[i] = Wire.read();
  int n = d[0] & 0x0F; if (n == 0 || n > 2) return false;
  rx = ((d[1] & 0x0F) << 8) | d[2]; ry = ((d[3] & 0x0F) << 8) | d[4];
  return true;
}
static bool readTouch(int& x, int& y) {
  if (S.tpCal) {
    int rx, ry; if (!readRaw(rx, ry)) return false;
    int a = S.tpSwap ? ry : rx, b = S.tpSwap ? rx : ry;
    x = constrain((int)lroundf(S.tpAx * a + S.tpBx), 0, SW - 1); y = constrain((int)lroundf(S.tpAy * b + S.tpBy), 0, SH - 1);
    return true;
  }
  Wire.beginTransmission(TP_ADDR); Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)TP_ADDR, (uint8_t)5) != 5) return false;
  uint8_t d[5]; for (int i = 0; i < 5; i++) d[i] = Wire.read();
  int n = d[0] & 0x0F; if (n == 0 || n > 2) return false;
  int rx = ((d[1] & 0x0F) << 8) | d[2], ry = ((d[3] & 0x0F) << 8) | d[4];
  x = S.tpSwap ? ry : rx; y = S.tpSwap ? rx : ry;
  if (S.tpInvX) x = SW - 1 - x;
  if (S.tpInvY) y = SH - 1 - y;
  x = constrain(x, 0, SW - 1); y = constrain(y, 0, SH - 1);
  return true;
}

// ─── Calibração do toque: 3 alvos (canto sup. esquerdo, sup. direito, inf. esquerdo) ───
static int calStep = -1;                      // -1 = fora da calibração
static const int CAL_X[3] = { 30, 290, 30 }, CAL_Y[3] = { 50, 50, 210 };
static long calSum[2]; static int calN = 0, calR[3][2];
static void startCalib() { calStep = 0; calN = 0; calSum[0] = calSum[1] = 0; Serial.println("[toque] calibracao iniciada"); }
static void finishCalib() {
  bool sw = abs(calR[1][0] - calR[0][0]) < abs(calR[1][1] - calR[0][1]);
  auto A = [&](int i) { return sw ? calR[i][1] : calR[i][0]; };
  auto Bv = [&](int i) { return sw ? calR[i][0] : calR[i][1]; };
  if (abs(A(1) - A(0)) < 20 || abs(Bv(2) - Bv(0)) < 20) { Serial.println("[toque] pontos ruins, repetindo"); startCalib(); return; }
  S.tpSwap = sw;
  S.tpAx = float(CAL_X[1] - CAL_X[0]) / (A(1) - A(0)); S.tpBx = CAL_X[0] - S.tpAx * A(0);
  S.tpAy = float(CAL_Y[2] - CAL_Y[0]) / (Bv(2) - Bv(0)); S.tpBy = CAL_Y[0] - S.tpAy * Bv(0);
  S.tpCal = true; saveSettings(); calStep = -1;
  Serial.printf("[toque] calibrado: swap=%d ax=%.3f bx=%.1f ay=%.3f by=%.1f\n", sw, S.tpAx, S.tpBx, S.tpAy, S.tpBy);
}
static void calibLoop() {
  int rx, ry; bool down = readRaw(rx, ry);
  static bool was = false;
  if (down) { calSum[0] += rx; calSum[1] += ry; calN++; }
  if (!down && was && calN > 0) {
    calR[calStep][0] = calSum[0] / calN; calR[calStep][1] = calSum[1] / calN;
    Serial.printf("[toque] alvo %d: cru %d,%d\n", calStep, calR[calStep][0], calR[calStep][1]);
    audio::sfx("tap"); calN = 0; calSum[0] = calSum[1] = 0;
    if (++calStep >= 3) finishCalib();
  }
  was = down;
  fb.fillScreen(0x0000);
  if (calStep < 0) return;
  txt(fb, "Calibrar o toque", 160, 96, 0xFFFF, 1, top_center, false);
  txt(fb, "Toque no centro do alvo (" + String(calStep + 1) + " de 3)", 160, 124, 0xC618, 0, top_center, false);
  int x = CAL_X[calStep], y = CAL_Y[calStep];
  fb.drawCircle(x, y, 12, 0xFFE0); fb.drawCircle(x, y, 4, 0xFFE0);
  fb.drawFastHLine(x - 18, y, 36, 0xFFE0); fb.drawFastVLine(x, y - 18, 36, 0xFFE0);
}

// Botões desenhados na tela
struct Btn { int x, y, w, h; std::function<void()> fn; };
static std::vector<Btn> buttons;
static void btn(int x, int y, int w, int h, const String& label, std::function<void()> fn, bool primary = false) {
  // botão em pixel: cantos em degrau, texto em maiúsculas
  if (primary) px::box(fb, x, y, w, h, px::acc(), px::accEdge()); else px::box(fb, x, y, w, h, px::uiPanel(), px::uiLine());
  String L = ascii(label); L.toUpperCase(); int sz = ((int)L.length() * 12 <= w - 8 && h >= 20) ? 2 : 1;
  px::ptxt(fb, L, x + w / 2, y + h / 2 + 1, primary ? C(0x0a0e18) : px::uiTxt(), sz, middle_center);
  buttons.push_back({ x, y, w, h, fn });
}

static bool ptrDown();
static void onPointer(int type, int x, int y);
#include "volume.h"
#include "pages.h"
#include "drawer.h"
#include "games.h"

// Modo jogo: cores ao acaso, com um clarão a cada 0,34 a 0,75 s e também quando se aperta um botão.
// Nunca mais de 3 clarões por segundo, por causa de quem é sensível a luz piscando.
// No menu e em pausa a cor só passeia, sem clarão.
static void gameLed() {
  static const uint32_t GAP = 340; static uint32_t t0 = 0, wait = 0; static float hue = 0, k = 0; static uint16_t was = 0;
  uint32_t now = millis(); uint16_t b = games::keys(); bool hit = b & ~was; was = b;
  if (!games::running) { hue += 1.2f; k += (0.15f - k) * 0.1f; }
  else if (now - t0 >= (hit ? GAP : wait)) { t0 = now; wait = GAP + esp_random() % 410; hue += 70 + esp_random() % 220; k = 0.9f; games::ledHits++; }   // sempre bem diferente da cor anterior
  else k = 0.12f + (k - 0.12f) * 0.78f;
  hue = fmodf(hue, 360); float h = hue / 60, x = 1 - fabsf(fmodf(h, 2) - 1); int i = (int)h;
  float R = i == 0 || i == 5 ? 1 : i == 1 || i == 4 ? x : 0, G = i == 1 || i == 2 ? 1 : i == 0 || i == 3 ? x : 0, U = i == 3 || i == 4 ? 1 : i == 2 || i == 5 ? x : 0;
  games::ledRgb = (uint32_t)(R * k * 255) << 16 | (uint32_t)(G * k * 255) << 8 | (uint32_t)(U * k * 255);
  if (games::ledTest) led(games::ledRgb, 1);
}
#include "intro.h"
#include "sim.h"

static void goPage(int p) { p = (p + NPAGES) % NPAGES; if (p == page) return; page = p; audio::sfx("tap"); }

struct TouchPtr { bool down = false, consumed = false, drawer = false, vol = false; int x0 = 0, y0 = 0, x = 0, y = 0; uint32_t t0 = 0; };
static TouchPtr ptr;
static bool touchHold = false;
static bool ptrDown() { return ptr.down; }
static void onPointer(int type, int x, int y) {
  if (type == 0) {
    ptr = TouchPtr(); ptr.down = true; ptr.x0 = ptr.x = x; ptr.y0 = ptr.y = y; ptr.t0 = millis();
    if (agenda::alarmOn) { agenda::stopAlarm(); ptr.consumed = true; return; }
    if (agenda::showing && y < SB + 58) { agenda::dismiss(); ptr.consumed = true; return; }
    if (gaveta::open) { ptr.drawer = true; gaveta::pointer(0, x, y); return; }
    if (pg::musicaOn() && pg::volMusica.down(x, y)) { ptr.vol = true; return; }
    if (page == 0 && S.face == 0 && y > SB && !gaveta::hot(x, y) && !games::iconHot(x, y) && B.pointer(0, x, y - SB)) ptr.consumed = true;
    return;
  }
  if (!ptr.down) return;
  ptr.x = x; ptr.y = y;
  if (ptr.drawer) { if (type == 2) ptr.down = false; if (gaveta::open) gaveta::pointer(type, x, y); return; }
  if (ptr.vol) { if (type == 1) pg::volMusica.move(x); else { ptr.down = false; pg::volMusica.up(); } return; }
  if (type == 1) { if (ptr.consumed && page == 0) B.pointer(1, x, y - SB); return; }
  ptr.down = false;
  if (ptr.consumed) { if (page == 0) B.pointer(2, x, y - SB); return; }
  int dx = x - ptr.x0, dy = y - ptr.y0;
  if (abs(dx) > 50 && abs(dx) > abs(dy)) { goPage(page + (dx < 0 ? 1 : -1)); return; }
  if (page == 0 && abs(dy) > 50 && abs(dy) > abs(dx)) { S.face = (S.face + (dy < 0 ? 1 : faces::N - 1)) % faces::N; scene::dirty = true; saveSettings(); audio::sfx("tap"); return; }
  if (abs(dx) < 14 && abs(dy) < 14) {
    for (auto& b : buttons) if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) { audio::sfx("tap"); b.fn(); return; }
    if (pg::musicaOn() && pg::volMusica.tap(x, y)) return;
    if (gaveta::hot(x, y)) { gaveta::show(); return; }
    if (games::iconHot(x, y)) { goPage(11); return; }
    if (page == 0 && S.face == 0 && y > SB) B.tap(x, y - SB);
  }
}

// ─── Páginas ──────────────────────────────────────────────────────────────
static void bgFill() { vgrad(fb, 0, SB, SW, CH, P.bgTop, P.bgBot); }

static void qr(LGFX_Sprite& s, const String& text, int x, int y, int w) {
  s.fillRoundRect(x - 4, y - 4, w + 8, w + 8, 6, 0xFFFF);
  s.qrcode(text.c_str(), x, y, w, 2);
}
static void pgSetup() {
  bgFill();
  qr(fb, String("WIFI:T:nopass;S:") + AP_NAME + ";;", 10, SB + 10, 168);
  int x = 192;
  txt(fb, "Ligar no Wi-Fi", x, SB + 8, P.pri, 1);
  txt(fb, "1. Aponte a camera", x, SB + 36, P.txt, 0);
  txt(fb, "   do celular no QR.", x, SB + 48, P.sub, 0);
  txt(fb, "2. O painel abre", x, SB + 66, P.txt, 0);
  txt(fb, "   sozinho. Se nao,", x, SB + 78, P.sub, 0);
  txt(fb, "   abra o endereco:", x, SB + 90, P.sub, 0);
  txt(fb, "http://" + net::ip, x, SB + 104, P.pri, 0);
  txt(fb, "3. Toque na sua rede", x, SB + 122, P.txt, 0);
  txt(fb, "   e digite a senha.", x, SB + 134, P.sub, 0);
  txt(fb, String("Rede: ") + AP_NAME, x, SB + 160, P.sub, 0);
  txt(fb, "sem senha, 2,4 GHz", x, SB + 172, P.sub, 0);
  txt(fb, "Arraste para o lado: QR do painel", 160, SB + 194, P.dim, 0, top_center);
}
static void pgSetupUrl() {
  bgFill();
  qr(fb, String("http://") + net::ip + "/", 10, SB + 10, 168);
  txt(fb, "Painel", 192, SB + 8, P.pri, 1);
  txt(fb, "Ja conectado na rede", 192, SB + 36, P.txt, 0);
  txt(fb, AP_NAME, 192, SB + 48, P.sub, 0);
  txt(fb, "aponte a camera aqui.", 192, SB + 60, P.txt, 0);
  txt(fb, "http://" + net::ip, 192, SB + 84, P.pri, 0);
}
static void pgClock() {
  if (net::apMode && !timeOk) { pgSetup(); return; }
  if (S.face == 0) { px::drawClock(fb, B, SB); B.drawOver(fb); return; }   // visual pixel art
  faces::draw(fb, S.face, SB);
}
static String hm(float h) { int hh = (int)h, mm = (int)((h - hh) * 60); return pad2(hh) + ":" + pad2(mm); }
// Tempo e céu em pixel art: arco do sol (nascer e pôr), lua, agora e os próximos 4 dias
static void pgWeather() {
  int Y = SB; fb.fillRect(0, Y, SW, CH, px::uiBgC()); uint16_t dot = px::uiLine(), org = C(0xffa81e), grn = C(0x3cf08a);
  px::ptxt(fb, S.city, 8, Y + 4, px::uiSub(), 1); for (int x = 8 + (int)ascii(S.city).length() * 6 + 6; x < 314; x += 4) fb.fillRect(x / 2 * 2, Y + 7, 2, 2, dot);
  // arco
  int cx = 160, by = Y + 96, rx = 132, ry = 74; float f = (hourF() - W.rise) / (W.set - W.rise);
  for (int i = 0; i <= 60; i++) { float a = 3.1416f * i / 60; int x = cx - (int)(cosf(a) * rx), y = by - (int)(sinf(a) * ry); fb.fillRect(x / 2 * 2, y / 2 * 2, 2, 2, org); }
  for (int x = 10; x < 310; x += 4) fb.fillRect(x, by, 2, 2, dot);
  if (f >= 0 && f <= 1) { float a = 3.1416f * f; px::pxSun(fb, (cx - (int)(cosf(a) * rx)) / 2 * 2, (by - (int)(sinf(a) * ry)) / 2 * 2, 2); }
  else { float len = 24 - (W.set - W.rise), g = fmodf(hourF() - W.set + 24, 24) / len, a = 3.1416f * g; px::pxMoon(fb, (cx - (int)(cosf(a) * (rx - 30))) / 2 * 2, (by - 10 - (int)(sinf(a) * (ry - 24))) / 2 * 2, 2, px::uiBgC()); }
  px::ptxt(fb, "NASCER", 44, by - 34, org, 1); px::ptxt(fb, hm(W.rise), 44, by - 24, org, 2);
  px::ptxt(fb, "POR DO SOL", 276, by - 34, org, 1, top_right); px::ptxt(fb, hm(W.set), 276, by - 24, org, 2, top_right);
  // agora, no meio do arco
  String t = String(W.temp); px::ptxt(fb, t, 152, by - 54, 0xFFFF, 3, top_right); px::degree(fb, 154, by - 54, 2, 0xFFFF);
  px::ptxt(fb, px::condName(), 164, by - 44, C(0xa8b8cc), 1); px::ptxt(fb, String(W.hiT[0]) + "/" + String(W.loT[0]), 164, by - 34, C(0x6a7890), 1);
  // próximos dias
  for (int x = 6; x < 314; x += 4) fb.fillRect(x, Y + 108, 2, 2, dot);
  static const char* DS[] = { "DOM", "SEG", "TER", "QUA", "QUI", "SEX", "SAB" };
  for (int i = 0; i < 4; i++) {
    int x = 40 + i * 80; if (i) for (int y = Y + 116; y < Y + 212; y += 4) fb.fillRect(x - 40, y, 2, 2, dot);
    px::pxIcon(fb, x, Y + 136, 3, W.valid ? W.dk[i] : String("cloud"), false);
    int hi = W.hiT[i]; uint16_t c = hi >= 30 ? org : grn; String v = String(hi);
    px::ptxt(fb, v, x + 4, Y + 164, c, 3, top_center); px::degree(fb, x + 4 + v.length() * 9 + 2, Y + 164, 2, c);
    px::ptxt(fb, i == 0 ? String("HOJE") : String(DS[(NOW.tm_wday + i) % 7]), x, Y + 192, C(0x8a98ac), 1, top_center);
    px::ptxt(fb, String(W.loT[i]), x, Y + 202, C(0x5a6678), 1, top_center);
  }
}
// Sistema: quadros por segundo, memória, temperatura do chip, sinal do Wi-Fi, tempo ligado
static void pgSystem() {
  int Y = SB; fb.fillRect(0, Y, SW, CH, px::uiBgC()); uint16_t cy = C(0x22d8f0), gr = C(0x2ee87a), wh = 0xFFFF, dm = C(0x1e7a4a);
  px::ptxt(fb, "WI-FI", 8, Y + 4, wh, 1); px::ptxt(fb, simOn ? String("EXEMPLO") : S.ssid, 312, Y + 4, wh, 1, top_right); fb.fillRect(8, Y + 14, 304, 2, cy);
  px::ptxt(fb, "SINAL 48 MIN", 8, Y + 22, cy, 2);
  for (int i = 0; i < 48; i++) { int v = simOn ? -58 + (int)(sinf(i * 0.35f) * 8 + sinf(i * 1.3f) * 4) : i < nHist ? rssiHist[(nHist - 1 - i) % 48] : -100; int h = constrain((v + 95) * 50 / 60, 1, 50); fb.fillRect(150 - i * 3, Y + 96 - h, 2, h, cy); }
  px::ptxt(fb, "agora", 8, Y + 100, C(0x2a8aa0), 1); px::ptxt(fb, "-48m", 150, Y + 100, C(0x2a8aa0), 1, top_right);
  int rssi = simOn ? -55 : WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : -100; int q = constrain((rssi + 95) * 10 / 50, 0, 10);
  px::ptxt(fb, String(rssi) + "dBm", 170, Y + 22, gr, 3);
  fb.fillRect(170, Y + 56, 2, 30, gr); fb.fillRect(170, Y + 56, 6, 2, gr); fb.fillRect(170, Y + 84, 6, 2, gr); fb.fillRect(308, Y + 56, 2, 30, gr); fb.fillRect(304, Y + 56, 6, 2, gr); fb.fillRect(304, Y + 84, 6, 2, gr);
  for (int i = 0; i < 10; i++) { int x = 176 + i * 13; if (i < q) fb.fillRect(x, Y + 60, 10, 22, gr); else fb.drawRect(x, Y + 60, 10, 22, dm); }
  px::ptxt(fb, simOn ? String("IP 192.168.0.10") : "IP " + net::ip, 170, Y + 92, C(0x2a8aa0), 1);
  for (int x = 8; x < 312; x += 4) fb.fillRect(x, Y + 112, 2, 2, C(0x1a4a5a));
  auto rowv = [&](int x, int y, const String& k, const String& v, uint16_t vc) { px::ptxt(fb, k, x, y, wh, 2); px::ptxt(fb, v, x + 146, y, vc, 2, top_right); };
  rowv(8, Y + 124, "FPS", String((int)lroundf(fpsNow)), gr);
  rowv(166, Y + 124, "HEAP", String(ESP.getFreeHeap() / 1024) + "K", gr);
  rowv(8, Y + 150, "CHIP", String((int)lroundf(temperatureRead())) + "C", cy);
  rowv(166, Y + 150, "PSRAM", String(ESP.getFreePsram() / 1024) + "K", gr);
  fb.fillRect(8, Y + 180, 304, 2, cy);
  uint32_t up = millis() / 1000; px::ptxt(fb, "LIGADO " + String(up / 3600) + ":" + pad2(up / 60 % 60) + ":" + pad2(up % 60), 8, Y + 190, wh, 1);
  px::ptxt(fb, "FW 1.13.0", 312, Y + 190, wh, 1, top_right);
  px::ptxt(fb, simOn ? String("MODO SIMULACAO") : net::apMode ? String("MODO CONFIGURACAO") : (WiFi.status() == WL_CONNECTED ? String("CONECTADO ") + S.ssid : String("SEM WI-FI")), 8, Y + 202, net::apMode && !simOn ? C(0xffa81e) : gr, 1);
}
static void pgDetails() {   // Detalhes do tempo em pixel: agora, próximas horas, vento, UV, umidade e chuva
  int Y = SB; String city = S.city; city.toUpperCase();
  px::uiBg(fb, Y, "", city);
  px::pxIcon(fb, 26, Y + 48, 3, wxKind(), scene::isNight(), px::uiBgC());
  String t = String(W.temp); px::ptxt(fb, t, 56, Y + 32, px::uiTxt(), 4); px::degree(fb, 58 + t.length() * 24, Y + 32, 2, px::uiTxt());
  px::ptxt(fb, px::condName(), 312, Y + 32, px::acc(), 2, top_right);
  px::ptxt(fb, "MAX " + String(W.hiT[0]) + "  MIN " + String(W.loT[0]) + "  SENS " + String(W.feels), 312, Y + 52, px::uiSub(), 1, top_right);
  px::box(fb, 4, Y + 66, 312, 66, px::uiPanel(), px::uiLine());   // próximas 6 horas
  for (int i = 0; i < 6; i++) {
    int cx = 30 + i * 52; bool nt = W.hH[i] < (int)W.rise || W.hH[i] > (int)W.set;
    px::ptxt(fb, W.valid ? pad2(W.hH[i]) + "H" : String("--"), cx, Y + 72, px::uiSub(), 1, top_center);
    px::pxIcon(fb, cx, Y + 92, 2, W.valid ? W.hK[i] : String("cloud"), nt, px::uiPanel());
    px::ptxt(fb, String(W.hT[i]), cx, Y + 106, px::uiTxt(), 2, top_center);
    if (W.hP[i] >= 20) px::ptxt(fb, String(W.hP[i]) + "%", cx, Y + 122, C(0x5ab0ff), 1, top_center);
  }
  static const char* DIR[] = { "N", "NE", "L", "SE", "S", "SO", "O", "NO" };
  const char* uvN = W.uv < 3 ? "BAIXO" : W.uv < 6 ? "MODERADO" : W.uv < 8 ? "ALTO" : "MUITO ALTO";
  static const char* T[] = { "VENTO", "UV", "UMIDADE", "CHUVA" };
  for (int i = 0; i < 4; i++) {
    int x = 4 + i * 79, y = Y + 138; px::box(fb, x, y, 75, 58, px::uiPanel(), px::uiLine());
    px::ptxt(fb, T[i], x + 7, y + 6, px::acc(), 1);
    String v, sub;
    if (i == 0) { v = String(W.wind); sub = String("KM/H ") + DIR[((W.wdir + 22) % 360) / 45]; }
    else if (i == 1) { v = String((int)lroundf(W.uv)); sub = uvN; }
    else if (i == 2) { v = String(W.hum) + "%"; sub = "SENS " + String(W.feels); }
    else { v = String(W.pop) + "%"; sub = String(W.rainDay, 1) + "MM"; }
    px::ptxt(fb, v, x + 7, y + 18, px::uiTxt(), 2); px::ptxt(fb, sub, x + 7, y + 40, px::uiSub(), 1);
  }
  px::ptxt(fb, "NASCER " + hm(W.rise) + "   POR DO SOL " + hm(W.set), 160, Y + 202, px::uiDim(), 1, top_center);
}
static void pgAgenda() {   // Agenda em pixel: próximo compromisso, lista de hoje e avisos
  int Y = SB; px::uiBg(fb, Y, "", "HOJE E AVISOS");
  auto list = agenda::today(); int nowM = NOW.tm_hour * 60 + NOW.tm_min;
  const std::pair<int, agenda::Ev>* nx = nullptr; for (auto& o : list) if (o.first > nowM) { nx = &o; break; }
  px::box(fb, 4, Y + 24, 312, 50, px::uiPanel(), px::acc());
  px::ptxt(fb, "PROXIMO", 14, Y + 31, px::acc(), 1);
  if (nx) {
    int mins = nx->first - nowM; String left = mins >= 60 ? String(mins / 60) + "H" + pad2(mins % 60) : String(mins) + "MIN";
    fb.setFont(&fonts::Font0); fb.setTextSize(2); String tt = agenda::fit(fb, nx->second.title, 200); fb.setTextSize(1);
    px::ptxt(fb, tt, 14, Y + 43, px::uiTxt(), 2);
    px::ptxt(fb, pad2(nx->first / 60) + ":" + pad2(nx->first % 60) + (nx->second.alarm ? "  ALARME" : ""), 14, Y + 61, px::uiSub(), 1);
    px::ptxt(fb, left, 306, Y + 40, px::acc(), 2, top_right);
  } else px::ptxt(fb, "NADA MAIS HOJE", 14, Y + 45, px::uiSub(), 2);
  px::ptxt(fb, "HOJE", 8, Y + 82, px::uiSub(), 1); px::dots(fb, 36, 156, Y + 85, px::uiLine());
  int i = 0;
  for (auto& o : list) {
    if (i >= 6) break; int y = Y + 96 + i * 16; bool past = o.first <= nowM;
    uint16_t c = past ? px::uiDim() : o.second.alarm ? C(0xff5a5a) : o.second.cal ? C(0x4f8cff) : C(0xffb020);
    fb.fillRect(8, y + 1, 4, 4, c);
    px::ptxt(fb, pad2(o.first / 60) + ":" + pad2(o.first % 60), 16, y, past ? px::uiDim() : px::uiTxt(), 1);
    fb.setFont(&fonts::Font0); px::ptxt(fb, agenda::fit(fb, o.second.title, 100), 52, y, past ? px::uiDim() : px::uiTxt(), 1);
    i++;
  }
  if (list.empty()) px::ptxt(fb, "SEM EVENTOS", 8, Y + 98, px::uiDim(), 1);
  px::ptxt(fb, "AVISOS", 166, Y + 82, px::uiSub(), 1); px::dots(fb, 206, 312, Y + 85, px::uiLine());
  const auto& hist = simOn ? sim::history : agenda::history;
  for (int k = 0; k < (int)hist.size() && k < 5; k++) {
    auto& n = hist[k]; int y = Y + 94 + k * 22, si = agenda::srcIndex(n.src);
    px::box(fb, 164, y, 150, 20, n.read ? px::uiBgC() : px::uiPanel(), px::uiLine());
    fb.fillRect(170, y + 7, 6, 6, C(agenda::SRC_COL[si]));
    fb.setFont(&fonts::Font0); px::ptxt(fb, agenda::fit(fb, n.title, 126), 182, y + 6, n.read ? px::uiSub() : px::uiTxt(), 1);
  }
  if (hist.empty()) px::ptxt(fb, "NENHUM AVISO", 166, Y + 98, px::uiDim(), 1);
}
static void pgSettings() {
  int Y = SB; px::uiBg(fb, Y, "", "FW 1.13.0");
  String url = net::apMode ? "http://" + net::ip : String("relogio.local");
  px::ptxt(fb, "PAINEL NO CELULAR OU PC:", 8, Y + 24, px::uiSub(), 1);
  px::ptxt(fb, url, 8, Y + 34, px::acc(), 2);
  px::ptxt(fb, net::apMode ? String("REDE ") + AP_NAME + ", SEM SENHA" : "OU " + net::ip, 8, Y + 52, px::uiSub(), 1);
  fb.setFont(&fonts::Font0); px::ptxt(fb, agenda::fit(fb, "AVISOS: " + net::ntfyStatus, 232), 8, Y + 63, px::uiDim(), 1);
  fb.setFont(&fonts::Font0); px::ptxt(fb, agenda::fit(fb, "AGENDA: " + net::icsStatus, 232), 8, Y + 73, px::uiDim(), 1);
  qr(fb, net::apMode ? String(String("WIFI:T:nopass;S:") + AP_NAME + ";;") : String(String("http://") + net::ip + "/"), 256, Y + 22, 56);
  auto row = [&](int y, const String& label, const String& val, std::function<void()> fn) { String L = label; L.toUpperCase(); px::ptxt(fb, L, 8, y + 6, px::uiTxt(), 1); btn(180, y, 132, 20, val, fn); };
  row(Y + 84, "Mostrador", faces::NAMES[S.face], []() { S.face = (S.face + 1) % faces::N; scene::dirty = true; saveSettings(); });
  row(Y + 106, "Cor das telas", px::UIT[constrain(S.uiTheme, 0, px::NUIT - 1)].name, []() { S.uiTheme = (S.uiTheme + 1) % px::NUIT; saveSettings(); });
  row(Y + 128, "Roupa", S.outfit < 0 || S.outfit >= px::NLOOKS ? String("automatica") : String(px::LOOK_NAMES[S.outfit]), []() { S.outfit = S.outfit + 1 >= px::NLOOKS ? -1 : S.outfit + 1; saveSettings(); });
  row(Y + 150, "Volume", String(S.volume) + "%", []() { S.volume = S.volume >= 100 ? 0 : S.volume + 25; audio::setVolume(S.volume); audio::sfx("chime"); saveSettings(); });
  row(Y + 172, "Nao perturbe", S.dnd ? String("ligado") : String("desligado"), []() { S.dnd = !S.dnd; saveSettings(); });
  px::ptxt(fb, "MODO SIMULACAO", 8, Y + 200, px::uiTxt(), 1); btn(180, Y + 194, 132, 20, "iniciar", []() { sim::start(); }, true);
}
static void drawPage(int p) {
  if (net::apMode && !timeOk && p == 1) { pgSetupUrl(); return; }
  switch (p) {
    case 0: pgClock(); break; case 1: pgWeather(); break; case 2: pgDetails(); break; case 3: pg::focus(fb, SB); break;
    case 4: pg::timer(fb, SB); break; case 5: pg::stopwatch(fb, SB); break; case 6: pgAgenda(); break;
    case 7: pg::world(fb, SB); break; case 8: pg::calendar(fb, SB); break; case 9: pg::breathe(fb, SB); break; case 10: pg::musica(fb, SB); break; case 11: games::draw(fb, SB); break; case 12: pgSystem(); break; default: pgSettings();
  }
}

// Bateria na tela principal, à esquerda do Wi-Fi: porcentagem e desenho (vermelho com 15% ou menos)
static void drawBattery(uint16_t on, uint16_t dim, uint16_t tx) {
  bool low = bat::pct >= 0 && bat::pct <= 15; bool ch = bat::pct >= 0 && bat::chg.on; uint16_t c = ch ? C(0x2ee87a) : low ? C(0xff4d5e) : on;
  fb.drawRect(268, 7, 20, 11, bat::pct < 0 ? dim : c); fb.fillRect(288, 10, 2, 5, bat::pct < 0 ? dim : c);
  if (bat::pct > 0) fb.fillRect(270, 9, max(1, (bat::pct * 16 + 50) / 100), 7, c);
  px::ptxt(fb, bat::pct < 0 ? String("--") : String(bat::pct) + "%", 266, 9, low || ch ? c : tx, 1, top_right);
  if (ch) {   // raio por cima do desenho, com contorno escuro para destacar
    static const uint8_t RAIO[13] = { 0x06, 0x06, 0x0C, 0x0C, 0x18, 0x3F, 0x3F, 0x06, 0x0C, 0x0C, 0x18, 0x18, 0x10 };
    for (int k = 0; k < 2; k++) for (int y = 0; y < 13; y++) for (int x = 0; x < 6; x++) if (RAIO[y] >> (5 - x) & 1) { if (k) fb.drawPixel(275 + x, 6 + y, 0xFFFF); else fb.fillRect(274 + x, 5 + y, 3, 3, C(0x0a1424)); }
  }
}
static void drawStatus() {   // barra de cima no jeito do Sulphon: nome da tela, pontinhos, avisos, Wi-Fi e hora
  bool clk = page == 0 && S.face == 0 && timeOk, pxl = clk || page != 0; px::Pal pp = px::pal();
  if (pxl) fb.fillRect(0, 0, SW, SB, clk ? (pp.day ? C(0x14223a) : 0x0000) : px::uiBgC()); else { fb.fillRect(0, 0, SW, SB, mix565(P.bgTop, 0x0000, 0.45f)); fb.drawFastHLine(0, SB - 1, SW, mix565(P.pri, P.bgTop, 0.8f)); }
  fb.setFont(&fonts::Font0); fb.setTextSize(2); fb.setTextDatum(middle_left); fb.setTextColor(pxl ? (clk ? pp.text : px::acc()) : P.pri);
  String name = page == 0 && timeOk ? String(DIAS[NOW.tm_wday]) + " " + pad2(NOW.tm_mday) : String(PAGE_NAMES[page]);
  fb.drawString(name, 6, SB / 2); fb.setTextSize(1);
  int dx = 166 - NPAGES * 3;
  for (int i = 0; i < NPAGES; i++) { if (i == page) fb.fillRect(dx + i * 6 - 1, 9, 4, 6, pxl ? (clk ? pp.mid : px::acc()) : P.pri); else fb.fillRect(dx + i * 6, 11, 2, 2, pxl ? px::uiDim() : P.dim); }
  int u = agenda::unread();
  int bx = page != 0 ? 218 : 232;   // nas telas internas a hora fica à direita: o selo vai para a esquerda dela
  if (u) { fb.fillRect(bx - 6, 6, 12, 12, C(0xff4d5e)); fb.fillRect(bx - 4, 4, 8, 16, C(0xff4d5e)); px::ptxt(fb, String(min(u, 9)), bx, 12, 0xFFFF, 1, middle_center); }
  else if (agenda::quiet()) { fb.fillCircle(bx, 12, 5, P.dim); fb.fillCircle(bx + 2, 10, 4, mix565(P.bgTop, 0x0000, 0.45f)); }
  int h = S.h24 ? NOW.tm_hour : (NOW.tm_hour % 12 ? NOW.tm_hour % 12 : 12);
  if (page != 0) { String hh = timeOk ? pad2(h) + ":" + pad2(NOW.tm_min) : String("--:--"); if (pxl) px::ptxt(fb, hh, 288, 5, px::uiTxt(), 2, top_right); else txt(fb, hh, 286, 8, P.txt, 0, top_right, false); }
  if (page == 0) drawBattery(pxl ? pp.mid : P.pri, pxl ? px::uiDim() : P.dim, pxl ? pp.text : P.txt);
  int bars = simOn ? 3 : WiFi.status() == WL_CONNECTED ? (WiFi.RSSI() > -60 ? 3 : WiFi.RSSI() > -72 ? 2 : 1) : 0;
  if (net::apMode && !simOn) { fb.drawRect(294, 6, 20, 12, P.acc); txt(fb, "AP", 304, 8, P.acc, 0, top_center, false); }
  else for (int i = 0; i < 3; i++) fb.fillRect(296 + i * 6, 16 - i * 4, 4, 3 + i * 4, i < bars ? (pxl ? (clk ? pp.mid : px::acc()) : P.pri) : (pxl ? px::uiDim() : P.dim));
}

// Envia para a tela só as linhas que mudaram desde o último quadro
static void pushFrame() {
  uint16_t* buf = (uint16_t*)fb.getBuffer();
  if (!buf || !prevFrame) return;
  lcd.startWrite();
  int y = 0;
  while (y < SH) {
    if (memcmp(buf + y * SW, prevFrame + y * SW, SW * 2) == 0) { y++; continue; }
    int y0 = y; while (y < SH && memcmp(buf + y * SW, prevFrame + y * SW, SW * 2) != 0) y++;
    lcd.pushImage(0, y0, SW, y - y0, (lgfx::swap565_t*)(buf + y0 * SW));
    memcpy(prevFrame + y0 * SW, buf + y0 * SW, (y - y0) * SW * 2);
  }
  lcd.endWrite();
}

// Cores do painel: ordem RGB/BGR e inversão, aplicadas na hora
static void applyPanel() {
  auto* p = (lgfx::Panel_Device*)lcd.getPanel();
  auto c = p->config(); c.rgb_order = S.lcdBGR; p->config(c);
  lcd.setRotation(1); lcd.invertDisplay(S.lcdInvert);
  scene::dirty = true;
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[relogio] Relogio Construtor 1.13.0");
  esp_task_wdt_init(20, true);   // conexões seguras seguidas (clima, Spotify) com um envio de jogo ocupam o núcleo 0 por mais de 5 s
  loadSettings(); applyTheme();
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000);
  pinMode(PIN_TP_RST, OUTPUT); digitalWrite(PIN_TP_RST, LOW); delay(10); digitalWrite(PIN_TP_RST, HIGH); delay(60);
  pinMode(PIN_TP_INT, INPUT_PULLUP);
  pinMode(0, INPUT_PULLUP);
  lcd.init(); applyPanel(); lcd.setBrightness(S.bright * 255 / 100);
  fb.setPsram(true); fb.setColorDepth(16);
  if (!fb.createSprite(SW, SH)) Serial.println("[relogio] sem PSRAM para o quadro!");
  prevFrame = (uint16_t*)ps_malloc(SW * SH * 2);
  if (prevFrame) memset(prevFrame, 0xA5, SW * SH * 2);
  Serial.printf("[relogio] PSRAM livre: %u\n", ESP.getFreePsram());
  agenda::load();
  if (!agenda::lock) agenda::lock = xSemaphoreCreateMutex();
  audio::volume = S.volume; audio::begin();
  net::early();                 // o Wi-Fi vai conectando enquanto a abertura passa
  { esp_reset_reason_t r = esp_reset_reason();   // depois de uma falha, volta direto e sem barulho
    if (r == ESP_RST_PANIC || r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT || r == ESP_RST_BROWNOUT) { intro::frame(fb, intro::END); pushFrame(); }
    else intro::play(true, []() { int x, y; return S.tpCal && readTouch(x, y); }); }
  px::ptxt(fb, S.ssid.length() ? "CONECTANDO..." : "INICIANDO...", 160, 226, C(0x8a9ad0), 1, top_center); pushFrame();
  net::onSettingsChanged = []() { scene::dirty = true; applyTheme(); applyPanel(); lcd.setBrightness(S.bright * 255 / 100); audio::setVolume(S.volume); setenv("TZ", S.tz.c_str(), 1); tzset(); };
  games::begin(); games::routes();
  net::begin();
  if (!S.tpCal) startCalib();   // primeira vez: calibra o toque
  if (sim::saved()) sim::start();   // estava em simulação quando a energia caiu: continua
}

void loop() {
  static uint32_t last = millis();
  uint32_t nowMs = millis(); float dt = min(0.05f, (nowMs - last) / 1000.0f); last = nowMs;
  updateNow();
  if (simOn && calStep < 0) sim::tick();
  bat::update();
  net::loop();
  // Botão BOOT segurado por 1 s ou pedido do painel: calibrar o toque
  static uint32_t bootDown = 0;
  if (digitalRead(0) == LOW) { if (!bootDown) bootDown = nowMs; else if (nowMs - bootDown > 1000 && calStep < 0) { startCalib(); bootDown = nowMs + 600000; } } else bootDown = 0;
  if (games::running) {                        // jogo na tela: só o necessário do resto, entre um quadro e outro
    static uint32_t gn = 0, gLast = 0; games::frame(); updateLed();
    if (games::running && ++gn % 6 == 0) {
      float gdt = min(0.3f, (nowMs - gLast) / 1000.0f); gLast = nowMs; int x, y;
      static bool touched = true; bool t = readTouch(x, y); if (t && !touched) { games::pause(); ptr.down = false; touchHold = true; } touched = t;
      games::focus(page == 11, t || games::keys());
      pg::update(gdt);
      agenda::update(gdt, [](int src) { ledColor = agenda::SRC_COL[src % agenda::NSRC]; ledUntil = millis() + 4000; });
      if (agenda::alarmOn || net::wantCalib) games::pause();   // o alarme aparece e toca; depois é só continuar
    }
    return;
  }
  if (net::wantCalib) { net::wantCalib = false; startCalib(); }
  if (intro::ask == -1) { intro::ask = -2; games::pause(); intro::play(true, nullptr); }
  if (intro::ask >= 0) { intro::frame(fb, intro::ask / 1000.0f); pushFrame(); delay(30); return; }
  if (calStep >= 0) { calibLoop(); pushFrame(); delay(16); return; }
  // Toque
  static bool wasDown = false; int tx = 0, ty = 0;
  bool down = readTouch(tx, ty);
  if (touchHold) { if (down) down = false; else touchHold = false; }   // o toque que pausou o jogo não aperta um botão do menu
  if (simOn) sim::touch(down);
  else if (down && !wasDown) onPointer(0, tx, ty); else if (down) onPointer(1, tx, ty); else if (wasDown) onPointer(2, ptr.x, ptr.y);
  wasDown = down;
  // Palmas
  int claps = audio::takeClaps();
  if (claps && !simOn) { if (agenda::alarmOn) agenda::stopAlarm(); else if (agenda::showing) agenda::dismiss(); else if (page == 0) B.onClap(claps); }
  // Sopro no microfone: som forte e contínuo (palma é curta) vira rajada de vento
  { static float blowT = 0; static uint32_t blowAt = 0;
    if (audio::level > 0.22f && audio::nNotes == 0 && !simOn) blowT += dt; else blowT = max(0.0f, blowT - dt * 2);
    if (blowT > 0.6f && millis() - blowAt > 4000) { blowAt = millis(); blowT = 0; scene::gustBoost = 40; if (page == 0) B.onBlow(); } }
  // Lógica
  games::focus(page == 11, down || games::keys());
  games::update(page == 11);
  if (games::running) return;   // acabou de abrir um jogo
  pg::update(dt);
  if (timeOk) { B.update(dt); scene::update(dt); }
  if (page == 0 && S.face == 0 && !B.m.sleeping && !B.m.grabbed && rnd(0, 1) < dt * 0.5f && px::musicOn())   // notinhas quando tem música
    B.part(2, B.m.x + rnd(-6, 10), B.m.y - 44, rnd(-8, 14), rnd(-40, -26), 1.6f, C(rnd(0, 1) < 0.5f ? 0x1ed760 : 0xfff0c0), -6);
  agenda::update(dt, [](int src) {
    ledColor = agenda::SRC_COL[src % agenda::NSRC]; ledUntil = millis() + 4000;
    if (page == 0) B.letter(src);
  });
  updateLed();
  // Desenho
  buttons.clear();
  drawPage(page);
  drawStatus();
  gaveta::draw(fb, dt); games::icon(fb);
  px::banner(fb);
  px::alarm(fb);
  if (simOn) sim::hint(fb);
  pushFrame();
  { static uint32_t fT = 0, fN = 0, hT = 0; fN++; if (nowMs - fT >= 1000) { fpsNow = fN * 1000.0f / (nowMs - fT); fN = 0; fT = nowMs; }
    if (nowMs - hT >= 60000 || hT == 0) { hT = nowMs | 1; rssiHist[nHist % 48] = WiFi.status() == WL_CONNECTED ? (int8_t)WiFi.RSSI() : -100; nHist++; } }
  uint32_t spent = millis() - nowMs; if (spent < 33) delay(33 - spent);   // ~30 quadros por segundo
}
