// scene.h — o céu vivo atrás das horas, ligado ao tempo real da cidade (Open-Meteo):
// cor do céu pela hora (madrugada, aurora, dia, entardecer, noite) e pela cobertura de nuvens,
// sol com brilho (some atrás das nuvens), lua com a fase do dia, estrelas, nuvens em camadas
// que andam com o vento, pássaros em dia aberto, rajadas de vento, chuva inclinada pelo vento
// com respingos, tempestade com raio, neve e neblina. Só céu: nada de prédios ou morros
// atrás dos números, para a hora continuar fácil de ler.
#pragma once
#include "state.h"
#include "audio.h"

namespace scene {

static volatile bool dirty = true;
static const float GYS = 184;                 // linha do chão (igual ao Construtor)
static float dayK = 1, overcast = 0, light = 1;
static uint32_t skyTop = 0x2f6fc0, skyHor = 0x9cc8ee;

static uint32_t mixRGB(uint32_t a, uint32_t b, float k) {
  k = clampf(k, 0, 1);
  // em int com sinal: quando o canal de b é menor que o de a, a conta em unsigned dava cores malucas
  int ar = (int)((a >> 16) & 255), ag = (int)((a >> 8) & 255), ab = (int)(a & 255);
  int br = (int)((b >> 16) & 255), bg = (int)((b >> 8) & 255), bb = (int)(b & 255);
  int r = constrain(ar + (int)lroundf((br - ar) * k), 0, 255), g = constrain(ag + (int)lroundf((bg - ag) * k), 0, 255), bl = constrain(ab + (int)lroundf((bb - ab) * k), 0, 255);
  return (r << 16) | (g << 8) | bl;
}
static float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
// quanto de "dia" tem na hora h (0 noite, 1 dia), suave em volta do nascer e do pôr do sol da cidade
static float dayAt(float h) { return smooth(W.rise - 0.6f, W.rise + 0.8f, h) * (1 - smooth(W.set - 0.8f, W.set + 0.6f, h)); }
// perto do crepúsculo (1 no nascer/pôr do sol, 0 a mais de ~1h10 dele)
static float twilight(float h) { float a = fabsf(h - W.set), b = fabsf(h - W.rise); return 1 - clampf(min(a, b) / 1.2f, 0, 1); }
static bool isNight() { return dayAt(hourF()) < 0.3f; }
static float hash1(int i) { uint32_t h = i * 2654435761u; h ^= h >> 13; h *= 0x5bd1e995; h ^= h >> 15; return (h & 0xffff) / 65535.0f; }
static float moonPhase() { double d = (time(nullptr) - 947182440.0) / 86400.0; float p = fmod(d / 29.530588853, 1.0); return p < 0 ? p + 1 : p; }
static uint32_t rainySeasonGrass() { return (NOW.tm_mon >= 9 || NOW.tm_mon <= 3) ? 0x3c6e34 : 0x6e6a34; }   // verde nas águas, palha na seca
static bool wet() { String k = wxKind(); return k == "rain" || k == "storm"; }

// Cores do céu: hora do dia + nuvens
static void computeSky() {
  float h = hourF(), rise = W.rise, set = W.set;
  dayK = dayAt(h);
  float twR = max(0.0f, 1 - fabsf(h - rise) / 1.0f), twS = max(0.0f, 1 - fabsf(h - set) / 1.0f), tw = max(twR, twS);
  // Dia: azul médio (não muito claro, para o amarelo dos números aparecer); noite: azul-marinho
  uint32_t top = mixRGB(0x050a1c, 0x2a62b4, dayK), hor = mixRGB(0x16234a, 0x7fb4e4, dayK);
  hor = mixRGB(hor, twR > twS ? 0xf59a5a : 0xee6a58, tw * 0.8f);
  top = mixRGB(top, 0x3a3a82, tw * 0.45f);
  String k = wxKind();
  overcast = W.cloud / 100.0f;
  if (k == "rain") overcast = max(overcast, 0.85f); if (k == "storm") overcast = 1; if (k == "snow") overcast = max(overcast, 0.7f);
  if (forceWx.length()) overcast = k == "clear" ? 0.05f : k == "cloud" ? 0.75f : max(overcast, 0.9f);
  uint32_t gray = mixRGB(0x141824, 0x7d8898, dayK); if (k == "storm") gray = mixRGB(0x0c0e14, 0x4a505c, dayK);
  float g = overcast * (k == "storm" ? 0.95f : 0.7f);
  skyTop = mixRGB(top, gray, g); skyHor = mixRGB(hor, mixRGB(gray, 0xb0b8c4, 0.25f * dayK), g);
  light = 0.25f + 0.75f * dayK * (1 - 0.35f * overcast);
}

// Lua com a fase do dia (hemisfério sul: crescente acesa à esquerda)
static void moon(LGFX_Sprite& s, float x, float y, float r, uint16_t bg) {
  float p = moonPhase();
  s.fillCircle(x, y, r, C(0xeef1fa));
  s.fillCircle(x - r * 0.3f, y - r * 0.25f, r * 0.2f, C(0xd2d8ea)); s.fillCircle(x + r * 0.3f, y + r * 0.3f, r * 0.15f, C(0xd2d8ea));
  float k = cosf(p * 6.2832f), off = r * (1 - k) * 1.02f;
  float sgn = (p < 0.5f) == (S.lat < 0) ? 1 : -1;
  if (k > -0.97f) s.fillCircle(x + sgn * off, y, r + 0.6f, bg);
}

// ─── Estado da animação ───────────────────────────────────────────────────
struct Cloud { float x, y, s, v; uint8_t layer; };
static Cloud clouds[12]; static int nClouds = 0;
static float drops[110][3]; static int nDrops = 0;
static float splash[10][3];
static float flash = 0, boltX = 0, boltT = 0;
static float birdX = -80, birdY = 40, birdT = 0, birdWait = 3;
static float gustX[6], gustY[6], gustL[6];
static uint32_t boltSeed = 1;

static float gustBoost = 0;   // rajada extra (sopro no microfone), cai sozinha
static float windK() { return W.wind + gustBoost; }   // km/h
// Para onde o vento sopra na tela: +1 direita (vento de oeste), -1 esquerda (vento de leste)
static float windS() { float v = -sinf(W.wdir * 0.0174533f); return v < -0.15f ? -1.0f : 1.0f; }

static void spawnCloud(Cloud& c, bool anywhere) {
  c.layer = rnd(0, 1) < 0.5f ? 0 : 1;
  c.s = c.layer ? rnd(0.9f, 1.4f) : rnd(0.55f, 0.85f);
  c.y = c.layer ? rnd(14, 60) : rnd(6, 34);
  c.v = c.layer ? rnd(1.0f, 1.4f) : rnd(0.5f, 0.8f);
  c.x = anywhere ? rnd(-60, 320) : (windS() > 0 ? -70 - rnd(0, 60) : 330 + rnd(0, 60));
}

static void update(float dt) {
  static uint32_t last = 0; if (dirty || millis() - last > 15000) { computeSky(); last = millis(); dirty = false; }
  gustBoost = max(0.0f, gustBoost - dt * 12);
  String wx = wxKind(); float wind = windK();
  // Nuvens: quantas pela cobertura real
  int want = (int)lroundf(overcast * 10); if (want > 12) want = 12; if (overcast > 0.05f && want < 1) want = 1;
  while (nClouds < want) spawnCloud(clouds[nClouds++], true);
  nClouds = want;
  float drift = 3 + wind * 0.9f;   // px/s: vento fraco = nuvem quase parada; forte = corre
  for (int i = 0; i < nClouds; i++) { clouds[i].x += windS() * drift * clouds[i].v * dt; if (clouds[i].x > 360 || clouds[i].x < -110) spawnCloud(clouds[i], false); }
  // Chuva e neve pela intensidade
  int nd = 0; if (wx == "rain") nd = clampf(35 + W.rainMM * 25, 35, 90); if (wx == "storm") nd = 110; if (wx == "snow") nd = 60;
  while (nDrops < nd) { drops[nDrops][0] = rnd(0, 360); drops[nDrops][1] = rnd(-20, GYS); drops[nDrops][2] = rnd(0.7f, 1.3f); nDrops++; }
  nDrops = nd;
  float sp = wx == "snow" ? 26 : 300, slant = wx == "snow" ? wind * 0.6f : 15 + wind * 2.2f;
  for (int i = 0; i < nDrops; i++) {
    drops[i][1] += sp * drops[i][2] * dt; drops[i][0] += (wx == "snow" ? sinf(drops[i][1] / 11 + i) * 10 + windS() * slant : windS() * slant) * dt;
    if (drops[i][1] > GYS + 4) {
      if (wx != "snow") for (int k = 0; k < 10; k++) if (splash[k][2] <= 0) { splash[k][0] = drops[i][0]; splash[k][1] = GYS + rnd(2, 14); splash[k][2] = 1; break; }
      drops[i][1] = rnd(-20, 0); drops[i][0] = rnd(0, 380);
    }
    if (drops[i][0] < -10) drops[i][0] += 380; if (drops[i][0] > 370) drops[i][0] -= 380;
  }
  for (int k = 0; k < 10; k++) if (splash[k][2] > 0) splash[k][2] -= dt * 3.5f;
  // Raio
  if (wx == "storm" && rnd(0, 1) < dt * 0.12f) { flash = 1; boltX = rnd(30, 290); boltSeed = esp_random(); audio::tone(55, 0.7f, 0.4f, 2); }
  if (flash > 0) flash -= dt * 2.0f;
  // Pássaros: de dia, sem chuva e sem vento forte
  bool birdsOk = dayK > 0.6f && !wet() && wx != "snow" && wind < 25 && overcast < 0.95f;
  if (birdX > -60 && birdX < 380) { birdX += (24 + wind * 0.5f) * dt; birdT += dt; }
  else if (birdsOk) { birdWait -= dt; if (birdWait <= 0) { birdX = -50; birdY = rnd(30, 70); birdWait = rnd(15, 40); } }
  // Rajadas de vento visíveis a partir de 15 km/h
  int ng = wind < 15 ? 0 : wind < 25 ? 3 : 6;
  for (int i = 0; i < 6; i++) {
    if (i >= ng) { gustL[i] = 0; continue; }
    if (gustL[i] <= 0) { gustX[i] = windS() > 0 ? rnd(-60, 0) : rnd(320, 380); gustY[i] = rnd(40, GYS - 10); gustL[i] = rnd(14, 30); }
    gustX[i] += windS() * (80 + wind * 4) * dt; if (gustX[i] > 390 || gustX[i] < -70) gustL[i] = 0;
  }
}

// Uma nuvem fofa: barriga em sombra embaixo, topo iluminado
static void cloud(LGFX_Sprite& s, float x, float y, float k, uint16_t lit, uint16_t shade) {
  s.fillEllipse(x + 18 * k, y + 7 * k, 30 * k, 8 * k, shade);
  s.fillCircle(x, y + 3 * k, 10 * k, lit); s.fillCircle(x + 12 * k, y - 4 * k, 13 * k, lit);
  s.fillCircle(x + 27 * k, y - 1 * k, 11 * k, lit); s.fillCircle(x + 38 * k, y + 4 * k, 8 * k, lit);
  s.fillRect(x, y + 3 * k, 38 * k, 6 * k, lit);
}

// Fundo: céu, estrelas, sol/lua, nuvens, pássaros e vento
static void drawBack(LGFX_Sprite& s, int y0, bool withSun = true) {
  // Céu em gradiente (de 2 em 2 linhas) até embaixo
  for (int y = 0; y < CH; y += 2) s.fillRect(0, y0 + y, SW, 2, C(mixRGB(skyTop, skyHor, powf(min(1.0f, y / GYS), 1.2f))));
  uint32_t ms = millis();
  uint16_t topC = C(skyTop);
  // Estrelas
  float starA = (1 - dayK) * (1 - overcast * 1.1f);
  if (starA > 0.08f) for (int i = 0; i < 60; i++) {
    float x = hash1(i) * SW, y = hash1(i + 500) * 110; float tw = 0.5f + 0.5f * sinf(ms / 650.0f + i * 1.7f);
    uint16_t bg = C(mixRGB(skyTop, skyHor, y / GYS));
    s.drawPixel(x, y + y0, mix565(bg, 0xFFFF, starA * (0.35f + 0.55f * hash1(i + 900)) * (0.55f + 0.45f * tw)));
  }
  // Sol ou lua num arco alto
  if (withSun) {
    bool nt = isNight(); float h = hourF(), f;
    if (!nt) f = (h - W.rise) / (W.set - W.rise); else { float len = 24 - (W.set - W.rise); f = fmodf(h - W.set + 24, 24) / len; }
    f = clampf(f, 0, 1); float x = 22 + f * 276, y = 62 - sinf(f * 3.1416f) * 48 + y0;
    uint16_t bg = C(mixRGB(skyTop, skyHor, (y - y0) / GYS));
    if (nt) { if (overcast < 0.9f) { s.fillCircle(x, y, 13, mix565(bg, C(0xdfe6ff), 0.12f)); moon(s, x, y, 7, bg); } }
    else {
      float vis = 1 - clampf((overcast - 0.5f) * 2, 0, 0.85f);   // nublado: o sol vira só um brilho
      uint16_t sc = C(mixRGB(0xffd24a, 0xff9a4a, 1 - min(1.0f, sinf(f * 3.1416f) * 2.5f)));
      s.fillCircle(x, y, 22, mix565(bg, sc, 0.12f * vis + 0.05f)); s.fillCircle(x, y, 15, mix565(bg, sc, 0.25f * vis + 0.06f));
      if (vis > 0.4f) s.fillCircle(x, y, 9, mix565(bg, sc, vis));
    }
  }
  // Nuvens: camada de trás menor e mais apagada, a da frente maior
  uint32_t litC = mixRGB(0x3a4152, 0xf4f6fa, light), shC = mixRGB(litC, 0x2a3040, 0.25f + overcast * 0.35f);
  if (wxKind() == "storm") { litC = mixRGB(0x2a2e38, 0x7a808c, light); shC = mixRGB(litC, 0x0c0e12, 0.5f); }
  for (int layer = 0; layer < 2; layer++) {
    uint16_t lit = C(layer ? litC : mixRGB(litC, skyTop, 0.35f)), sh = C(layer ? shC : mixRGB(shC, skyTop, 0.35f));
    for (int i = 0; i < nClouds; i++) if (clouds[i].layer == layer) cloud(s, clouds[i].x, clouds[i].y + y0, clouds[i].s, lit, sh);
  }
  // Céu fechado: faixa de nuvens no alto
  if (overcast > 0.8f) {
    uint16_t deck = C(mixRGB(litC, skyTop, 0.2f)), deckSh = C(shC);
    float off = fmodf(windS() * ms / 1000.0f * (2 + W.wind * 0.6f), 40); if (off < 0) off += 40;
    for (int i = -1; i < 10; i++) { float x = i * 40 + off; s.fillEllipse(x, y0 + 6, 30, 12, deckSh); s.fillEllipse(x + 20, y0 + 2, 28, 10, deck); }
  }
  // Pássaros (asas batendo)
  if (birdX > -60 && birdX < 380) {
    uint16_t bc = C(mixRGB(0x10161e, 0x2a3240, 0.2f));
    for (int i = 0; i < 4; i++) { float bx = birdX - i * 14 - (i % 2) * 5, by = birdY + (i % 2) * 8 + sinf(birdT * 2 + i) * 2 + y0, w = sinf(birdT * 10 + i * 1.7f) * 3;
      s.drawLine(bx - 4, by - w, bx, by, bc); s.drawLine(bx, by, bx + 4, by - w, bc); }
  }
  // Chão: grama escura (verde de dia, quase preta à noite) com tufos que balançam no vento
  uint32_t g1 = mixRGB(0x0c140e, rainySeasonGrass(), light), g2 = mixRGB(g1, 0x000000, 0.65f);
  for (int y = GYS + 1; y < CH; y += 2) s.fillRect(0, y0 + y, SW, 2, C(mixRGB(g1, g2, (y - GYS) / (CH - GYS))));
  uint16_t tuft = C(mixRGB(g1, 0xffffff, 0.12f));
  float sw = sinf(ms / 700.0f) * min(4.0f, 0.6f + W.wind * 0.12f) + windS() * W.wind * 0.08f;
  for (int i = 0; i < 40; i++) { float x = hash1(i + 1300) * SW, hh = 3 + hash1(i + 1400) * 4, ph = sinf(ms / 500.0f + i) * 0.6f; s.drawLine(x, y0 + GYS + 1, x + sw + ph, y0 + GYS + 1 - hh, tuft); }
  // Rajadas de vento
  uint16_t gc = C(mixRGB(skyHor, 0xffffff, 0.45f));
  for (int i = 0; i < 6; i++) if (gustL[i] > 0) { float x = gustX[i], y = gustY[i] + y0 + sinf(x / 20) * 2; s.drawFastHLine(x, y, gustL[i], gc); s.drawFastHLine(x + gustL[i] * 0.4f, y + 3, gustL[i] * 0.5f, gc); }
}

// Chuva, neve, respingos e raio (por cima)
static void drawFront(LGFX_Sprite& s, int y0) {
  String wx = wxKind();
  uint16_t rc = C(mixRGB(0x8aa4cc, 0xd8e6ff, light));
  float sl = 3 + W.wind * 0.12f;
  if (wx == "snow") for (int i = 0; i < nDrops; i++) s.fillCircle(drops[i][0], drops[i][1] + y0, drops[i][2] * 1.2f, 0xFFFF);
  else for (int i = 0; i < nDrops; i++) { float x = drops[i][0], y = drops[i][1] + y0, L = 6 + drops[i][2] * 3; s.drawLine(x, y, x + windS() * sl, y + L, rc); }
  for (int k = 0; k < 10; k++) if (splash[k][2] > 0) { float a = 1 - splash[k][2]; s.drawEllipse(splash[k][0], splash[k][1] + y0, 2 + a * 5, 1 + a * 1.5f, rc); }
  if (flash > 0.55f) {
    uint32_t sd = boltSeed; auto r = [&sd]() { sd = sd * 1103515245 + 12345; return ((sd >> 16) & 1023) / 1023.0f; };
    float x = boltX, y = y0 + 4; for (int i = 0; i < 8; i++) { float nx = x + (r() - 0.5f) * 22, ny = y + 15; s.drawWideLine(x, y, nx, ny, 1.2f, 0xFFFF); x = nx; y = ny; }
  }
  if (flash > 0.75f) { s.setColor(C(0xe8ecff)); for (int y = 0; y < CH; y += 4) s.drawFastHLine(0, y + y0, SW); }
}

}  // namespace scene
