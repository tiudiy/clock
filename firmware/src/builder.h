// builder.h — o mostrador Construtor em C++: barras soltas, o operário, a rotina do dia e o clima.
// Porte do js/builder.js e js/life.js do site, com a mesma geometria (área de conteúdo 320 x 216).
#pragma once
#include "state.h"
#include "audio.h"

namespace bld {

// Geometria do visual pixel art (1.4): dígitos grandes no meio, chão embaixo, caixa no canto esquerdo
static const float GY = 184, DW = 62, DH = 100, TOP = 44, BL = 12, BW = 8, COLX = 153, GRAV = 1100;
static const float DX[4] = { 12, 80, 176, 244 };
static const float CR_X0 = 6, CR_X1 = 46, CR_TOP = GY - 22, CR_CX = 26;
static const uint8_t SEG[10] = { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f };
static const uint16_t OUTL = 0x10A4;  // contorno #141420
static int OY = SB;                    // deslocamento vertical na tela

struct Slot { float x, y; bool vert; };
static Slot slot(int d, int s) {
  float x0 = DX[d], cx = x0 + DW / 2, L = x0 + 5, R = x0 + DW - 5;
  switch (s) {
    case 0: return { cx, TOP + 5, false };
    case 1: return { R, TOP + DH * 0.25f + 1, true };
    case 2: return { R, TOP + DH * 0.75f - 1, true };
    case 3: return { cx, TOP + DH - 5, false };
    case 4: return { L, TOP + DH * 0.75f - 1, true };
    case 5: return { L, TOP + DH * 0.25f + 1, true };
    default: return { cx, TOP + DH / 2, false };
  }
}

// Roupas
struct Outfit { const char* nome; uint32_t shirt, pants; uint8_t hat; bool beard, stripes; };
enum { H_HARD, H_HELMET, H_CHEF, H_BANDANA, H_NINJA, H_WIZARD, H_SANTA, H_STRAW };
static const Outfit OUTFITS[] = {
  { "Operario", 0xff7a1a, 0x2c4a86, H_HARD, false, false },
  { "Astronauta", 0xe8ecf4, 0xd0d6e2, H_HELMET, false, false },
  { "Chef", 0xffffff, 0x2a2a35, H_CHEF, false, false },
  { "Pirata", 0xf4f4f4, 0x3a2a1a, H_BANDANA, false, true },
  { "Ninja", 0x1c1c24, 0x1c1c24, H_NINJA, false, false },
  { "Mago", 0x4a3aa0, 0x3a2e80, H_WIZARD, true, false },
  { "Papai Noel", 0xd02828, 0xd02828, H_SANTA, true, false },
  { "Caipira", 0xe86a3a, 0x3a5aa0, H_STRAW, false, true },
};
static const int NOUTFITS = 8;
static int outfitNow() { if (S.outfit >= 0 && S.outfit < NOUTFITS) return S.outfit; if (NOW.tm_mon == 11) return 6; if (NOW.tm_mon == 5 || NOW.tm_mon == 6) return 7; return 0; }

struct Bar { float x, y, a, vx, vy, va; bool rest; float t, tx, ty, sx, sy; };
struct Part { float x, y, vx, vy, t, life, g; uint16_t col; uint8_t k; };  // k: 0 ponto, 1 Z, 2 nota, 3 coração, 4 gota
enum TaskK { T_NONE, T_TAKE, T_PLACE, T_FETCH, T_DROP, T_IDLE, T_SLEEP, T_WAKE };
enum Idle { I_WANDER, I_WAVE, I_COFFEE, I_LUNCH, I_PAPER, I_SWEEP, I_WATER, I_GUITAR, I_UMBRELLA, I_ICECREAM, I_WARM, I_LETTER, I_LOOK,
            I_KITE, I_KICK, I_BALL, I_STARS, I_THROW, I_PERCH };

struct Man {
  float x = 236, y = GY, vx = 0, vy = 0, ph = 0, sit = 0, crouch = 0, wave = 0, dizzy = 0, emoteT = 0, blink = 0;
  int face = -1; bool air = false, moving = false, carry = false, sleeping = false, grabbed = false, reached = false;
  bool handsUp = false, lookUp = false, shy = false; int prop = -1; char emote[4] = ""; float kick = 0, throwArm = 0;
};

class Builder {
 public:
  bool slots[28] = { false };
  int target[4] = { 0, 0, 0, 0 };
  Man m;
  bool acted = false;
  TaskK task = T_NONE; int tSlot = -1; int idle = I_WANDER; float tT = 0, tX = 0, tPh = 0; int letterSrc = 0;
  float idleWait = 2; float dropT = 0;
  bool built = false; int lastMin = -1, fireHour = -1;
  Bar flying[6]; int nFly = 0;
  Bar loose[8]; int nLoose = 0;
  Part parts[160]; int nParts = 0;
  float drops[60][2]; bool dropsInit = false;
  float flash = 0, plantH = 6, cloudX[4] = { 20, 110, 200, 280 };
  float grabOffX = 0, grabOffY = 0, lastPx = 0, lastPy = 0; uint32_t lastPt = 0;
  // Brincadeiras: pedrinha com física, pipa, bola e a pedra que "quebra" a tela
  float pebX = 70, pebY = GY - 2, pebVx = 0, pebVy = 0; bool pebRest = true; int kicks = 0;
  float kiteX = 0, kiteY = 0, kiteT = 0, ballT = 0, climbT = 0; int ballHits = 0, kiteD = -1;
  float thrT = -1, thrX0 = 0, thrY0 = 0, crackX = 0, crackY = 0, crackT = 0, whiteT = 0; uint32_t crackSeed = 1, lastThrow = 0;

  // Modo simulação: a cena arruma o palco e escolhe a brincadeira (simAct; -1 = sorteio normal)
  int simAct = -1;
  void stage(float x) {
    digits(); snap(); built = true; nFly = nLoose = nParts = 0; flash = 0;
    m = Man(); m.x = x; task = T_NONE; tSlot = -1; idleWait = 0.3f; tT = tPh = 0; acted = false; dropT = 0;
    pebX = 110; pebY = GY - 2; pebVx = pebVy = 0; pebRest = true; kiteT = 0; thrT = -1; crackT = whiteT = 0;
    lastMin = NOW.tm_min; fireHour = -1;
  }
  void act(int k, float secs) {
    task = T_IDLE; idle = k; tT = secs; tPh = 0; tX = clampf(m.x + (m.x < 180 ? 1 : -1) * rnd(20, 60), 64, 300);
    m.sit = 0; kicks = 0; ballT = 0; ballHits = 0; kiteT = 0; kiteD = -1;
  }
  // Já começa no meio da ação, sem a caminhada até o lugar (as cenas da simulação são curtas)
  void ready() {
    switch (idle) {
      case I_COFFEE: case I_ICECREAM: case I_BALL: case I_WATER: tPh = 1; break;
      case I_LUNCH: case I_PAPER: case I_GUITAR: case I_STARS: tPh = 1; m.sit = 1; break;
      case I_THROW: tPh = 1; tT = 1.2f; break;
      case I_KITE: case I_PERCH:
        for (int d = 3; d >= 0; d--) if (slots[d * 7] && (kiteD < 0 || d == 1)) kiteD = d;
        if (kiteD >= 0) { m.x = DX[kiteD] + DW / 2; m.y = TOP - 1; m.sit = 1; tPh = 3; kiteT = 1; }
        break;
    }
  }
  void digits() {
    int h = NOW.tm_hour; if (!S.h24) h = h % 12 ? h % 12 : 12;
    target[0] = h / 10; target[1] = h % 10; target[2] = NOW.tm_min / 10; target[3] = NOW.tm_min % 10;
    if (!S.h24 && target[0] == 0) target[0] = -1;
  }
  bool want(int i) { int d = target[i / 7]; return d >= 0 && ((SEG[d] >> (i % 7)) & 1); }
  void snap() { for (int i = 0; i < 28; i++) slots[i] = want(i); }
  int countDiff() { int n = 0; for (int i = 0; i < 28; i++) if (slots[i] != want(i)) n++; return n; }
  bool night() { float h = hourF(); return h < W.rise || h > W.set; }
  bool bedtime() { float h = hourF(); return h >= 22.5f || h < 6; }

  void part(uint8_t k, float x, float y, float vx, float vy, float life, uint16_t col, float g = 260) {
    if (nParts < 160) parts[nParts++] = { x, y, vx, vy, 0, life, g, col, k };
  }
  void sparks(float x, float y, int n, uint16_t col) { for (int i = 0; i < n; i++) { float a = rnd(0, 6.283f), v = rnd(40, 110); part(0, x, y, cosf(a) * v, sinf(a) * v - 30, rnd(0.3f, 0.6f), col); } }
  void emote(const char* e, float t) { strncpy(m.emote, e, 3); m.emote[3] = 0; m.emoteT = t; }
  void fireworks(int n) {
    uint16_t cols[] = { P.pri, P.acc, C(0xffd23c), C(0xff5c8a), C(0x7dff8a) };
    for (int k = 0; k < n; k++) { float cx = rnd(40, 280), cy = rnd(20, 70); uint16_t c = cols[k % 5]; for (int i = 0; i < 18; i++) { float a = i * 0.349f, v = rnd(40, 80); part(0, cx, cy, cosf(a) * v, sinf(a) * v, rnd(0.8f, 1.4f), c, 40); } }
    audio::sfx("chime");
  }

  static float windS() { float v = -sinf(W.wdir * 0.0174533f); return v < -0.15f ? -1.0f : 1.0f; }
  void crack(float x, float y) {
    crackX = x; crackY = y; crackT = 8; whiteT = 0.09f; crackSeed = esp_random();
    audio::tone(2600, 0.03f, 0.7f, 2); audio::tone(1500, 0.06f, 0.6f, 2, 30); audio::tone(800, 0.12f, 0.5f, 2, 80);
    audio::tone(3200, 0.05f, 0.25f, 1, 220); audio::tone(3800, 0.05f, 0.2f, 1, 320); audio::tone(2900, 0.05f, 0.18f, 1, 430);
  }

  // ─── Movimento ───────────────────────────────────────────────────────────
  bool walk(float x, float dt) {
    float d = x - m.x;
    if (fabsf(d) < 1.5f) { m.moving = false; return true; }
    float sp = countDiff() > 2 ? 78 : 46; if (m.dizzy > 0) sp *= 0.4f;
    m.face = d > 0 ? 1 : -1; m.moving = true;
    float st = sp * dt; m.x += fabsf(d) < st ? d : (d > 0 ? st : -st);
    m.ph += dt * sp * 0.22f;
    return false;
  }
  float handY() { return m.y - 46; }

  // ─── Planejamento ────────────────────────────────────────────────────────
  int nearest(bool rem) {
    int best = -1; float bd = 1e9;
    for (int i = 0; i < 28; i++) { bool need = rem ? (slots[i] && !want(i)) : (!slots[i] && want(i)); if (!need) continue; Slot s = slot(i / 7, i % 7); float d = fabsf(s.x - m.x); if (d < bd) { bd = d; best = i; } }
    return best;
  }
  void plan() {
    m.reached = false; tPh = 0; tT = 0; acted = false;
    if (m.carry) { int a = nearest(false); if (a >= 0) { task = T_PLACE; tSlot = a; } else { task = T_DROP; } return; }
    int r = nearest(true); if (r >= 0) { task = T_TAKE; tSlot = r; return; }
    int a = nearest(false); if (a >= 0) { task = T_FETCH; return; }
    if (bedtime()) { task = T_SLEEP; return; }
    if (idleWait > 0) { task = T_NONE; return; }
    pickIdle();
  }
  void pickIdle() {
    if (simAct >= 0) { act(simAct, 9); return; }
    task = T_IDLE; tT = rnd(5, 9); tX = rnd(64, 300); tPh = 0;
    String wx = wxKind(); float h = hourF(); float r = rnd(0, 1);
    bool wet = wx == "rain" || wx == "storm";
    if (wet) { idle = I_UMBRELLA; return; }
    // Pedra na tela: raro (no máximo uma vez a cada 20 min)
    if ((lastThrow == 0 ? millis() > 600000UL : millis() - lastThrow > 1200000UL) && r < 0.06f) { idle = I_THROW; tT = 12; tX = rnd(60, 220); return; }
    r = rnd(0, 1);
    // Noite antes de dormir: senta e olha a lua e as estrelas
    if (night() && !bedtime() && wx != "snow" && r < 0.45f) { idle = I_STARS; tT = rnd(14, 22); tX = rnd(40, 200); return; }
    // Vento bom de dia: solta pipa
    if (!night() && W.wind >= 6 && W.wind <= 40 && wx != "snow" && r < 0.35f) { idle = I_KITE; tT = rnd(14, 22); tX = rnd(40, 200); kiteT = 0; return; }
    // De dia, às vezes sobe num dígito para contemplar a paisagem
    if (!night() && wx != "fog" && wx != "snow" && r > 0.8f && anyTop()) { idle = I_PERCH; tT = rnd(14, 20); kiteD = -1; return; }
    r = rnd(0, 1);
    if (W.temp >= 30 && r < 0.5f) { idle = I_ICECREAM; return; }
    if (W.temp <= 14 && r < 0.4f) { idle = I_WARM; return; }
    if (r < 0.45f) {
      if (h >= 6 && h < 7.5f) { idle = I_COFFEE; return; }
      if (h >= 10 && h < 10.5f) { idle = I_COFFEE; return; }
      if (h >= 11.5f && h < 13.5f) { if (r < 0.25f && anyTop()) { idle = I_PERCH; tT = 18; kiteD = -1; return; } idle = I_LUNCH; tT = 14; return; }
      if (h >= 13.5f && h < 16) { idle = r < 0.2f ? I_COFFEE : r < 0.4f ? I_PAPER : I_KICK; return; }
      if (h >= 16 && h < 18) { idle = I_SWEEP; return; }
      if (h >= 18 && h < 19.5f) { idle = I_WATER; return; }
      if (h >= 19.5f && h < 22.5f) { idle = I_GUITAR; tT = 10; return; }
    }
    r = rnd(0, 1);
    if (night()) { idle = r < 0.7f ? I_WANDER : r < 0.85f ? I_KICK : I_LOOK; return; }
    idle = r < 0.35f ? I_WANDER : r < 0.62f ? I_KICK : r < 0.84f ? I_BALL : r < 0.93f ? I_WAVE : I_LOOK;
    if (idle == I_KICK) { kicks = 0; tT = 16; }
    if (idle == I_BALL) { ballT = 0; ballHits = 0; tT = rnd(6, 9); }
  }
  void letter(int src) {
    if (m.sleeping || m.air || m.grabbed || (task != T_IDLE && task != T_NONE)) return;
    task = T_IDLE; idle = I_LETTER; tT = 5.5f; tX = 150; tPh = 0; letterSrc = src; m.sit = 0;
  }

  // ─── Tarefas ─────────────────────────────────────────────────────────────
  // Alcança um encaixe: anda até ele e, se for alto, pula. Chama act() no ponto mais alto.
  bool reach(float sx, float sy, float dt, bool& acted) {
    if (!m.air && !m.reached) { if (!walk(sx, dt)) return false; m.reached = true; tT = 0.18f; }
    if (m.reached && !m.air && tT > 0) { tT -= dt; m.crouch = 1; return false; }
    if (m.reached && !m.air && !acted) {
      float need = handY() - sy;
      if (need <= 4) { acted = true; return true; }
      m.vy = -sqrtf(2 * GRAV * (need + 4)); m.air = true; audio::sfx("jump"); m.crouch = 0; return false;
    }
    if (m.air && m.vy >= -20 && !acted) { acted = true; return true; }
    return false;
  }
  bool runTask(float dt) {
    m.handsUp = false; m.prop = -1; if (!(task == T_IDLE && idle == I_STARS)) m.lookUp = false; if (!(task == T_IDLE && idle == I_THROW)) { m.shy = false; m.throwArm = 0; }
    switch (task) {
      case T_TAKE: { if (!slots[tSlot] || want(tSlot)) return true; Slot s = slot(tSlot / 7, tSlot % 7); m.handsUp = true;
        if (reach(s.x, s.y, dt, acted)) { slots[tSlot] = false; m.carry = true; audio::sfx("pick"); acted = false; return true; } return false; }
      case T_PLACE: { if (slots[tSlot] || !want(tSlot)) return true; Slot s = slot(tSlot / 7, tSlot % 7); m.handsUp = true;
        if (reach(s.x, s.y, dt, acted)) { slots[tSlot] = true; m.carry = false; sparks(s.x, s.y, 8, P.pri); audio::sfx("place"); acted = false; return true; } return false; }
      case T_FETCH: { if (!walk(CR_X1 + 8, dt)) return false; m.face = -1; tT += dt; m.crouch = 1; if (tT > 0.35f) { m.carry = true; audio::sfx("pick"); return true; } return false; }
      case T_DROP: {
        if (!walk(CR_X1 + 26, dt)) return false; m.face = -1;
        if (nFly < 6) { Bar& b = flying[nFly++]; b = {}; b.sx = m.x; b.sy = m.y - 46; b.tx = CR_CX + rnd(-8, 8); b.ty = CR_TOP + 6; b.t = 0; b.a = 0; b.va = rnd(6, 10); }
        m.carry = false; audio::sfx("tap"); return true;
      }
      case T_SLEEP: {
        if (!bedtime()) { m.sleeping = false; return true; }
        if (!m.sleeping) { if (!walk(200, dt)) return false; m.sleeping = true; m.face = 1; }
        if (rnd(0, 1) < dt * 0.8f) part(1, m.x + 14, m.y - 14, rnd(4, 10), -14, 2.2f, P.sub, -2);
        return false;
      }
      case T_IDLE: return runIdle(dt);
      default: idleWait -= dt; return idleWait <= 0;
    }
  }
  bool sitAt(float x, float dt) { if (tPh == 0) { if (walk(x, dt)) tPh = 1; return false; } m.sit = dampf(m.sit, 1, 8, dt); return true; }
  bool runIdle(float dt) {
    tT -= dt;
    switch (idle) {
      case I_WANDER: if (walk(tX, dt)) { return true; } return false;
      case I_LOOK: m.moving = false; return tT <= 3;
      case I_WAVE: m.moving = false; m.face = 1; m.wave = 1; if (tT <= 4) { m.wave = 0; return true; } return false;
      case I_COFFEE: if (tPh == 0) { if (walk(tX, dt)) tPh = 1; return false; } m.prop = 0; if (rnd(0, 1) < dt * 2) part(0, m.x + m.face * 8, m.y - 40, rnd(-3, 3), -12, 1.2f, C(0xd8d8e0), -5); return tT <= 0;
      case I_LUNCH: if (!sitAt(CR_X1 + 14, dt)) return false; m.face = -1; m.prop = 1; if (rnd(0, 1) < dt * 0.6f) part(0, m.x - 4, m.y - 18, rnd(-10, 10), -10, 0.8f, C(0xffffff), 200); if (tT <= 0) { m.sit = 0; return true; } return false;
      case I_PAPER: if (!sitAt(tX, dt)) return false; m.prop = 2; if (tT <= 0) { m.sit = 0; return true; } return false;
      case I_SWEEP: walk(tX, dt); m.prop = 3; if (fabsf(m.x - tX) < 2) tX = rnd(64, 300); if (rnd(0, 1) < dt * 6) part(0, m.x + m.face * 10, GY - 1, rnd(-20, 20), rnd(-20, -5), 0.5f, C(0xc9b8a0), 0); return tT <= 0;
      case I_WATER: if (tPh == 0) { if (walk(CR_X1 + 6, dt)) tPh = 1; return false; } m.face = -1; m.prop = 4; if (rnd(0, 1) < dt * 12) part(4, CR_X1 - 6, CR_TOP - 14, rnd(6, 16), 0, 0.5f, C(0x8fd0ff), 300); plantH = min(18.0f, plantH + dt * 0.4f); return tT <= 0;
      case I_GUITAR: { if (!sitAt(tX, dt)) return false; m.prop = 5; static const float N[] = { 262, 330, 392, 440, 523 }; if (rnd(0, 1) < dt * 1.5f) { part(2, m.x + rnd(-6, 10), m.y - 40, rnd(-8, 8), -26, 1.4f, P.acc, -10); audio::tone(N[(int)rnd(0, 4.99f)], 0.35f, 0.15f); } if (tT <= 0) { m.sit = 0; return true; } return false; }
      case I_UMBRELLA: walk(tX, dt); m.prop = 6; if (fabsf(m.x - tX) < 2) tX = rnd(64, 300); return tT <= 0 || (wxKind() != "rain" && wxKind() != "storm");
      case I_ICECREAM: if (tPh == 0) { if (walk(tX, dt)) tPh = 1; return false; } m.prop = 7; if (rnd(0, 1) < dt * 2) part(4, m.x + rnd(-5, 5), m.y - 46, rnd(-10, 10), -20, 0.7f, C(0x8fd0ff)); return tT <= 0;
      case I_WARM: m.moving = false; m.prop = 8; if (rnd(0, 1) < dt * 1.5f) part(0, m.x + m.face * 7, m.y - 46, m.face * 10.0f, -6, 1.0f, C(0xdde4ee), -4); return tT <= 0;
      case I_LETTER: if (tPh == 0) { if (walk(tX, dt)) tPh = 1; return false; } m.face = 1; m.prop = 9; return tT <= 0;
      case I_KITE: {   // sobe num dígito aceso, senta no segmento de cima e solta pipa
        float ws = windS();
        if (tPh == 0) {   // escolhe o dígito (o de cima precisa estar aceso)
          kiteD = -1; for (int k = 0; k < 4; k++) { int d = (k + (int)rnd(0, 3.99f)) % 4; if (slots[d * 7]) { kiteD = d; break; } }
          tX = kiteD >= 0 ? DX[kiteD] + DW / 2 : rnd(80, 280); tPh = 1; kiteT = 0; return false; }
        if (tPh == 1) { if (!walk(tX, dt)) return false; if (kiteD < 0) { tPh = 3; return false; } tPh = 2; climbT = 0; audio::sfx("jump"); return false; }
        if (tPh == 2) { climbT += dt / 0.55f; float k = min(1.0f, climbT); m.y = GY + (TOP - 1 - GY) * k - sinf(k * 3.1416f) * 22; m.crouch = 0;
          if (k >= 1) { m.y = TOP - 1; tPh = 3; audio::sfx("tap"); } return false; }
        m.face = ws > 0 ? 1 : -1; m.prop = 10; kiteT += dt; if (m.y < GY - 1) m.sit = dampf(m.sit, 1, 8, dt);
        bool stop = W.wind < 4 || wxKind() == "rain" || wxKind() == "storm" || tT <= 0;
        if (stop) { m.prop = -1; m.sit = 0; if (m.y < GY - 1) { m.air = true; m.vy = -120; m.vx = 0; } emote("<3", 1); return true; }
        return false; }
      case I_PERCH: {   // sobe num dígito e fica lá em cima: almoça na hora do almoço, senão contempla a paisagem
        if (tPh == 0) { kiteD = -1; for (int k = 0; k < 4; k++) { int d = (k + (int)rnd(0, 3.99f)) % 4; if (slots[d * 7]) { kiteD = d; break; } }
          if (kiteD < 0) return true; tX = DX[kiteD] + DW / 2; tPh = 1; return false; }
        if (tPh == 1) { if (!walk(tX, dt)) return false; tPh = 2; climbT = 0; audio::sfx("jump"); return false; }
        if (tPh == 2) { climbT += dt / 0.55f; float k = min(1.0f, climbT); m.y = GY + (TOP - 1 - GY) * k - sinf(k * 3.1416f) * 22; m.crouch = 0;
          if (k >= 1) { m.y = TOP - 1; tPh = 3; audio::sfx("tap"); } return false; }
        float h = hourF(); bool lunch = h >= 11.5f && h < 13.5f;
        m.sit = dampf(m.sit, 1, 8, dt);
        if (lunch) { m.prop = 1; m.face = 1; if (rnd(0, 1) < dt * 0.6f) part(0, m.x + 4, m.y - 18, rnd(-10, 10), -10, 0.8f, C(0xffffff), 200); }
        else { float f = clampf((h - W.rise) / (W.set - W.rise), 0, 1); m.face = 20 + f * 280 > m.x ? 1 : -1; m.lookUp = true;   // olha para o sol
          if (rnd(0, 1) < dt * 0.08f) emote(rnd(0, 1) < 0.5f ? "~" : "<3", 1.4f); }
        bool lost = kiteD < 0 || !slots[kiteD * 7];
        if (tT <= 0 || lost || wxKind() == "rain" || wxKind() == "storm") { m.prop = -1; m.sit = 0; m.lookUp = false; m.air = true; m.vy = -120; m.vx = 0; return true; }
        return false; }
      case I_KICK: {
        if (kicks >= 3 || tT <= 0) return true;
        if (!pebRest) { m.moving = false; return false; }                 // olha a pedrinha rolar
        float side = pebX < 160 ? -1 : 1; if (pebX < 30) side = -1; if (pebX > 250) side = 1;  // chuta para o meio
        float sx = clampf(pebX + side * 9, 8, 300);
        if (!walk(sx, dt)) return false;
        m.face = -side; m.kick = 0.28f; pebRest = false; pebVx = -side * rnd(110, 190); pebVy = -rnd(110, 230); kicks++;
        audio::tone(300, 0.04f, 0.4f, 2); if (kicks == 3) emote(":D", 1.2f); return false; }
      case I_BALL: {   // embaixadinhas
        if (tPh == 0) { if (walk(tX, dt)) tPh = 1; ballT = 0; return false; }
        m.moving = false; m.prop = 11; float before = fmodf(ballT, 0.7f); ballT += dt;
        if (fmodf(ballT, 0.7f) < before) { ballHits++; audio::tone(ballHits % 2 ? 520 : 440, 0.04f, 0.35f); m.kick = 0.2f; }
        if (tT <= 0) { m.prop = -1; emote(ballHits > 6 ? ":D" : "!", 1.2f); return true; } return false; }
      case I_STARS: {
        if (!sitAt(tX, dt)) return false; m.lookUp = true; m.face = 1;
        if (rnd(0, 1) < dt * 0.12f) { part(5, rnd(60, 260), rnd(8, 40), rnd(120, 180), rnd(30, 60), 0.6f, 0xFFFF, 0); emote("!", 1.2f); }
        if (tT <= 0 || bedtime()) { m.sit = 0; m.lookUp = false; return true; } return false; }
      case I_THROW: {
        if (tPh == 0) { if (walk(tX, dt)) { tPh = 1; tT = 1.4f; } return false; }
        m.moving = false;
        if (tPh == 1) { m.face = 1; m.prop = 12; m.crouch = 0.6f; m.throwArm = clampf(1 - tT / 1.4f, 0, 1);  // pega a pedra e prepara
          if (tT <= 0.45f) { tPh = 2; m.prop = -1; m.throwArm = -1; thrT = 0; thrX0 = m.x + 8; thrY0 = m.y - 50; crackX = rnd(70, 250); crackY = rnd(30, 110); audio::tone(700, 0.08f, 0.3f, 2); } return false; }
        if (tPh == 2) { if (thrT >= 0) return false; tPh = 3; tT = 9; emote("...", 3); m.shy = true; return false; }  // espera o impacto
        if (tT <= 5.5f && m.emote[0] != ':') emote(":/", 2.5f);
        if (tT <= 0) { m.shy = false; m.throwArm = 0; return true; } return false; }
    }
    return true;
  }

  // ─── Toque ───────────────────────────────────────────────────────────────
  bool pointer(int type, float x, float y) {  // coordenadas da área de conteúdo
    if (type == 0) {
      if (fabsf(x - m.x) < 16 && y > m.y - 60 && y < m.y + 4 && !m.sleeping) {
        m.grabbed = true; m.air = false; m.carry = false; task = T_NONE; grabOffX = m.x - x; grabOffY = m.y - y; lastPx = x; lastPy = y; lastPt = millis();
        emote("!", 1); audio::sfx("oops"); return true;
      }
      return false;
    }
    if (!m.grabbed) return false;
    uint32_t now = millis(); float dt = (now - lastPt) / 1000.0f; if (dt < 0.001f) dt = 0.001f;
    if (type == 1) { m.vx = (x - lastPx) / dt * 0.5f + m.vx * 0.5f; m.vy = (y - lastPy) / dt * 0.5f + m.vy * 0.5f; m.x = clampf(x + grabOffX, 8, 312); m.y = min(GY, y + grabOffY); lastPx = x; lastPy = y; lastPt = now; m.ph += 0.3f; }
    if (type == 2) { m.grabbed = false; m.air = true; dropT = 1.5f; m.vx = clampf(m.vx, -500, 500); m.vy = clampf(m.vy, -600, 400); }
    return true;
  }
  void tap(float x, float y) {
    if (crackT > 2) { crackT = 2; audio::sfx("tap"); return; }   // toque limpa o vidro
    if (m.sleeping) { m.sleeping = false; task = T_NONE; emote("!", 1); audio::sfx("oops"); idleWait = 4; return; }
    if (fabsf(x - m.x) < 16 && y > m.y - 56) { task = T_IDLE; idle = I_WAVE; tT = 6; emote("<3", 1.2f); for (int i = 0; i < 4; i++) part(3, m.x + rnd(-8, 8), m.y - 50, rnd(-12, 12), rnd(-50, -30), 1.2f, C(0xff5c8a), -10); audio::sfx("yay"); return; }
    // Toque numa barra: ela cai
    for (int i = 0; i < 28; i++) {
      if (!slots[i]) continue; Slot s = slot(i / 7, i % 7);
      if (fabsf(x - s.x) < (s.vert ? 8 : 20) && fabsf(y - s.y) < (s.vert ? 20 : 8)) {
        slots[i] = false;
        if (nLoose < 8) { Bar& b = loose[nLoose++]; b = {}; b.x = s.x; b.y = s.y; b.a = s.vert ? 1.5708f : 0; b.vx = rnd(-40, 40); b.vy = -80; b.va = rnd(-6, 6); }
        audio::sfx("oops"); emote("?!", 1.4f); if (task == T_IDLE || task == T_NONE) task = T_NONE; idleWait = 0; return;
      }
    }
    if (y < 70) fireworks(1);
  }
  // Sopro no microfone: rajada de vento que empurra o bonequinho (lá em cima ele se segura)
  void onBlow() {
    float d = windS();
    for (int i = 0; i < 16; i++) part(0, rnd(0, 320), rnd(20, 170), d * rnd(160, 280), rnd(-20, 20), 0.9f, C(0xe8f0ff), 0);
    if (m.sleeping) { emote("z?", 1.2f); return; }
    if (m.grabbed) return;
    if (!m.air && m.y < GY - 1) { m.dizzy = 0.8f; emote("!!", 1.2f); audio::sfx("oops"); return; }
    m.air = true; m.vy = -180; m.vx = d * 170; emote("!!", 1.2f); audio::sfx("oops");
    if (task == T_IDLE) task = T_NONE;
  }
  int digitAt(float x) { for (int d = 0; d < 4; d++) if (x > DX[d] + 6 && x < DX[d] + DW - 6) return d; return -1; }
  bool anyTop() { for (int d = 0; d < 4; d++) if (slots[d * 7]) return true; return false; }
  void onClap(int n) { if (m.sleeping) return; if (n >= 2) { task = T_IDLE; idle = I_WAVE; tT = 6; } else if (!m.air) { m.vy = -300; m.air = true; emote("!", 1); } }

  // ─── Atualização ─────────────────────────────────────────────────────────
  void update(float dt) {
    digits();
    if (!built) { snap(); built = true; }
    if (NOW.tm_min != lastMin) {
      if (lastMin >= 0 && task == T_IDLE && idle != I_LETTER) { task = T_NONE; m.sit = 0; }
      if (lastMin >= 0 && m.sleeping && countDiff() > 0) { m.sleeping = false; task = T_NONE; }
      lastMin = NOW.tm_min;
      if (NOW.tm_min == 0 && fireHour != NOW.tm_hour) { fireHour = NOW.tm_hour; fireworks(5); }
    }
    // Barras soltas no chão: ele recolhe para a caixa
    for (int i = 0; i < nLoose; i++) {
      Bar& b = loose[i]; if (b.rest) continue;
      b.vy += GRAV * dt; b.x += b.vx * dt; b.y += b.vy * dt; b.a += b.va * dt;
      if (b.y > GY - 4) { b.y = GY - 4; b.vy *= -0.3f; b.vx *= 0.6f; b.va *= 0.5f; if (fabsf(b.vy) < 30) { b.rest = true; b.a = 0; } }
    }
    for (int i = 0; i < nFly; ) {
      Bar& b = flying[i]; b.t += dt / 0.55f; float k = min(1.0f, b.t);
      b.x = b.sx + (b.tx - b.sx) * k; b.y = b.sy + (b.ty - b.sy) * k - sinf(k * 3.1416f) * 40; b.a += b.va * dt;
      if (b.t >= 1) { flying[i] = flying[--nFly]; sparks(b.tx, b.ty, 5, P.pri); audio::sfx("click"); } else i++;
    }
    // Física do corpo
    if (m.grabbed) { m.moving = false; }
    else if (m.air) {
      float py = m.y;
      m.vy += GRAV * dt; m.y += m.vy * dt; m.x = clampf(m.x + m.vx * dt, 8, 312);
      if (dropT > 0 && m.vy > 0 && py <= TOP - 1 && m.y >= TOP - 1) {   // largado do alto em cima de um dígito: fica lá
        int d = digitAt(m.x);
        if (d >= 0 && slots[d * 7]) { m.y = TOP - 1; m.air = false; m.vx = 0; m.vy = 0; task = T_IDLE; idle = I_PERCH; tPh = 3; tT = rnd(10, 16); kiteD = d; emote(":)", 1.2f); audio::sfx("tap"); }
      }
      if (m.air && m.y >= GY) { float impact = m.vy; m.y = GY; m.air = false; m.vx = 0; m.vy = 0; if (impact > 520) { m.dizzy = 1.8f; emote("*", 1.8f); audio::sfx("oops"); task = T_NONE; } else audio::sfx("tap"); }
    }
    if (m.dizzy > 0) m.dizzy -= dt;
    if (dropT > 0) dropT -= dt;
    if (m.kick > 0) m.kick -= dt;
    if (!m.air && !m.grabbed && m.y < GY - 1 && !(task == T_IDLE && (idle == I_KITE || idle == I_PERCH))) { m.air = true; m.vy = 0; m.vx = 0; m.sit = 0; }
    if (forcePlay == 6) { onBlow(); forcePlay = -1; }
    if (forcePlay >= 0 && !m.sleeping && !m.air && !m.grabbed && (task == T_IDLE || task == T_NONE) && countDiff() == 0) {
      static const int MAP[] = { I_KITE, I_KICK, I_BALL, I_STARS, I_THROW, I_PERCH };
      task = T_IDLE; idle = MAP[forcePlay]; tPh = 0; tX = rnd(60, 200); m.sit = 0; kicks = 0; ballT = 0; ballHits = 0; kiteT = 0;
      tT = idle == I_THROW ? 12 : idle == I_BALL ? 8 : idle == I_PERCH ? 18 : 16; forcePlay = -1; kiteD = -1;
    }
    // Pedrinha
    if (!pebRest) {
      pebVy += GRAV * 0.8f * dt; pebX += pebVx * dt; pebY += pebVy * dt;
      if (pebX < 6) { pebX = 6; pebVx = fabsf(pebVx) * 0.6f; } if (pebX < CR_X1 + 6 && pebVx < 0) { pebVx = fabsf(pebVx) * 0.6f; } if (pebX > 312) { pebX = 312; pebVx = -fabsf(pebVx) * 0.6f; audio::tone(500, 0.03f, 0.3f, 2); }
      if (pebY > GY - 2) { pebY = GY - 2; if (pebVy > 60) audio::tone(240, 0.02f, 0.25f, 2); pebVy *= -0.38f; pebVx *= 0.7f; if (fabsf(pebVy) < 40) { pebVy = 0; pebVx *= 0.85f; } }
      if (pebY >= GY - 2 && fabsf(pebVx) < 8 && pebVy == 0) pebRest = true;
    }
    // Pedra voando na direção de quem olha: cresce e bate no vidro
    if (thrT >= 0) { thrT += dt / 0.55f; if (thrT >= 1) { thrT = -1; crack(crackX, crackY); lastThrow = millis() | 1; } }
    if (crackT > 0) crackT -= dt; if (whiteT > 0) whiteT -= dt;
    if (kiteT > 0 && m.prop == 10) { kiteX = clampf(m.x + windS() * (56 + min(24.0f, (float)W.wind)) + sinf(kiteT * 0.9f) * (4 + W.gust * 0.25f), 14, 306); kiteY = clampf(m.y - 66 - min(18.0f, W.wind * 0.6f) + sinf(kiteT * 1.7f) * (3 + W.gust * 0.2f), 8, 150); }
    m.crouch = dampf(m.crouch, 0, 10, dt); if (m.emoteT > 0) m.emoteT -= dt;
    if (!m.grabbed && !(m.air && task != T_TAKE && task != T_PLACE) && m.dizzy <= 0) {
      // Barra solta no chão vira tarefa: pega e leva para onde falta, ou para a caixa
      if (task == T_NONE || task == T_IDLE) {
        for (int i = 0; i < nLoose; i++) if (loose[i].rest && !m.carry && countDiff() > 0) {
          if (walk(loose[i].x, dt)) { m.carry = true; loose[i] = loose[--nLoose]; audio::sfx("pick"); task = T_NONE; }
          goto physicsDone;
        }
      }
      if (task == T_NONE || (task == T_IDLE && countDiff() > 0) || (task == T_SLEEP && countDiff() > 0)) { if (task == T_SLEEP) m.sleeping = false; if (task == T_IDLE) m.sit = 0; plan(); if (task == T_NONE) runTask(dt); }
      else if (runTask(dt)) { task = T_NONE; m.moving = false; if (!m.sleeping) idleWait = simAct >= 0 ? 0.3f : rnd(0.8f, 2.5f); }
    }
    physicsDone:
    if (m.air || m.grabbed) m.moving = false;
    // Partículas
    for (int i = 0; i < nParts; ) {
      Part& p = parts[i]; p.t += dt; p.vy += p.g * dt; p.x += p.vx * dt; p.y += p.vy * dt;
      if (p.t > p.life || p.y > GY + 2) parts[i] = parts[--nParts]; else i++;
    }
    // Clima
    String wx = wxKind();
    if (!dropsInit) { for (int i = 0; i < 60; i++) { drops[i][0] = rnd(0, 320); drops[i][1] = rnd(0, GY); } dropsInit = true; }
    float sp = wx == "snow" ? 30 : 260;
    if (wx == "rain" || wx == "storm" || wx == "snow") for (int i = 0; i < 60; i++) { drops[i][1] += sp * dt; drops[i][0] += (wx == "snow" ? sinf(drops[i][1] / 12 + i) * 10 : -20) * dt; if (drops[i][1] > GY) { drops[i][1] = rnd(-20, 0); drops[i][0] = rnd(0, 330); } }
    if (flash > 0) flash -= dt * 2.5f;
    for (int i = 0; i < 4; i++) { cloudX[i] += (4 + i * 2) * dt; if (cloudX[i] > 340) cloudX[i] = -40; }
  }

  // ─── Desenho ─────────────────────────────────────────────────────────────
  void bar(LGFX_Sprite& s, float x, float y, float a, uint16_t col, bool solid) {
    float c = cosf(a) * BL, n = sinf(a) * BL; y += OY;
    if (solid) {
      s.drawWideLine(x - c + 2, y - n + 3, x + c + 2, y + n + 3, BW / 2 + 1.5f, 0x0841);   // sombra: destaca do céu
      s.drawWideLine(x - c, y - n, x + c, y + n, BW / 2 + 2.2f, OUTL);
      s.drawWideLine(x - c, y - n, x + c, y + n, BW / 2 + 0.6f, col);
      s.drawWideLine(x - c * 0.8f, y - n - 2, x + c * 0.8f, y + n - 2, 1.1f, mix565(col, 0xFFFF, 0.7f));
    } else s.drawWideLine(x - c, y - n, x + c, y + n, BW / 2, col);
  }
  void limb(LGFX_Sprite& s, float ax, float ay, float bx, float by, float l1, float l2, int side, uint16_t col, float w, float* ex = nullptr, float* ey = nullptr) {
    float dx = bx - ax, dy = by - ay, d = sqrtf(dx * dx + dy * dy), mx = l1 + l2 - 0.01f;
    if (d > mx) { bx = ax + dx / d * mx; by = ay + dy / d * mx; d = mx; }
    float a = atan2f(by - ay, bx - ax), cs = clampf((l1 * l1 + d * d - l2 * l2) / (2 * l1 * (d > 0.01f ? d : 1)), -1, 1), b = acosf(cs) * side;
    float jx = ax + cosf(a + b) * l1, jy = ay + sinf(a + b) * l1;
    s.drawWideLine(ax, ay, jx, jy, w / 2 + 1.2f, OUTL); s.drawWideLine(jx, jy, bx, by, w / 2 + 1.2f, OUTL);
    s.drawWideLine(ax, ay, jx, jy, w / 2, col); s.drawWideLine(jx, jy, bx, by, w / 2, col);
    if (ex) { *ex = bx; *ey = by; }
  }
  void hat(LGFX_Sprite& s, float x, float y, int kind, int face) {
    switch (kind) {
      case H_HARD: s.fillArc(x, y - 1, 0, 9.5f, 180, 360, OUTL); s.fillArc(x, y - 1, 0, 8.3f, 180, 360, C(0xffc61e)); s.fillRoundRect(x - 11 + face * 1.5f, y - 2.5f, 22, 3.5f, 1, OUTL); s.fillRect(x - 10 + face * 1.5f, y - 2, 20, 2.2f, C(0xffc61e));
        s.fillRect(x - 1.2f, y - 9.5f, 2.4f, 7, C(0xe0a800)); s.drawLine(x - face * 5, y - 6, x - face * 3, y - 8, C(0xfff0a0)); break;
      case H_HELMET: s.drawCircle(x, y + 1, 9, C(0xe8f0ff)); s.drawCircle(x, y + 1, 8, C(0xb0c0d8)); break;
      case H_CHEF: s.fillRect(x - 5, y - 6, 10, 5, 0xFFFF); s.fillCircle(x - 4, y - 8, 4, 0xFFFF); s.fillCircle(x + 3, y - 9, 4.5f, 0xFFFF); break;
      case H_BANDANA: s.fillArc(x, y - 1, 0, 6.5f, 180, 360, C(0xd83a3a)); s.fillTriangle(x - face * 6, y - 2, x - face * 11, y - 4, x - face * 10, y + 1, C(0xd83a3a)); break;
      case H_NINJA: s.fillArc(x, y, 0, 6.5f, 180, 360, C(0x1c1c24)); s.fillRect(x - 7, y - 2, 14, 2, C(0xd83a3a)); s.drawLine(x - face * 6, y - 1, x - face * 12, y + 2, C(0xd83a3a)); break;
      case H_WIZARD: s.fillTriangle(x - 8, y - 1, x + 8, y - 1, x + face * 2, y - 18, C(0x4a3aa0)); s.fillCircle(x + 1, y - 8, 1.5f, C(0xffd23c)); break;
      case H_SANTA: s.fillTriangle(x - 7, y - 2, x + 7, y - 2, x - face * 8, y - 12, C(0xd02828)); s.fillRect(x - 8, y - 3, 16, 3, 0xFFFF); s.fillCircle(x - face * 8, y - 12, 2.5f, 0xFFFF); break;
      case H_STRAW: s.fillEllipse(x, y - 2, 11, 2.5f, C(0xf0c860)); s.fillArc(x, y - 3, 0, 5.5f, 180, 360, C(0xf0c860)); s.fillRect(x - 5, y - 4, 10, 1.5f, C(0xd83a3a)); break;
    }
  }
  void drawProp(LGFX_Sprite& s, float hx, float hy, float hdx, float hdy) {
    switch (m.prop) {
      case 0: s.fillRoundRect(hx - 3, hy - 5, 7, 7, 2, 0xFFFF); s.drawRect(hx - 3, hy - 5, 7, 7, OUTL); s.fillRect(hx - 2, hy - 4, 5, 2, C(0x6b3a1a)); break;                 // caneca
      case 1: s.fillRoundRect(hx - 7, hy - 3, 14, 6, 2, C(0xb8c0cc)); s.fillRect(hx - 6, hy - 2, 5, 3, 0xFFFF); s.fillRect(hx - 1, hy - 2, 3, 3, C(0x6b3a1a)); s.fillRect(hx + 2, hy - 2, 4, 3, C(0x4ac86a)); break; // marmita
      case 2: s.fillRect(hdx + m.face * 5 - 9, hdy - 4, 18, 13, C(0xf4f2ea)); for (int k = 0; k < 4; k++) s.fillRect(hdx + m.face * 5 - 7, hdy - 2 + k * 3, k ? 10 : 14, 1, C(0x9a9a9a)); break; // jornal
      case 3: s.drawWideLine(hx, hy - 6, hx + m.face * 8, GY + OY - 2, 1, C(0x8a5a32)); s.fillTriangle(hx + m.face * 8 - 5, GY + OY, hx + m.face * 8 + 5, GY + OY, hx + m.face * 8, GY + OY - 6, C(0xd8b060)); break; // vassoura
      case 4: s.fillRoundRect(hx - 2, hy - 5, 9, 7, 2, C(0x4ac86a)); s.drawLine(hx + 6, hy - 4, hx + 11, hy - 8, C(0x4ac86a)); break;  // regador
      case 5: s.fillEllipse(m.x + m.face * 2, m.y - 17 + OY, 6, 4.5f, C(0xb8652a)); s.drawWideLine(m.x + m.face * 6, m.y - 18 + OY, m.x + m.face * 18, m.y - 24 + OY, 1, C(0x6b3a1a)); break; // violão
      case 6: s.drawLine(hx, hy, hx, hy - 22, C(0x444444)); s.fillArc(hx, hy - 22, 0, 16, 180, 360, P.acc); break;   // guarda-chuva
      case 7: s.fillTriangle(hx - 3, hy - 3, hx + 3, hy - 3, hx, hy + 5, C(0xd8a060)); s.fillCircle(hx, hy - 5, 3.5f, C(0xff9ad0)); break; // sorvete
      case 8: s.fillRect(hdx - 6, hdy + 5, 12, 3, P.acc); s.fillRect(hdx + m.face * 3, hdy + 6, 3, 8, P.acc); break; // cachecol
      case 9: { static const uint32_t SC[] = { 0xb58cff, 0x4f8cff, 0x25d366, 0xffb020, 0xe8508a, 0xff5a5a, 0x7b83eb, 0x1ed760 }; static const char* SG[] = { "!", "@", "W", "A", "M", "!", "T", "S" };
        float bob = sinf(millis() / 160.0f) * 1.2f, x = hdx, y = hdy - 22 + bob;
        s.drawWideLine(x, y + 7, x, hdy - 4, 0.8f, C(0x8a5a32)); s.fillRoundRect(x - 12, y - 8, 24, 16, 3, C(SC[letterSrc % 8])); s.drawRoundRect(x - 12, y - 8, 24, 16, 3, OUTL);
        s.setFont(&fonts::Font2); s.setTextDatum(middle_center); s.setTextColor(0xFFFF); s.drawString(SG[letterSrc % 8], x, y + 1); break; }
      case 10: {   // pipa: linha curvada, losango colorido e rabiola que balança
        float kx = kiteX, ky = kiteY + OY, t = kiteT;
        float mx = (hx + kx) / 2 - windS() * 10, my = (hy + ky) / 2 + 18;
        float px = hx, py = hy;
        for (int k = 1; k <= 8; k++) { float u = k / 8.0f, a = (1 - u) * (1 - u), b = 2 * u * (1 - u), c = u * u;
          float qx = a * hx + b * mx + c * kx, qy = a * hy + b * my + c * ky; s.drawLine(px, py, qx, qy, C(0xe8e8f0)); px = qx; py = qy; }
        float tilt = sinf(t * 1.3f) * 0.25f, ca = cosf(tilt), sa = sinf(tilt);
        auto P2 = [&](float x, float y, float& ox, float& oy) { ox = kx + x * ca - y * sa; oy = ky + x * sa + y * ca; };
        float tx, ty, rx, ry, bx, by, lx, ly, cx0, cy0; P2(0, -13, tx, ty); P2(10, -2, rx, ry); P2(0, 15, bx, by); P2(-10, -2, lx, ly); P2(0, -2, cx0, cy0);
        s.fillTriangle(tx, ty, rx, ry, cx0, cy0, C(0xff3c5a)); s.fillTriangle(tx, ty, lx, ly, cx0, cy0, C(0xffd23c));
        s.fillTriangle(bx, by, rx, ry, cx0, cy0, C(0x2a8cff)); s.fillTriangle(bx, by, lx, ly, cx0, cy0, C(0x25c86a));
        s.drawLine(tx, ty, bx, by, OUTL); s.drawLine(lx, ly, rx, ry, OUTL);
        s.drawLine(tx, ty, rx, ry, OUTL); s.drawLine(rx, ry, bx, by, OUTL); s.drawLine(bx, by, lx, ly, OUTL); s.drawLine(lx, ly, tx, ty, OUTL);
        float qx = bx, qy = by; static const uint32_t TC[] = { 0xff3c5a, 0xffd23c, 0x2a8cff, 0x25c86a, 0xff7a1a };
        for (int k = 1; k <= 5; k++) { float nx = bx - windS() * k * 6, ny = by + k * 5 + sinf(t * 4 + k * 0.9f) * (2 + W.gust * 0.15f);
          s.drawLine(qx, qy, nx, ny, C(0xe8e8f0)); s.fillTriangle(nx - 3, ny - 2, nx - 3, ny + 2, nx, ny, C(TC[k - 1])); s.fillTriangle(nx + 3, ny - 2, nx + 3, ny + 2, nx, ny, C(TC[k - 1])); qx = nx; qy = ny; }
        break; }
      case 11: {   // bola de embaixadinha
        float ph = fmodf(ballT, 0.7f) / 0.7f, by = m.y + OY - 14 - sinf(ph * 3.1416f) * 34, bx = m.x + m.face * 7;
        s.fillCircle(bx, by, 5, OUTL); s.fillCircle(bx, by, 4, 0xFFFF); s.fillCircle(bx - 1, by - 1, 1.6f, OUTL); s.drawPixel(bx + 2, by + 1, OUTL); break; }
      case 12: s.fillCircle(hx, hy - 1, 3, OUTL); s.fillCircle(hx, hy - 1, 2.2f, C(0x8a8a92)); break;   // pedra na mão
    }
  }
  void drawMan(LGFX_Sprite& s) {
    const Outfit& o = OUTFITS[outfitNow()];
    uint16_t SKIN = C(0xffd9b8), SHIRT = C(o.shirt), PANTS = o.pants ? C(o.pants) : P.acc;
    float X = m.x, Y = m.y + OY;
    s.fillEllipse(X, (m.air || m.grabbed ? GY : m.y) + OY + 1, 10, 2.5f, mix565(P.bgBot, 0x0000, 0.5f));
    if (m.sleeping) {
      // Colchão, cobertor e touca
      s.fillRoundRect(X - 22, Y - 5, 44, 6, 2, C(0xe8e8f0)); s.fillRoundRect(X + 10, Y - 9, 12, 5, 2, 0xFFFF);
      s.fillCircle(X + 14, Y - 11, 6, OUTL); s.fillCircle(X + 14, Y - 11, 5, SKIN); s.drawLine(X + 12, Y - 12, X + 15, Y - 12, OUTL);
      s.fillTriangle(X + 10, Y - 15, X + 19, Y - 14, X + 22, Y - 22, C(0x6a8cd8)); s.fillCircle(X + 22, Y - 22, 2, 0xFFFF);
      float br = sinf(millis() / 700.0f) * 0.8f;
      s.fillRoundRect(X - 20, Y - 11 - br, 30, 8, 4, P.acc); s.drawRoundRect(X - 20, Y - 11 - br, 30, 8, 4, OUTL);
      return;
    }
    float sit = m.sit, crouch = max(m.crouch, sit * 0.6f);
    bool worker = o.hat == H_HARD;
    uint16_t SLEEVE = worker ? C(0xf4f4f8) : SHIRT;
    float hipY = Y - 18 + crouch * 8 + sit * 5;
    float lean = m.dizzy > 0 ? sinf(millis() / 90.0f) * 0.25f : 0;
    float shX = X + lean * 14, shY = hipY - 16 + (m.moving ? -fabsf(sinf(m.ph)) * 1.5f : 0);
    float hdX = shX, hdY = shY - 11;
    if (W.temp <= 14 && !m.air) shX += sinf(millis() / 40.0f) * 0.5f;
    // Pernas com botas
    for (int i = 0; i < 2; i++) {
      float fx, fy;
      if (m.grabbed || m.air) { fx = X + sinf(m.ph + i * 3.14f) * 6; fy = hipY + 15; }
      else if (m.kick > 0 && i == 0) { fx = X + m.face * 12; fy = hipY + 9; }
      else if (sit > 0.5f) { fx = X + m.face * (10 + i * 4); fy = Y; }
      else if (m.moving) { float p = m.ph + i * 3.14159f; fx = X + sinf(p) * 7; fy = Y - max(0.0f, cosf(p)) * 4; }
      else { fx = X + (i ? 3.5f : -3.5f); fy = Y; }
      float ex, ey; limb(s, X + (i ? 2 : -2), hipY, fx, fy, 9.5f, 9.5f, m.face, PANTS, 5.2f, &ex, &ey);
      s.fillEllipse(ex + m.face * 2, ey - 1.5f, 5, 3, OUTL); s.fillEllipse(ex + m.face * 2, ey - 2, 3.8f, 1.8f, worker ? C(0x6b4320) : C(0x2a2a35));
    }
    // Mãos
    float h0x, h0y, h1x, h1y; float sw = m.moving ? sinf(m.ph) * 7 : 0;
    h0x = shX - 5 - sw * m.face; h0y = shY + 15; h1x = shX + 5 + sw * m.face; h1y = shY + 15;
    if (m.carry || m.handsUp) { h0x = hdX - 7; h0y = hdY - 10; h1x = hdX + 7; h1y = hdY - 10; }
    if (m.wave > 0) { h1x = shX + m.face * 10 + sinf(millis() / 50.0f) * 3; h1y = shY - 12; }
    if (m.grabbed) { float w = sinf(millis() / 80.0f) * 3; h0x = shX - 12; h0y = shY - 7 + w; h1x = shX + 12; h1y = shY - 7 - w; }
    if (m.prop == 0 || m.prop == 4 || m.prop == 7) { h1x = shX + m.face * 8; h1y = shY + 7; }
    if (m.prop == 1) { h0x = X - 9; h0y = Y - 19; h1x = X - 2; h1y = Y - 21; }
    if (m.prop == 2) { h0x = hdX + m.face * 5 - 9; h0y = hdY + 6; h1x = hdX + m.face * 5 + 9; h1y = hdY + 6; }
    if (m.prop == 3) { h0x = shX + m.face * 5; h0y = shY + 7; h1x = shX + m.face * 7; h1y = shY + 14; }
    if (m.prop == 5) { h0x = X + m.face * 9; h0y = Y - 22; h1x = X + m.face * 2; h1y = Y - 18 + sinf(millis() / 60.0f) * 2; }
    if (m.prop == 6) { h0x = shX + m.face * 7; h0y = shY - 2; h1x = shX + m.face * 8; h1y = shY; }
    if (m.prop == 8) { h0x = hdX - 3; h0y = hdY + 11; h1x = hdX + 3; h1y = hdY + 11; }
    if (m.prop == 9) { h0x = hdX - 3; h0y = hdY - 7; h1x = hdX + 3; h1y = hdY - 9; }
    if (m.prop == 10) { h0x = shX + m.face * 6; h0y = shY + 3; h1x = shX + m.face * 10; h1y = shY - 7 + sinf(kiteT * 1.7f) * 1.5f; }
    if (m.prop == 11) { h0x = shX - 11; h0y = shY + 5; h1x = shX + 11; h1y = shY + 5; }
    if (m.throwArm > 0) { h1x = shX - m.face * (5 + 8 * m.throwArm); h1y = shY - 2 - 8 * m.throwArm; }
    else if (m.throwArm < 0) { h1x = shX + m.face * 13; h1y = shY - 3; }
    if (m.shy) { h1x = hdX + m.face * 1; h1y = hdY - 9; }
    // Tronco: camiseta, colete laranja com faixas refletivas e calça
    s.drawWideLine(X, hipY, shX, shY + 1, 6.4f, OUTL);
    s.drawWideLine(X, hipY, shX, shY + 1, 5.2f, SHIRT);
    if (worker) {
      s.fillTriangle(shX - 3, shY - 1.5f, shX + 3, shY - 1.5f, shX, shY + 4, SLEEVE);   // gola da camiseta
      for (int k = 0; k < 2; k++) { float yy = shY + 6 + k * 5, xx = shX + (X - shX) * (6 + k * 5) / 16.0f; s.drawWideLine(xx - 5, yy, xx + 5, yy, 0.9f, C(0xe6eef4)); }
    }
    if (o.stripes) for (int k = 1; k < 3; k++) s.drawLine(shX - 4, shY + k * 4, shX + 4, shY + k * 4, C(0xd83a3a));
    s.drawWideLine(X, hipY, X + (shX - X) * 0.3f, hipY + (shY - hipY) * 0.3f, 5.2f, PANTS);
    s.drawWideLine(X - 5, hipY - 4.5f, X + 5, hipY - 4.5f, 0.9f, C(0x3a2412));   // cinto
    // Braços
    if (m.prop >= 0 && m.prop != 9) drawProp(s, h1x, h1y, hdX, hdY);
    limb(s, shX - 3, shY + 1, h0x, h0y, 8.5f, 8.5f, -m.face, SLEEVE, 4, nullptr, nullptr);
    limb(s, shX + 3, shY + 1, h1x, h1y, 8.5f, 8.5f, -m.face, SLEEVE, 4, nullptr, nullptr);
    s.fillCircle(h0x, h0y, 3, OUTL); s.fillCircle(h1x, h1y, 3, OUTL); s.fillCircle(h0x, h0y, 2.2f, SKIN); s.fillCircle(h1x, h1y, 2.2f, SKIN);
    if (m.carry) bar(s, (h0x + h1x) / 2, (h0y + h1y) / 2 - 1 - OY, 0, P.pri, true);
    // Cabeça com nariz, olho, sorriso e bochecha
    s.fillCircle(hdX + m.face * 7.5f, hdY + 0.5f, 2.6f, OUTL);
    s.fillCircle(hdX, hdY, 8.5f, OUTL); s.fillCircle(hdX, hdY, 7.2f, o.hat == H_NINJA ? C(0x1c1c24) : SKIN);
    s.fillCircle(hdX + m.face * 7.3f, hdY + 0.5f, 1.7f, SKIN);
    if (o.hat == H_NINJA) s.fillRect(hdX - 5, hdY - 3, 11, 4, SKIN);
    else if (m.face > 0) s.fillArc(hdX - 1, hdY - 1, 5.5f, 7.2f, 150, 270, C(0x5a3a1a));   // cabelo atrás
    else { s.fillArc(hdX + 1, hdY - 1, 5.5f, 7.2f, 270, 360, C(0x5a3a1a)); s.fillArc(hdX + 1, hdY - 1, 5.5f, 7.2f, 0, 30, C(0x5a3a1a)); }
    m.blink -= 0.03f; if (m.blink < -3) m.blink = rnd(0, 3);
    float ex = hdX + m.face * 3.2f, ey = hdY - 1.5f;
    if (m.blink > 0.2f || m.blink < 0) { s.fillEllipse(ex, ey, 1.9f, 2.4f, 0xFFFF); s.fillCircle(ex + m.face * 0.6f, ey + (m.lookUp ? -1.2f : 0.3f), 1.2f, OUTL); }
    else s.drawLine(ex - 1.5f, ey, ex + 1.5f, ey, OUTL);
    if (o.hat != H_NINJA) {
      if (m.shy || m.dizzy > 0) s.drawLine(hdX + m.face * 2, hdY + 4, hdX + m.face * 5, hdY + 3.5f, OUTL);
      else s.fillArc(hdX + m.face * 3, hdY + 2.5f, 1.6f, 2.6f, 20, 160, OUTL);
      s.fillCircle(hdX + m.face * 0.5f, hdY + 2.8f, 1.5f, m.shy ? C(0xff6a6a) : C(0xffa8a0));
    }
    if (o.beard) s.fillEllipse(hdX + m.face, hdY + 5, 6, 4, 0xFFFF);
    hat(s, hdX, hdY - 4, o.hat, m.face);
    if (m.prop == 9) drawProp(s, h1x, h1y, hdX, hdY);
    if (m.emoteT > 0 && m.emote[0]) {
      s.fillRoundRect(hdX + 4, hdY - 32, 24, 15, 5, 0xFFFF); s.fillTriangle(hdX + 6, hdY - 18, hdX + 11, hdY - 18, hdX + 4, hdY - 12, 0xFFFF);
      s.setFont(&fonts::Font2); s.setTextDatum(middle_center); s.setTextColor(OUTL); s.drawString(m.emote, hdX + 16, hdY - 25);
    }
  }
  void drawSky(LGFX_Sprite& s) {
    bool nt = night(); String wx = wxKind();
    uint16_t top = nt ? P.bgTop : mix565(P.bgTop, C(0x24406e), 0.55f), bot = nt ? P.bgBot : mix565(P.bgBot, C(0x2b4a7a), 0.45f);
    if (wx == "rain" || wx == "storm") { top = mix565(top, 0x0000, 0.35f); bot = mix565(bot, 0x0000, 0.35f); }
    vgrad(s, 0, OY, 320, (int)GY, top, bot);
    if (nt) for (int i = 0; i < 40; i++) { uint32_t h = i * 2654435761u; float x = h % 320, y = (h >> 9) % 70; if (((millis() / 400) + i) % 7) s.drawPixel(x, y + OY, mix565(0xFFFF, top, 0.3f)); }
    // Sol ou lua no arco do céu
    float h = hourF(), f;
    if (!nt) f = (h - W.rise) / (W.set - W.rise); else { float len = 24 - (W.set - W.rise); f = fmodf(h - W.set + 24, 24) / len; }
    f = clampf(f, 0, 1); float x = 20 + f * 280, y = 62 - sinf(f * 3.1416f) * 48 + OY;
    if (!nt) { s.fillCircle(x, y, 16, mix565(top, C(0xffd860), 0.25f)); s.fillCircle(x, y, 9, C(0xffd860)); }
    else { s.fillCircle(x, y, 8, C(0xeef2ff)); s.fillCircle(x + 4, y - 2, 7, top); }
    int nc = wx == "clear" ? 2 : 4; uint16_t cc = wx == "storm" ? C(0x5a6070) : mix565(top, C(0xc8d0e0), wx == "clear" ? 0.3f : 0.6f);
    for (int i = 0; i < nc; i++) { float cx = cloudX[i], cy = 18 + i * 9 + OY; s.fillCircle(cx, cy, 10, cc); s.fillCircle(cx + 10, cy - 5, 12, cc); s.fillCircle(cx + 22, cy, 9, cc); s.fillCircle(cx + 12, cy + 3, 10, cc); }
  }
  void draw(LGFX_Sprite& s) {   // o céu e o clima vêm de scene.h; aqui só o chão, simples
    // Encaixes
    for (int i = 0; i < 28; i++) {
      int d = i / 7; if (target[d] < 0 && !slots[i]) continue; Slot sl = slot(d, i % 7);
      bar(s, sl.x, sl.y, sl.vert ? 1.5708f : 0, slots[i] ? P.pri : C(0x1e2a42), slots[i]);
    }
    uint16_t colc = (millis() % 1000) < 500 ? P.pri : mix565(P.pri, P.bgTop, 0.65f);
    s.fillCircle(COLX + 2, TOP + 28 + OY, 4.5f, colc); s.fillCircle(COLX + 2, TOP + 62 + OY, 4.5f, colc);
    // Caixa e planta
    s.fillRect(CR_X0, CR_TOP + OY, CR_X1 - CR_X0, GY - CR_TOP, C(0x8a5a32)); s.drawRect(CR_X0, CR_TOP + OY, CR_X1 - CR_X0, GY - CR_TOP, C(0x3a2412));
    s.drawLine(CR_X0, CR_TOP + OY, CR_X1, GY + OY, C(0x5a3a1a)); s.drawLine(CR_X0, CR_TOP + 8 + OY, CR_X1, CR_TOP + 8 + OY, C(0x5a3a1a));
    for (int k = 0; k < 3; k++) s.drawWideLine(CR_X0 + 8 + k * 9, CR_TOP - 2 + OY, CR_X0 + 10 + k * 9, CR_TOP - 8 + OY, 2.5f, P.pri);
    s.fillRect(CR_X1 - 12, CR_TOP - 6 + OY, 8, 6, C(0xc8643a)); s.drawLine(CR_X1 - 8, CR_TOP - 6 + OY, CR_X1 - 8, CR_TOP - 6 - plantH + OY, C(0x4ac86a));
    s.fillEllipse(CR_X1 - 11, CR_TOP - 4 - plantH * 0.6f + OY, 3, 1.5f, C(0x4ac86a)); s.fillEllipse(CR_X1 - 5, CR_TOP - 5 - plantH * 0.8f + OY, 3, 1.5f, C(0x4ac86a));
    if (plantH > 12) s.fillCircle(CR_X1 - 8, CR_TOP - 7 - plantH + OY, 2.5f, C(0xff7ab0));
    for (int i = 0; i < nLoose; i++) bar(s, loose[i].x, loose[i].y, loose[i].a, P.pri, true);
    for (int i = 0; i < nFly; i++) bar(s, flying[i].x, flying[i].y, flying[i].a, P.pri, true);
    // Pedrinha no chão
    s.fillEllipse(pebX, pebY + OY + 0.5f, 3.6f, 2.6f, OUTL); s.fillEllipse(pebX, pebY + OY, 2.8f, 2, C(0x9a9aa4)); s.drawPixel(pebX - 1, pebY + OY - 1, C(0xd0d0d8));
    drawMan(s);
    // Partículas
    for (int i = 0; i < nParts; i++) {
      Part& p = parts[i]; float y = p.y + OY;
      switch (p.k) {
        case 1: s.setFont(&fonts::Font2); s.setTextDatum(middle_center); s.setTextColor(p.col); s.drawString("z", p.x, y); break;
        case 2: s.fillCircle(p.x, y + 3, 2, p.col); s.drawLine(p.x + 2, y + 3, p.x + 2, y - 4, p.col); break;
        case 3: s.fillCircle(p.x - 1.5f, y, 2, p.col); s.fillCircle(p.x + 1.5f, y, 2, p.col); s.fillTriangle(p.x - 3.5f, y + 0.5f, p.x + 3.5f, y + 0.5f, p.x, y + 4.5f, p.col); break;
        case 4: s.fillCircle(p.x, y, 1.3f, p.col); break;
        case 5: s.drawLine(p.x, y, p.x - p.vx * 0.08f, y - p.vy * 0.08f, mix565(p.col, 0x0000, 0.4f)); s.fillCircle(p.x, y, 1, p.col); break;
        default: s.fillRect(p.x, y, 2, 2, p.col);
      }
    }
    String wx = wxKind();
    // Faixa da data e clima
    String dia = String(DIAS[NOW.tm_wday]) + " " + pad2(NOW.tm_mday) + " " + MESES[NOW.tm_mon];
    txt(s, dia, 10, GY + 22 + OY, 0xFFFF, 1);
    String w = wx == "rain" ? "chuva" : wx == "snow" ? "neve" : wx == "storm" ? "tempestade" : wx == "cloud" ? "nublado" : night() ? "ceu limpo" : "ensolarado";
    txt(s, w + "  " + String(W.temp) + "o", 310, GY + 22 + OY, 0xFFFF, 1, top_right);
    if (S.msg.length()) {
      int wpx = S.msg.length() * 9 + 60; int off = (millis() / 30) % (wpx + 320);
      s.setClipRect(0, GY + 38 + OY, 320, 12); txt(s, S.msg, 320 - off, GY + 38 + OY, P.acc, 0); s.clearClipRect();
    }
  }
  // Por cima de tudo: a pedra vindo na direção da tela e o vidro "rachado"
  void drawOver(LGFX_Sprite& s) {
    if (thrT >= 0) {
      float k = thrT, x = thrX0 + (crackX - thrX0) * k, y = thrY0 + (crackY - thrY0) * k - sinf(k * 3.1416f) * 30 + OY, r = 2.5f + 15 * k * k;
      s.fillCircle(x + r * 0.15f, y + r * 0.2f, r + 1, OUTL); s.fillCircle(x, y, r, C(0x8a8a92)); s.fillCircle(x - r * 0.3f, y - r * 0.3f, r * 0.35f, C(0xc8c8d0));
    }
    if (whiteT > 0) { s.fillRect(0, OY, 320, 216, 0xFFFF); return; }
    if (crackT <= 0) return;
    uint32_t sd = crackSeed; auto r = [&sd]() { sd = sd * 1103515245 + 12345; return ((sd >> 16) & 1023) / 1023.0f; };
    float cx = crackX, cy = crackY + OY;
    int n = 9 + (int)(r() * 4);
    float vis = crackT > 2 ? 1 : crackT / 2;            // nos últimos 2 s o vidro "se refaz"
    float ringX[13][2], ringY[13][2];
    for (int i = 0; i < n; i++) {
      float a = i * 6.2832f / n + (r() - 0.5f) * 0.5f, L = (45 + r() * 90) * vis, x = cx, y = cy;
      int segs = 4 + (int)(r() * 3);
      for (int k = 1; k <= segs; k++) {
        float d = L * k / segs, aj = a + (r() - 0.5f) * 0.45f, nx = cx + cosf(aj) * d, ny = cy + sinf(aj) * d;
        s.drawLine(x + 1, y + 1, nx + 1, ny + 1, 0x0000); s.drawLine(x, y, nx, ny, 0xFFFF);
        if (k == 1) { ringX[i][0] = nx; ringY[i][0] = ny; } if (k == 2) { ringX[i][1] = nx; ringY[i][1] = ny; }
        if (k == 2 && r() < 0.5f) { float ba = aj + (r() < 0.5f ? 0.6f : -0.6f), bl = L * 0.25f; float bx = nx + cosf(ba) * bl, by = ny + sinf(ba) * bl; s.drawLine(nx + 1, ny + 1, bx + 1, by + 1, 0x0000); s.drawLine(nx, ny, bx, by, C(0xdde6f0)); }
        x = nx; y = ny;
      }
    }
    for (int j = 0; j < 2; j++) for (int i = 0; i < n; i++) { int q = (i + 1) % n; s.drawLine(ringX[i][j], ringY[i][j], ringX[q][j], ringY[q][j], j ? C(0xc0ccd8) : 0xFFFF); }
    s.fillCircle(cx, cy, 4, C(0xe8eef6)); s.drawCircle(cx, cy, 5, 0x0000); s.drawCircle(cx, cy, 6, 0xFFFF);
  }
};

}  // namespace bld
