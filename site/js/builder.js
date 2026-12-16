// builder.js — o mostrador "Construtor".
// Os dígitos são barras soltas, todas do mesmo tamanho. A cada minuto um operário tira as barras
// que precisam sair, leva até onde falta barra, busca peças na caixa e joga as sobras de volta.
// Ideia original: face "Builder" do Sulphon OS v13 (MIT). Esta é uma reescrita em JavaScript,
// redesenhada para a tela 320x240 da ES3C28P, com toque direto, microfone e alto-falante.

import { SEG_MASK, TAU, clamp, lerp, rnd, irnd, pick, damp, alpha, mix, text, roundRect, DIAS, MESES, pad2 } from './util.js';
import { audio } from './audio.js';
import * as life from './life.js';

// ─── Geometria (coordenadas da área de conteúdo: 320 x 216) ──────────────────
export const CW = 320, CH = 216;
const GY = 168;                 // linha do chão
const DW = 50, DH = 90;         // caixa de cada dígito
const TOP = GY - DH;
const BL = 14, BW = 9;          // meia-largura da barra e espessura
const DX = [8, 66, 146, 204];   // x de cada dígito
const COLX = 131;               // dois-pontos
const CRATE = { x0: 266, x1: 310, top: GY - 26, cx: 288 };
const G = 1100;                 // gravidade (px/s²)
const V = Math.PI / 2;

function slot(d, s) {
  const x0 = DX[d], cx = x0 + DW / 2, L = x0 + 4.5, R = x0 + DW - 4.5;
  switch (s) {
    case 0: return { x: cx, y: TOP + 4.5, a: 0 };
    case 1: return { x: R, y: TOP + 24.5, a: V };
    case 2: return { x: R, y: TOP + 65.5, a: V };
    case 3: return { x: cx, y: TOP + DH - 4.5, a: 0 };
    case 4: return { x: L, y: TOP + 65.5, a: V };
    case 5: return { x: L, y: TOP + 24.5, a: V };
    default: return { x: cx, y: TOP + 45, a: 0 };
  }
}

// IK de dois ossos: dado ombro A e mão B, acha o cotovelo.
function ik(ax, ay, bx, by, l1, l2, side) {
  let dx = bx - ax, dy = by - ay, d = Math.hypot(dx, dy);
  const max = l1 + l2 - 0.01;
  if (d > max) { bx = ax + (dx / d) * max; by = ay + (dy / d) * max; dx = bx - ax; dy = by - ay; d = max; }
  const a = Math.atan2(dy, dx);
  const cos = clamp((l1 * l1 + d * d - l2 * l2) / (2 * l1 * d || 1), -1, 1);
  const b = Math.acos(cos) * side;
  return { jx: ax + Math.cos(a + b) * l1, jy: ay + Math.sin(a + b) * l1, ex: bx, ey: by };
}

export class Builder {
  constructor(os) {
    this.os = os;
    this.slots = new Array(28).fill(false);
    this.target = [0, 0, 0, 0];
    this.loose = [];       // barras soltas no chão / voando com física
    this.flying = [];      // barras arremessadas para a caixa
    this.parts = [];       // partículas (faíscas, poeira, Z, respingos, confete, corações)
    this.drops = [];       // chuva e neve
    this.snow = new Float32Array(CW);  // neve acumulada por coluna
    this.rockets = [];
    this.birds = [{ st: 'away', t: rnd(4, 10) }, { st: 'away', t: rnd(10, 20) }];
    this.clouds = Array.from({ length: 4 }, (_, i) => ({ x: rnd(0, CW), y: rnd(12, 46), s: rnd(0.7, 1.3), v: rnd(4, 9) }));
    this.stars = Array.from({ length: 40 }, () => ({ x: rnd(0, CW), y: rnd(2, 70), p: rnd(0, TAU) }));
    this.weather = 'auto';
    this.realWeather = 'clear';
    this.flash = 0;
    this.wind = 0;
    this.windTarget = 0;
    this.hat = null;      // chapéu voando (quando o vento é forte)
    this.kite = null;
    this.danceT = 0;
    this.lastMin = -1;
    this.fireHour = -1;
    this.forceNight = null;
    this.built = false;
    this.m = {
      x: 236, y: GY, vx: 0, vy: 0, air: false, face: -1, ph: 0, moving: false, run: false,
      carry: null, hands: null, crouch: 0, lean: 0, emote: null, emoteT: 0, blink: 0, sleeping: false,
      grabbed: false, dizzy: 0, umb: false, hatOn: true, ears: 0, sit: 0, wave: 0, look: 0,
    };
    life.initWorld(this);
    this.task = null;
    this.idleT = 2;
    this.grabOff = { x: 0, y: 0 };
    this.lastPtr = null;
  }

  // ─── Tempo e alvo ─────────────────────────────────────────────────────────
  digitsFor(now) {
    let h = now.getHours();
    if (!this.os.h24) { h = h % 12 || 12; }
    const m = now.getMinutes();
    const d = [Math.floor(h / 10), h % 10, Math.floor(m / 10), m % 10];
    if (d[0] === 0 && !this.os.h24) d[0] = -1; // 12h: sem zero à esquerda
    return d;
  }
  want(i) { const d = this.target[Math.floor(i / 7)]; return d >= 0 && ((SEG_MASK[d] >> (i % 7)) & 1) === 1; }
  snap() { for (let i = 0; i < 28; i++) this.slots[i] = this.want(i); }
  // Para o site: pula para uma hora e já começa uma atividade (sem esperar a reconstrução).
  jumpTo(what = null, t = 12) {
    const m = this.m;
    this.built = false; this.lastMin = -1; this.idleT = 0; this.kite = null;
    m.sit = 0; m.sleeping = false; m.sleepwalk = false; m.prop = null; m.carry = null;
    this.task = what ? { kind: 'idle', what, t, x: rnd(30, 240) } : null;
    if (what) this.bed.p = 0;
  }
  diffs() {
    const rem = [], add = [];
    for (let i = 0; i < 28; i++) {
      if (this.slots[i] && !this.want(i)) rem.push(i);
      if (!this.slots[i] && this.want(i)) add.push(i);
    }
    return { rem, add };
  }
  isNight(now) {
    if (this.forceNight !== null) return this.forceNight;
    const sun = this.os.sun;
    const h = now.getHours() + now.getMinutes() / 60;
    return sun ? h < sun.rise || h > sun.set : h < 6 || h > 18.5;
  }
  wx() { return this.weather === 'auto' ? this.realWeather : this.weather; }

  // ─── Partículas ───────────────────────────────────────────────────────────
  part(k, x, y, vx, vy, life, col, g = 260) { if (this.parts.length < 400) this.parts.push({ k, x, y, vx, vy, t: 0, life, col, g }); }
  sparks(x, y, n, col) { for (let i = 0; i < n; i++) { const a = rnd(0, TAU), v = rnd(40, 110); this.part('spark', x, y, Math.cos(a) * v, Math.sin(a) * v - 30, rnd(0.3, 0.6), col); } }
  dust(x, y, n) { for (let i = 0; i < n; i++) this.part('dust', x + rnd(-5, 5), y, rnd(-30, 30), rnd(-22, -4), rnd(0.35, 0.6), '#c9b8a0', 0); }
  hearts(x, y) { for (let i = 0; i < 4; i++) this.part('heart', x + rnd(-8, 8), y, rnd(-12, 12), rnd(-50, -30), rnd(0.9, 1.4), '#ff5c8a', -10); }
  confetti(x, y, n = 40) { const cols = [this.os.theme.pri, this.os.theme.acc, '#ffd23c', '#ff5c8a', '#7dff8a']; for (let i = 0; i < n; i++) { const a = rnd(-Math.PI, 0), v = rnd(80, 220); this.part('conf', x, y, Math.cos(a) * v, Math.sin(a) * v, rnd(1.2, 2.2), pick(cols), 240); } }
  emote(c, t = 1.2) { this.m.emote = c; this.m.emoteT = t; }

  // ─── Interações ───────────────────────────────────────────────────────────
  tap() {
    const m = this.m;
    if (m.sleeping) { m.sleeping = false; this.emote('!', 1); this.task = null; audio.sfx('oops'); return; }
    if (m.air || m.grabbed) return;
    this.emote('♥', 1.4); this.hearts(m.x, m.y - 46); m.wave = 1.2; audio.sfx('wave');
  }

  hitWorker(x, y) { const m = this.m; return Math.abs(x - m.x) < 14 && y > m.y - 50 && y < m.y + 4; }
  hitSlot(x, y) {
    for (let i = 0; i < 28; i++) {
      if (!this.slots[i]) continue;
      const s = slot(Math.floor(i / 7), i % 7);
      const hw = s.a ? BW / 2 + 3 : BL + 6, hh = s.a ? BL + 6 : BW / 2 + 3;
      if (Math.abs(x - s.x) < hw && Math.abs(y - s.y) < hh) return i;
    }
    return -1;
  }

  // Ponteiro (mouse/toque) em coordenadas do conteúdo. Retorna true se consumiu o evento.
  pointer(type, x, y) {
    const m = this.m;
    if (type === 'down') {
      this.lastPtr = { x, y, t: performance.now() };
      if (this.hitWorker(x, y)) {
        m.grabbed = true; m.air = true; m.sleeping = false; m.sit = 0;
        this.dropCarry(0, -40);
        this.task = null; this.grabOff = { x: m.x - x, y: m.y - y };
        this.emote('!', 0.6); audio.sfx('pick');
        this.vel = { x: 0, y: 0 };
        return true;
      }
      const i = this.hitSlot(x, y);
      if (i >= 0) { this.knock(i, x); return true; }
      if (x > CRATE.x0 && x < CRATE.x1 && y > CRATE.top - 4 && y < GY) { this.popCrate(); return true; }
      if (y < TOP - 6) { this.launch(x, y); return true; }
      return false;
    }
    if (type === 'move' && m.grabbed) {
      const now = performance.now(), p = this.lastPtr, dt = Math.max(1, now - p.t) / 1000;
      this.vel = { x: lerp(this.vel.x, (x - p.x) / dt, 0.5), y: lerp(this.vel.y, (y - p.y) / dt, 0.5) };
      this.lastPtr = { x, y, t: now };
      m.x = clamp(x + this.grabOff.x, 8, CW - 8); m.y = clamp(y + this.grabOff.y, 50, GY);
      return true;
    }
    if (type === 'up' && m.grabbed) {
      m.grabbed = false; m.vx = clamp(this.vel.x, -500, 500); m.vy = clamp(this.vel.y, -600, 400);
      if (Math.hypot(m.vx, m.vy) > 250) audio.sfx('jump');
      return true;
    }
    return false;
  }

  knock(i, px) {
    const s = slot(Math.floor(i / 7), i % 7);
    this.slots[i] = false;
    const dir = px < s.x ? 1 : -1;
    this.loose.push({ x: s.x, y: s.y, a: s.a, vx: dir * rnd(60, 130), vy: rnd(-260, -160), va: dir * rnd(6, 12), rest: false });
    this.sparks(s.x, s.y, 6, this.os.theme.pri);
    audio.sfx('clunk');
    if (!this.m.sleeping && !this.m.grabbed) { this.emote(pick(['!', '?', '💢']), 1); }
    if (this.task && this.task.kind === 'idle') this.task = null;
  }

  popCrate() {
    this.loose.push({ x: CRATE.cx, y: CRATE.top - 4, a: rnd(0, 3), vx: rnd(-160, -60), vy: rnd(-380, -260), va: rnd(-14, 14), rest: false });
    this.confetti(CRATE.cx, CRATE.top, 18); audio.sfx('launch');
    this.emote('?', 1);
  }

  launch(tx, ty) {
    this.rockets.push({ x: CRATE.cx, y: CRATE.top, tx, ty, t: 0, T: rnd(0.6, 0.85), col: pick([this.os.theme.pri, this.os.theme.acc, '#ffd23c', '#ff5c8a']) });
    audio.sfx('launch');
    if (!this.m.sleeping && !this.task?.busy) this.emote('★', 1);
  }
  fireworks(n = 5) { for (let i = 0; i < n; i++) setTimeout(() => this.launch(rnd(30, 290), rnd(16, 70)), i * 380); }

  // Microfone
  onClap(count) {
    const m = this.m;
    if (m.sleeping) { m.sleeping = false; this.emote('!', 1); return; }
    if (count >= 2) { this.tap(); this.scareBirds(); return; }
    if (!m.air && !m.grabbed) { m.vy = -260; m.air = true; this.emote('!', 0.8); this.scareBirds(); }
  }
  onLoud() { if (!this.m.sleeping) this.m.ears = 0.8; this.scareBirds(); }
  onBlow(strength) {
    this.windTarget = clamp(strength, 0, 1.5) * 160;
    if (strength > 0.9 && this.m.hatOn && !this.m.grabbed) {
      this.m.hatOn = false;
      this.hat = { x: this.m.x, y: this.m.y - 44, vx: 160, vy: -140, a: 0, va: 8, rest: false };
      this.emote('!', 1); audio.sfx('oops');
      this.task = null;
    }
  }
  scareBirds() { for (const b of this.birds) if (b.st === 'perch' || b.st === 'fly') this.flee(b); }
  flee(b) { b.st = 'flee'; b.vx = (b.x < CW / 2 ? -1 : 1) * rnd(90, 140); b.vy = rnd(-90, -60); b.t = 0; audio.sfx('chirp'); }
  callBird() { const b = this.birds.find((b) => b.st === 'away'); if (b) b.t = 0; }

  dropCarry(vx, vy) {
    const m = this.m;
    if (!m.carry) return;
    this.loose.push({ x: m.x, y: m.y - 44, a: 0, vx: vx + rnd(-30, 30), vy, va: rnd(-6, 6), rest: false });
    m.carry = null;
  }

  // ─── Cérebro: decide a próxima tarefa ─────────────────────────────────────
  plan(now) {
    const m = this.m;
    const { rem, add } = this.diffs();
    const restLoose = this.loose.filter((b) => b.rest);
    m.run = rem.length + add.length > 1;
    const near = (list) => list.reduce((best, i) => { const s = slot(Math.floor(i / 7), i % 7); const d = Math.abs(s.x - m.x); return !best || d < best.d ? { i, d } : best; }, null)?.i;

    if (!m.hatOn && this.hat) return this.hat.rest ? { kind: 'hat', busy: true } : { kind: 'wait', t: 0.3 };
    if (m.carry) {
      if (add.length) return { kind: 'reach', i: near(add), grab: false, busy: true };
      return { kind: 'throw', busy: true };
    }
    if (rem.length) return { kind: 'reach', i: near(rem), grab: true, busy: true };
    if (add.length) {
      if (restLoose.length) return { kind: 'pickup', b: restLoose.reduce((a, b) => (Math.abs(a.x - m.x) < Math.abs(b.x - m.x) ? a : b)), busy: true };
      return { kind: 'fetch', busy: true };
    }
    if (restLoose.length) return { kind: 'pickup', b: restLoose[0], busy: true };
    // Nada a construir: hora de descansar.
    const h = now.getHours();
    void h;
    // Rotina da noite: arruma a cama e dorme. De manhã, dobra a cama.
    if (life.bedtime(now) && this.forceNight !== false && !m.sleeping) return { kind: 'bed' };
    if (!life.bedtime(now) && this.bed.p > 0 && !m.sleeping) return { kind: 'wakeup' };
    m.sleepwalk = false;
    if (this.idleT > 0) return null;
    return this.pickIdle(now);
  }

  pickIdle(now = new Date()) {
    const l = life.pickIdle(this, now);
    if (l) return l;
    const wx = this.wx();
    const r = Math.random();
    if (wx === 'rain' || wx === 'storm') return { kind: 'idle', what: 'umbrella', t: rnd(4, 7), x: rnd(20, 250) };
    if (audio.micOn && audio.level > 0.18) return { kind: 'idle', what: 'dance', t: 3 };
    if (r < 0.25) return { kind: 'idle', what: 'wander', x: rnd(14, 255) };
    if (r < 0.40) return { kind: 'idle', what: 'look', t: rnd(1.5, 3) };
    if (r < 0.55) return { kind: 'idle', what: 'sit', t: rnd(3, 6), x: pick([DX[1] + DW + 6, DX[3] - 8, DX[2] - 8]) };
    if (r < 0.68) return { kind: 'idle', what: 'polish', t: rnd(2, 3.5), d: irnd(0, 3) };
    if (r < 0.78) return { kind: 'idle', what: 'stretch', t: 1.8 };
    if (r < 0.9 && wx === 'clear') return { kind: 'idle', what: 'kite', t: rnd(6, 10) };
    return { kind: 'idle', what: 'wave', t: 1.4 };
  }

  // Anda até x; devolve true quando chegou.
  walk(x, dt, speed) {
    const m = this.m;
    if (m.air) return false;
    const dx = x - m.x;
    if (Math.abs(dx) < 1) { m.x = x; m.moving = false; return true; }
    const sp = speed ?? (m.sleepwalk ? 34 : m.run ? 130 : m.sleeping ? 40 : 72);
    m.face = dx > 0 ? 1 : -1;
    const st = Math.min(Math.abs(dx), sp * dt);
    const prev = m.ph;
    m.x += st * m.face; m.ph = (m.ph + (st * TAU) / 26) % TAU; m.moving = true;
    m.lean = m.run ? 0.2 : 0.06;
    if (Math.floor(prev / Math.PI) !== Math.floor(m.ph / Math.PI)) audio.sfx('step');
    return false;
  }

  runTask(dt, now) {
    const m = this.m, T = this.task;
    T.t0 = (T.t0 ?? 0) + dt;
    m.hands = null; m.prop = null; m.legSpread = 0; m.shiverHard = 0; m.crouch = damp(m.crouch, 0, 12, dt); m.lean = damp(m.lean, 0, 10, dt); m.moving = false; m.umb = false;
    switch (T.kind) {
      case 'wait': return T.t0 > T.t;
      case 'reach': {
        const s = slot(Math.floor(T.i / 7), T.i % 7);
        const standX = clamp(s.x + (s.a ? (s.x < DX[Math.floor(T.i / 7)] + DW / 2 ? -1 : 1) * 6 : 0), 6, CW - 6);
        if (!T.ph) { if (this.walk(standX, dt)) { T.ph = 1; T.t = 0; } return false; }
        const h = GY - s.y; const jump = h > 50;
        T.t += dt;
        if (T.ph === 1) {
          m.face = s.x >= m.x ? 1 : -1;
          m.crouch = jump ? 0.6 : clamp((20 - h) / 18, 0, 1);
          if (!m.carry) m.hands = [{ x: s.x - 5, y: Math.max(s.y, m.y - 52) }, { x: s.x + 5, y: Math.max(s.y, m.y - 52) }];
          if (T.t > (jump ? 0.18 : 0.25)) {
            if (jump) { m.vy = -Math.sqrt(2 * G * (h - 46)); m.air = true; audio.sfx('jump'); T.ph = 2; }
            else { this.swap(T.i, s); T.ph = 3; T.t = 0; }
          }
          return false;
        }
        if (T.ph === 2) { // no ar
          if (!m.carry) m.hands = [{ x: s.x - 6, y: s.y }, { x: s.x + 6, y: s.y }];
          if (m.vy >= 0 && !T.done) { this.swap(T.i, s); T.done = true; }
          if (!m.air && T.done) { T.ph = 3; T.t = 0; }
          return false;
        }
        m.crouch = damp(m.crouch, 0, 10, dt);
        return T.t > 0.2;
      }
      case 'throw': {
        const tx = CRATE.x0 - 34;
        if (!T.ph) { if (m.x > CRATE.x0 - 70 && m.x < CRATE.x0 - 20 || this.walk(tx, dt) || m.x < CRATE.x0 - 70) { T.ph = 1; T.t = 0; } return false; }  // de longe ele arremessa direto
        T.t += dt; m.face = 1;
        if (T.ph === 1) {
          m.lean = -0.25; m.hands = [{ x: m.x - 8, y: m.y - 46 }, { x: m.x - 2, y: m.y - 48 }];
          if (T.t > 0.25) {
            const bx = m.x, by = m.y - 46, ex = CRATE.cx + rnd(-6, 6), ey = CRATE.top + 4, tf = 0.5 + Math.abs(ex - bx) / 400;
            this.flying.push({ x: bx, y: by, a: 0, vx: (ex - bx) / tf, vy: (ey - by - 0.5 * G * tf * tf) / tf, va: rnd(8, 14), t: 0, T: tf });
            m.carry = null; T.ph = 2; T.t = 0; audio.sfx('swipe');
          }
          return false;
        }
        m.lean = 0.25; m.hands = [{ x: m.x + 10, y: m.y - 38 }, { x: m.x + 12, y: m.y - 34 }];
        return T.t > 0.3;
      }
      case 'fetch': {
        const tx = CRATE.x0 - 8;
        if (!T.ph) { if (this.walk(tx, dt)) { T.ph = 1; T.t = 0; } return false; }
        T.t += dt; m.face = 1; m.lean = 0.45; m.crouch = 0.3;
        m.hands = [{ x: CRATE.x0 + 6, y: CRATE.top + 4 }, { x: CRATE.x0 + 12, y: CRATE.top + 6 }];
        if (T.t > 0.35) { m.carry = { a: 0 }; audio.sfx('pick'); this.dust(CRATE.x0 + 8, CRATE.top, 2); return true; }
        return false;
      }
      case 'pickup': {
        const b = T.b;
        if (!this.loose.includes(b)) return true;
        if (!T.ph) { if (this.walk(b.x, dt)) { T.ph = 1; T.t = 0; } return false; }
        T.t += dt; m.crouch = 1; m.hands = [{ x: b.x - 6, y: b.y }, { x: b.x + 6, y: b.y }];
        if (T.t > 0.3) { this.loose.splice(this.loose.indexOf(b), 1); m.carry = { a: 0 }; audio.sfx('pick'); return true; }
        return false;
      }
      case 'hat': {
        const h = this.hat;
        if (!T.ph) { if (this.walk(h.x, dt, 140)) { T.ph = 1; T.t = 0; } return false; }
        T.t += dt; m.crouch = 1; m.hands = [{ x: h.x, y: h.y }, { x: h.x + 3, y: h.y }];
        if (T.t > 0.3) { this.hat = null; m.hatOn = true; this.emote('♪', 1); audio.sfx('yay'); this.windTarget = 0; return true; }
        return false;
      }
      case 'sleep': {
        if (!T.ph) { if (this.walk(CRATE.x0 - 26, dt, 40)) { T.ph = 1; m.sleeping = true; } return false; }
        T.zt = (T.zt ?? 0) + dt;
        if (T.zt > 1.4) { T.zt = 0; this.part('z', m.x + 10, m.y - 16, rnd(4, 10), -16, 2.4, '#bcd', 0); }
        if (!this.isNight(now) && now.getHours() >= 6 && now.getHours() < 23) { m.sleeping = false; this.emote('☀', 1.4); return true; }
        return !m.sleeping;
      }
      case 'bed': return life.runBed(this, T, dt, now);
      case 'wakeup': return life.runWakeup(this, T, dt);
      case 'idle': return this.runIdle(T, dt, now);
    }
    return true;
  }

  swap(i, s) {
    const m = this.m;
    if (m.carry && !this.slots[i]) { this.slots[i] = true; m.carry = null; this.sparks(s.x, s.y, 10, this.os.theme.pri); audio.sfx('place'); this.snowClear(s); }
    else if (!m.carry && this.slots[i]) { this.slots[i] = false; m.carry = { a: s.a }; this.dust(s.x, s.y, 4); audio.sfx('pick'); this.snowClear(s); }
  }
  snowClear(s) { for (let x = Math.floor(s.x - 18); x < s.x + 18; x++) if (x >= 0 && x < CW) this.snow[x] = 0; }

  runIdle(T, dt, now) {
    const m = this.m;
    T.t -= dt;
    switch (T.what) {
      case 'wander': return this.walk(T.x, dt);
      case 'look': m.look = 1; m.lean = -0.12; return T.t <= 0;
      case 'wave': m.wave = 0.2; return T.t <= 0;
      case 'stretch': { const k = Math.sin((1.8 - T.t) / 1.8 * Math.PI); m.hands = [{ x: m.x - 4, y: m.y - 40 - k * 16 }, { x: m.x + 4, y: m.y - 40 - k * 16 }]; m.blink = 0.2; return T.t <= 0; }
      case 'umbrella': if (!T.ph) { if (this.walk(T.x, dt)) T.ph = 1; m.umb = true; return false; } m.umb = true; return T.t <= 0;
      case 'dance': { m.crouch = (Math.sin(T.t * 14) + 1) * 0.25; m.hands = [{ x: m.x - 12, y: m.y - 40 + Math.sin(T.t * 14) * 6 }, { x: m.x + 12, y: m.y - 40 - Math.sin(T.t * 14) * 6 }]; if (Math.random() < dt * 2) this.part('note', m.x + rnd(-10, 10), m.y - 50, rnd(-10, 10), -30, 1.2, this.os.theme.acc, -10); return T.t <= 0 || audio.level < 0.08; }
      case 'sit': if (!T.ph) { if (this.walk(T.x, dt)) T.ph = 1; return false; } m.sit = damp(m.sit, 1, 8, dt); if (T.t <= 0) { m.sit = 0; return true; } return false;
      case 'polish': {
        const s = slot(T.d, 3);
        if (!T.ph) { if (this.walk(s.x - 18, dt)) T.ph = 1; return false; }
        m.face = 1; const k = Math.sin(T.t * 16) * 8;
        m.hands = [{ x: s.x - 4 + k, y: s.y - 2 }, { x: s.x + k, y: s.y }];
        if (Math.random() < dt * 8) this.part('spark', s.x + rnd(-12, 12), s.y - 4, 0, -20, 0.4, '#fff', 0);
        return T.t <= 0;
      }
      case 'kite': {
        if (!this.kite) this.kite = { x: m.x, y: m.y - 40, t: 0 };
        const k = this.kite; k.t += dt;
        const tx = clamp(m.x + 70 + Math.sin(k.t * 0.7) * 30 + this.wind * 0.3, 20, CW - 10), ty = 30 + Math.sin(k.t * 1.3) * 12;
        k.x = damp(k.x, tx, 1.5, dt); k.y = damp(k.y, ty, 1.5, dt);
        m.face = k.x > m.x ? 1 : -1;
        m.hands = [{ x: m.x + m.face * 8, y: m.y - 36 }, { x: m.x + m.face * 11, y: m.y - 38 }];
        if (T.t <= 0) { this.kite = null; return true; }
        return false;
      }
      default: return life.runIdle(this, T, dt, now);
    }
    return true;
  }

  // ─── Atualização ──────────────────────────────────────────────────────────
  update(dt, now) {
    const m = this.m, th = this.os.theme;
    this.target = this.digitsFor(now);
    if (!this.built) { this.snap(); this.built = true; }
    const min = now.getMinutes();
    if (min !== this.lastMin) {
      if (this.lastMin >= 0 && this.task && this.task.kind === 'idle') { this.task = null; this.kite = null; m.sit = 0; }
      // Dormindo e o minuto virou: ele levanta sonâmbulo, de touca, troca as barras e volta para a cama.
      if (this.lastMin >= 0 && m.sleeping && this.diffs().rem.length + this.diffs().add.length > 0) { m.sleeping = false; m.sleepwalk = true; this.task = null; }
      this.lastMin = min;
    }
    if (min === 0 && now.getSeconds() < 5 && this.fireHour !== now.getHours()) { this.fireHour = now.getHours(); this.fireworks(6); audio.sfx('chime'); }

    // Física do operário (pulo, arremesso, arraste)
    if (m.grabbed) {
      m.ph += dt * 10; // pernas balançando
    } else if (m.air) {
      m.vy += G * dt; m.x += m.vx * dt; m.y += m.vy * dt;
      if (m.x < 8) { m.x = 8; m.vx = -m.vx * 0.5; }
      if (m.x > CW - 8) { m.x = CW - 8; m.vx = -m.vx * 0.5; }
      if (m.y >= GY) {
        const impact = m.vy;
        m.y = GY; m.vy = 0; m.vx = 0; m.air = false;
        if (impact > 520) { m.dizzy = 1.8; this.dust(m.x, GY, 10); audio.sfx('land'); this.emote('✶', 1.8); this.task = null; }
        else if (impact > 200) { this.dust(m.x, GY, 4); audio.sfx('land'); }
        m.crouch = clamp(impact / 900, 0, 0.8);
      }
    }
    if (m.dizzy > 0) { m.dizzy -= dt; if (m.dizzy <= 0) this.emote('💢', 1); }

    // Tarefas
    if (!m.grabbed && !m.air && m.dizzy <= 0) {
      const busy = this.task && this.task.busy;
      if (!busy && !m.sleeping) {
        const { rem, add } = this.diffs();
        if (rem.length + add.length || this.loose.some((b) => b.rest) || (!m.hatOn && this.hat?.rest)) {
          if (this.task?.kind === 'idle') { this.kite = null; m.sit = 0; }
          if (this.task?.kind !== 'sleep' || rem.length + add.length) this.task = null;
        }
      }
      if (!this.task) {
        this.idleT -= dt;
        this.task = this.plan(now);
        if (this.task?.kind === 'idle') this.idleT = rnd(1.5, 4);
      }
      if (this.task && this.runTask(dt, now)) { this.task = null; if (!m.sleeping) this.idleT = rnd(0.8, 2.5); }
    }
    if (m.emoteT > 0) m.emoteT -= dt; else m.emote = null;
    if (m.wave > 0) m.wave -= dt;
    if (m.ears > 0) m.ears -= dt;
    m.look = damp(m.look, 0, 3, dt);
    m.blink = m.blink > 0 ? m.blink - dt : Math.random() < dt * 0.35 ? 0.12 : 0;

    // Barras soltas: gravidade, quique, atrito.
    for (const b of this.loose) {
      if (b.rest) continue;
      b.vy += G * dt; b.x += b.vx * dt; b.y += b.vy * dt; b.a += b.va * dt;
      if (b.x < 8) { b.x = 8; b.vx = Math.abs(b.vx) * 0.5; }
      if (b.x > CRATE.x0 - 4 && b.y > CRATE.top && b.x < CRATE.x1) { b.x = CRATE.x0 - 4; b.vx = -Math.abs(b.vx) * 0.4; }
      if (b.x > CW - 8) { b.x = CW - 8; b.vx = -Math.abs(b.vx) * 0.5; }
      if (b.y > GY - BW / 2) {
        b.y = GY - BW / 2;
        if (Math.abs(b.vy) > 120) { audio.sfx('clunk'); this.dust(b.x, GY, 3); }
        b.vy = -b.vy * 0.35; b.vx *= 0.6; b.va *= 0.5;
        if (Math.abs(b.vy) < 40) { b.vy = 0; b.va = 0; b.a = 0; b.rest = true; }
      }
    }
    // Barras voando para a caixa
    this.flying = this.flying.filter((f) => {
      f.t += dt; f.vy += G * dt; f.x += f.vx * dt; f.y += f.vy * dt; f.a += f.va * dt;
      if (f.t >= f.T) { audio.sfx('clunk'); this.dust(CRATE.cx, CRATE.top, 3); return false; }
      return true;
    });
    // Chapéu
    if (this.hat && !this.hat.rest) {
      const h = this.hat;
      h.vy += G * 0.5 * dt; h.vx = damp(h.vx, this.wind, 2, dt); h.x += h.vx * dt; h.y += h.vy * dt; h.a += h.va * dt;
      if (h.x > CW - 10) { h.x = CW - 10; h.vx = -20; }
      if (h.x < 10) { h.x = 10; h.vx = 20; }
      if (h.y > GY - 3) { h.y = GY - 3; h.vy = 0; h.va = 0; h.a = 0; if (Math.abs(this.wind) < 30) h.rest = true; }
    }

    // Vento (sopro no microfone)
    this.wind = damp(this.wind, this.windTarget, 3, dt);
    this.windTarget = damp(this.windTarget, 0, 0.8, dt);

    this._now = now;
    life.updateWorld(this, dt, now);
    this.updateSky(dt, now);
    this.updateWeather(dt);
    this.updateBirds(dt);

    // Foguetes e partículas
    this.rockets = this.rockets.filter((r) => {
      r.t += dt;
      const k = r.t / r.T;
      const x = lerp(r.x, r.tx, k), y = lerp(r.y, r.ty, 1 - Math.pow(1 - k, 2));
      if (Math.random() < 0.8) this.part('trail', x, y, rnd(-8, 8), rnd(10, 30), 0.35, '#ffd28a', 40);
      r.cx = x; r.cy = y;
      if (k >= 1) {
        const n = 46;
        for (let i = 0; i < n; i++) { const a = (i / n) * TAU, v = rnd(70, 120); this.part('fire', r.tx, r.ty, Math.cos(a) * v, Math.sin(a) * v, rnd(0.9, 1.4), r.col, 70); }
        audio.sfx('boom'); this.flash = Math.max(this.flash, 0.25);
        return false;
      }
      return true;
    });
    this.parts = this.parts.filter((p) => {
      p.t += dt; p.vy += p.g * dt; p.x += (p.vx + (p.k === 'z' || p.k === 'heart' ? 0 : this.wind * 0.1)) * dt; p.y += p.vy * dt;
      if (p.k === 'fire') { p.vx *= 0.98; p.vy *= 0.98; }
      if (p.k === 'conf' && p.y > GY) { p.y = GY; p.vy = 0; p.vx *= 0.8; }
      return p.t < p.life;
    });
    if (this.flash > 0) this.flash -= dt * 1.5;
  }

  updateSky(dt) { for (const c of this.clouds) { c.x += (c.v + this.wind * 0.3) * dt; if (c.x > CW + 40) c.x = -40; if (c.x < -40) c.x = CW + 40; } }

  surfaceAt(x) {
    let y = GY;
    for (let d = 0; d < 4; d++) {
      if (x < DX[d] || x > DX[d] + DW) continue;
      for (const s of [0, 6, 3]) { if (this.slots[d * 7 + s]) { const sl = slot(d, s); if (Math.abs(x - sl.x) < BL + BW / 2) y = Math.min(y, sl.y - BW / 2); } }
      for (const s of [1, 2, 4, 5]) { if (this.slots[d * 7 + s]) { const sl = slot(d, s); if (Math.abs(x - sl.x) < BW / 2) y = Math.min(y, sl.y - BL - BW / 2); } }
    }
    if (x > CRATE.x0 && x < CRATE.x1) y = Math.min(y, CRATE.top);
    return y;
  }

  updateWeather(dt) {
    const wx = this.wx();
    const rate = wx === 'storm' ? 220 : wx === 'rain' ? 110 : wx === 'snow' ? 40 : 0;
    let n = rate * dt; while (n > 0) { if (Math.random() < n) this.drops.push({ x: rnd(-30, CW + 30), y: -4, snow: wx === 'snow', vy: wx === 'snow' ? rnd(18, 34) : rnd(260, 340), ph: rnd(0, TAU) }); n--; }
    this.drops = this.drops.filter((d) => {
      d.y += d.vy * dt; d.ph += dt * 2;
      d.x += (d.snow ? Math.sin(d.ph) * 10 + this.wind * 0.4 : this.wind * 0.6 + (wx === 'storm' ? 40 : 0)) * dt;
      const xi = Math.round(d.x);
      if (xi < 0 || xi >= CW) return d.y < CH;
      const surf = this.surfaceAt(xi) - this.snow[xi];
      if (d.y >= surf) {
        if (d.snow) { for (let k = -2; k <= 2; k++) { const j = xi + k; if (j >= 0 && j < CW) this.snow[j] = Math.min(7, this.snow[j] + 0.35 * (1 - Math.abs(k) / 3)); } }
        else if (Math.random() < 0.5) { this.part('splash', d.x, surf, rnd(-30, 30), rnd(-60, -30), 0.25, this.os.theme.sub, 300); }
        return false;
      }
      return true;
    });
    if (wx !== 'snow') for (let i = 0; i < CW; i++) this.snow[i] = Math.max(0, this.snow[i] - dt * 0.6);
    if (wx === 'storm' && Math.random() < dt * 0.15) { this.flash = 1; setTimeout(() => audio.sfx('thunder'), 300); if (!this.m.sleeping) this.emote('!', 0.8); this.scareBirds(); }
  }

  updateBirds(dt) {
    const m = this.m;
    for (const b of this.birds) {
      b.flap = (b.flap ?? 0) + dt * (b.st === 'perch' ? 0 : 16);
      if (b.st === 'away') {
        b.t -= dt;
        if (b.t <= 0) {
          const d = irnd(0, 3);
          const perches = [];
          for (let k = 0; k < 4; k++) if (this.slots[k * 7]) perches.push(slot(k, 0));
          const p = perches.length ? pick(perches) : { x: CRATE.cx, y: CRATE.top + BW / 2 };
          b.tx = p.x + rnd(-8, 8); b.ty = p.y - BW / 2; b.x = rnd(0, 1) < 0.5 ? -10 : CW + 10; b.y = rnd(10, 40);
          b.st = 'fly'; b.face = b.tx > b.x ? 1 : -1; audio.sfx('chirp'); void d;
        }
      } else if (b.st === 'fly') {
        const dx = b.tx - b.x, dy = b.ty - b.y, d = Math.hypot(dx, dy);
        if (d < 2) { b.st = 'perch'; b.x = b.tx; b.y = b.ty; b.peck = 0; b.wait = rnd(5, 14); }
        else { const sp = Math.min(d, 90 * dt); b.x += (dx / d) * sp; b.y += (dy / d) * sp + Math.sin(b.flap) * 0.3; b.face = dx > 0 ? 1 : -1; }
      } else if (b.st === 'perch') {
        b.wait -= dt; b.peck = Math.max(0, (b.peck ?? 0) - dt);
        if (Math.random() < dt * 0.5) b.peck = 0.25;
        if (Math.random() < dt * 0.3) { b.face = -b.face; }
        const surf = this.surfaceAt(Math.round(b.x));
        if (surf > b.y + 3 || b.wait <= 0 || Math.abs(m.x - b.x) < 22 && Math.abs(m.y - 44 - b.y) < 30 || m.grabbed && Math.hypot(m.x - b.x, m.y - b.y) < 40) this.flee(b);
      } else if (b.st === 'flee') {
        b.x += b.vx * dt; b.y += b.vy * dt; b.face = b.vx > 0 ? 1 : -1;
        if (b.x < -20 || b.x > CW + 20 || b.y < -20) { b.st = 'away'; b.t = rnd(8, 20); }
      }
    }
  }

  // ─── Desenho ──────────────────────────────────────────────────────────────
  draw(ctx, now) {
    const th = this.os.theme, night = this.isNight(now), wx = this.wx();
    // Céu
    const g = ctx.createLinearGradient(0, 0, 0, CH);
    const dusk = this.duskAmount(now);
    g.addColorStop(0, night ? th.bgTop : mix(th.bgTop, '#24406e', 0.55 - dusk * 0.3));
    g.addColorStop(1, night ? th.bgBot : mix(th.bgBot, dusk > 0.2 ? '#7a3a4a' : '#2b4a7a', 0.45));
    ctx.fillStyle = g; ctx.fillRect(0, 0, CW, CH);
    if (wx === 'storm' || wx === 'rain') { ctx.fillStyle = 'rgba(10,12,20,.35)'; ctx.fillRect(0, 0, CW, CH); }

    if (night) for (const s of this.stars) { const a = 0.35 + Math.sin(now / 600 + s.p) * 0.3; ctx.fillStyle = `rgba(255,255,255,${a})`; ctx.fillRect(s.x, s.y, 1.5, 1.5); }
    this.drawSunMoon(ctx, now, night);
    const nc = wx === 'clear' ? 2 : 4;
    for (let i = 0; i < nc; i++) this.drawCloud(ctx, this.clouds[i], wx === 'clear' ? 0.25 : 0.55, wx === 'storm' ? '#5a6070' : '#c8d0e0');
    if (this.kite) this.drawKite(ctx);

    // Chão
    ctx.fillStyle = alpha(th.dim, 0.5); ctx.fillRect(0, GY, CW, 1.5);
    const gg = ctx.createLinearGradient(0, GY, 0, CH); gg.addColorStop(0, alpha(th.card, 0.6)); gg.addColorStop(1, alpha(th.bgBot, 0.9));
    ctx.fillStyle = gg; ctx.fillRect(0, GY + 1.5, CW, CH - GY);

    // Encaixes vazios (fantasmas) e barras nos encaixes
    for (let i = 0; i < 28; i++) {
      const d = Math.floor(i / 7); if (this.target[d] < 0 && !this.slots[i]) continue;
      const s = slot(d, i % 7);
      if (this.slots[i]) this.bar(ctx, s.x, s.y, s.a, th.pri, true);
      else this.bar(ctx, s.x, s.y, s.a, alpha(th.dim, 0.45), false);
    }
    // Neve acumulada
    ctx.fillStyle = '#f2f6ff';
    for (let x = 0; x < CW; x++) { const h = this.snow[x]; if (h > 0.3) { const y = this.surfaceAt(x); ctx.fillRect(x, y - h, 1, h); } }
    // Dois-pontos
    const blink = now.getMilliseconds() < 500 ? 1 : 0.35;
    ctx.fillStyle = alpha(th.pri, blink);
    [TOP + 28, TOP + 62].forEach((y) => { ctx.beginPath(); ctx.arc(COLX + 2, y, 4.5, 0, TAU); ctx.fill(); });

    this.drawCrate(ctx);
    life.drawWorld(this, ctx, now);
    for (const b of this.loose) this.bar(ctx, b.x, b.y, b.a, th.pri, true);
    for (const f of this.flying) this.bar(ctx, f.x, f.y, f.a, th.pri, true);
    if (this.hat) this.drawHat(ctx, this.hat.x, this.hat.y, this.hat.a);
    for (const b of this.birds) if (b.st !== 'away') this.drawBird(ctx, b);
    this.drawMan(ctx, now);
    for (const r of this.rockets) if (r.cx) { ctx.fillStyle = '#fff'; ctx.fillRect(r.cx - 1, r.cy - 1, 3, 3); }
    this.drawParts(ctx);
    this.drawRain(ctx);
    if (this.flash > 0) { ctx.fillStyle = `rgba(230,235,255,${clamp(this.flash, 0, 1) * 0.6})`; ctx.fillRect(0, 0, CW, CH); }

    // Faixa da data
    const dia = `${DIAS[now.getDay()]} ${pad2(now.getDate())} ${MESES[now.getMonth()]}`;
    text(ctx, dia, 10, GY + 30, { size: 13, color: th.sub });
    const w = { clear: night ? '☾ céu limpo' : '☀ ensolarado', rain: '☂ chuva', snow: '❄ neve', storm: '⚡ tempestade' }[wx];
    text(ctx, `${w}  ${this.os.tempOverride ?? this.os.temp ?? 24}°`, CW - 10, GY + 30, { size: 13, color: th.sub, align: 'right' });
    if (this.os.message) {
      const msg = this.os.message, wpx = msg.length * 8 + 60;
      const off = ((now / 30) % (wpx + CW));
      ctx.save(); ctx.beginPath(); ctx.rect(0, GY + 36, CW, 14); ctx.clip();
      text(ctx, msg, CW - off, GY + 46, { size: 11, color: th.acc });
      ctx.restore();
    }
  }

  duskAmount(now) {
    const sun = this.os.sun || { rise: 6, set: 18.5 };
    const h = now.getHours() + now.getMinutes() / 60;
    return clamp(1 - Math.min(Math.abs(h - sun.rise), Math.abs(h - sun.set)) / 1.2, 0, 1);
  }

  bar(ctx, x, y, a, col, solid) {
    ctx.save(); ctx.translate(x, y); ctx.rotate(a);
    if (solid) {
      ctx.fillStyle = 'rgba(0,0,0,.45)'; roundRect(ctx, -BL - BW / 2 - 1, -BW / 2 - 1, BL * 2 + BW + 2, BW + 2, BW / 2 + 1); ctx.fill();
      const gr = ctx.createLinearGradient(0, -BW / 2, 0, BW / 2); gr.addColorStop(0, '#ffffff'); gr.addColorStop(0.25, col); gr.addColorStop(1, col);
      ctx.fillStyle = gr; roundRect(ctx, -BL - BW / 2, -BW / 2, BL * 2 + BW, BW, BW / 2); ctx.fill();
      ctx.globalAlpha = 0.18; ctx.fillStyle = col; roundRect(ctx, -BL - BW / 2 - 3, -BW / 2 - 3, BL * 2 + BW + 6, BW + 6, BW); ctx.fill();
    } else {
      ctx.fillStyle = col; roundRect(ctx, -BL - BW / 2, -BW / 2, BL * 2 + BW, BW, BW / 2); ctx.fill();
    }
    ctx.restore();
  }

  drawSunMoon(ctx, now, night) {
    const sun = this.os.sun || { rise: 6, set: 18.5, phase: 0.5 };
    const h = now.getHours() + now.getMinutes() / 60 + now.getSeconds() / 3600;
    let f;
    if (!night) f = (h - sun.rise) / (sun.set - sun.rise);
    else { const len = 24 - (sun.set - sun.rise); f = ((h - sun.set + 24) % 24) / len; }
    f = clamp(f, 0, 1);
    const x = 20 + f * (CW - 40), y = 62 - Math.sin(f * Math.PI) * 48;
    if (!night) {
      const gl = ctx.createRadialGradient(x, y, 2, x, y, 28); gl.addColorStop(0, 'rgba(255,220,120,.6)'); gl.addColorStop(1, 'rgba(255,220,120,0)');
      ctx.fillStyle = gl; ctx.fillRect(x - 30, y - 30, 60, 60);
      ctx.fillStyle = '#ffd860'; ctx.beginPath(); ctx.arc(x, y, 9, 0, TAU); ctx.fill();
    } else {
      const ph = sun.phase ?? 0.5; // 0 nova, 0.5 cheia
      ctx.fillStyle = 'rgba(220,230,255,.12)'; ctx.beginPath(); ctx.arc(x, y, 14, 0, TAU); ctx.fill();
      ctx.fillStyle = '#2a3040'; ctx.beginPath(); ctx.arc(x, y, 8, 0, TAU); ctx.fill();
      // Parte iluminada: semicírculo + elipse cuja largura depende da fase.
      const k = Math.cos(ph * TAU); const waxing = ph < 0.5;
      ctx.fillStyle = '#eef2ff'; ctx.beginPath();
      ctx.arc(x, y, 8, -V, V, !waxing);
      ctx.ellipse(x, y, Math.abs(k) * 8, 8, 0, V, -V, (k > 0) === waxing);
      ctx.fill();
    }
  }

  drawCloud(ctx, c, a, col) {
    ctx.fillStyle = alpha(col.length === 7 ? col : '#c8d0e0', a);
    const s = c.s;
    [[0, 0, 10], [10, -5, 12], [22, 0, 9], [12, 3, 10]].forEach(([dx, dy, r]) => { ctx.beginPath(); ctx.arc(c.x + dx * s, c.y + dy * s, r * s, 0, TAU); ctx.fill(); });
  }

  drawKite(ctx) {
    const k = this.kite, m = this.m, th = this.os.theme;
    ctx.strokeStyle = 'rgba(255,255,255,.5)'; ctx.lineWidth = 0.8; ctx.beginPath();
    ctx.moveTo(m.x + m.face * 11, m.y - 38); ctx.quadraticCurveTo((m.x + k.x) / 2, (m.y + k.y) / 2 + 20, k.x, k.y + 8); ctx.stroke();
    ctx.save(); ctx.translate(k.x, k.y); ctx.rotate(Math.sin(k.t * 3) * 0.2);
    ctx.fillStyle = th.acc; ctx.beginPath(); ctx.moveTo(0, -9); ctx.lineTo(7, 0); ctx.lineTo(0, 9); ctx.lineTo(-7, 0); ctx.closePath(); ctx.fill();
    ctx.strokeStyle = th.pri; ctx.lineWidth = 1; ctx.beginPath(); ctx.moveTo(0, 9);
    for (let i = 1; i < 5; i++) ctx.lineTo(Math.sin(k.t * 5 + i) * 4, 9 + i * 5); ctx.stroke();
    ctx.restore();
  }

  drawCrate(ctx) {
    const c = CRATE;
    ctx.fillStyle = '#6b4424'; ctx.fillRect(c.x0, c.top, c.x1 - c.x0, GY - c.top);
    ctx.fillStyle = '#8a5a32'; for (let i = 0; i < 3; i++) ctx.fillRect(c.x0, c.top + 2 + i * 8, c.x1 - c.x0, 5);
    ctx.strokeStyle = '#3a2412'; ctx.lineWidth = 1.5; ctx.strokeRect(c.x0, c.top, c.x1 - c.x0, GY - c.top);
    ctx.beginPath(); ctx.moveTo(c.x0, c.top); ctx.lineTo(c.x1, GY); ctx.stroke();
    // pontas das barras de reserva aparecendo
    const th = this.os.theme;
    [[c.x0 + 8, -0.4], [c.x0 + 20, 0.2], [c.x0 + 32, -0.15]].forEach(([x, a]) => { ctx.save(); ctx.translate(x, c.top); ctx.rotate(a); ctx.fillStyle = th.pri; roundRect(ctx, -3, -8, 6, 10, 3); ctx.fill(); ctx.restore(); });
  }

  drawHat(ctx, x, y, a, kind) {
    life.drawHat(this, ctx, x, y, a, kind ?? life.outfitOf(this, this._now || new Date()).hat);
  }

  drawBird(ctx, b) {
    ctx.save(); ctx.translate(b.x, b.y); ctx.scale(b.face || 1, 1);
    ctx.fillStyle = '#2a2a35';
    if (b.st === 'perch') {
      const pk = b.peck > 0 ? 2 : 0;
      ctx.beginPath(); ctx.ellipse(0, -4, 5, 3.6, 0, 0, TAU); ctx.fill();
      ctx.beginPath(); ctx.arc(4, -7 + pk, 2.6, 0, TAU); ctx.fill();
      ctx.fillStyle = '#ffb030'; ctx.fillRect(6, -7.5 + pk, 2.5, 1.3);
      ctx.fillStyle = '#fff'; ctx.fillRect(4.5, -8 + pk, 1, 1);
      ctx.fillStyle = '#2a2a35'; ctx.fillRect(-7, -5, 3, 2);
    } else {
      const w = Math.sin(b.flap) * 5;
      ctx.beginPath(); ctx.ellipse(0, 0, 5, 3, 0, 0, TAU); ctx.fill();
      ctx.strokeStyle = '#2a2a35'; ctx.lineWidth = 1.6; ctx.beginPath(); ctx.moveTo(-1, 0); ctx.lineTo(-4, -w); ctx.moveTo(1, 0); ctx.lineTo(3, -w); ctx.stroke();
      ctx.fillStyle = '#ffb030'; ctx.fillRect(5, -0.5, 2.5, 1.2);
    }
    ctx.restore();
  }

  drawMan(ctx, now) {
    const m = this.m, th = this.os.theme;
    const o = life.outfitOf(this, this._now || new Date());
    const OUT = '#141420', SKIN = '#ffd9b8', SHIRT = o.shirt === 'acc' ? th.acc : o.shirt, PANTS = o.pants === 'acc' ? th.acc : o.pants;
    ctx.lineCap = 'round'; ctx.lineJoin = 'round';
    // Sombra
    const shadowY = m.air || m.grabbed ? GY : m.y;
    const shA = clamp(1 - (GY - m.y) / 120, 0.15, 0.5);
    ctx.fillStyle = `rgba(0,0,0,${shA})`; ctx.beginPath(); ctx.ellipse(m.x, shadowY + 1, 10, 2.5, 0, 0, TAU); ctx.fill();

    if (m.sleeping && life.drawSleeping(this, ctx, now, o)) return;
    if (m.sleeping) {
      // Deitado de lado, respirando
      const br = Math.sin(now / 700) * 0.8;
      ctx.lineWidth = 6.5; ctx.strokeStyle = OUT; ctx.beginPath(); ctx.moveTo(m.x - 14, m.y - 4); ctx.lineTo(m.x + 6, m.y - 5 - br); ctx.stroke();
      ctx.lineWidth = 4.5; ctx.strokeStyle = PANTS; ctx.beginPath(); ctx.moveTo(m.x - 14, m.y - 4); ctx.lineTo(m.x - 4, m.y - 4.5); ctx.stroke();
      ctx.strokeStyle = SHIRT; ctx.beginPath(); ctx.moveTo(m.x - 4, m.y - 4.5); ctx.lineTo(m.x + 6, m.y - 5 - br); ctx.stroke();
      ctx.fillStyle = OUT; ctx.beginPath(); ctx.arc(m.x + 13, m.y - 7, 7, 0, TAU); ctx.fill();
      ctx.fillStyle = SKIN; ctx.beginPath(); ctx.arc(m.x + 13, m.y - 7, 5.6, 0, TAU); ctx.fill();
      ctx.strokeStyle = OUT; ctx.lineWidth = 1; ctx.beginPath(); ctx.moveTo(m.x + 13, m.y - 8); ctx.lineTo(m.x + 16, m.y - 8); ctx.stroke();
      if (m.hatOn) this.drawHat(ctx, m.x + 20, m.y - 3, 1.3);
      return;
    }

    const sit = m.sit, crouch = Math.max(m.crouch, sit * 0.6);
    const hipY = m.y - 15 + crouch * 7 + sit * 4;
    const lean = m.lean * m.face + (m.dizzy > 0 ? Math.sin(now / 90) * 0.25 : 0);
    const shake = (m.shiver || 0) + (m.shiverHard ? Math.sin(now / 30) * 1.2 : 0);
    const shX = m.x + lean * 12 + shake, shY = hipY - 14 + (m.moving ? Math.abs(Math.sin(m.ph)) * -1 : 0);
    const hdX = shX + lean * 3 + m.look * m.face * -1, hdY = shY - 8 - m.look * 1;

    // Pernas
    const legs = [];
    for (let i = 0; i < 2; i++) {
      let fx, fy;
      if (m.grabbed || m.air) { fx = m.x + Math.sin(m.ph + i * Math.PI) * 5; fy = hipY + 13; }
      else if (sit > 0.5) { fx = m.x + m.face * (8 + i * 3); fy = m.y; }
      else if (m.moving) { const p = m.ph + i * Math.PI; fx = m.x + Math.sin(p) * 6; fy = m.y - Math.max(0, Math.cos(p)) * 3.5; }
      else { fx = m.x + (i ? 3 + (m.legSpread || 0) : -3 - (m.legSpread || 0)); fy = m.y; }
      legs.push(ik(m.x + (i ? 1.5 : -1.5), hipY, fx, fy, 8, 8, m.face));
    }
    // Braços: mãos em alvos ou soltas
    let hands = m.hands ? m.hands.slice() : null;
    if (hands) { const sw0 = [{ x: shX - 4, y: shY + 13 }, { x: shX + 4, y: shY + 13 }]; hands = hands.map((h, i) => h || sw0[i]); }
    if (m.carry && !hands) hands = [{ x: hdX - 6, y: hdY - 9 }, { x: hdX + 6, y: hdY - 9 }];
    if (!hands) {
      const sw = m.moving ? Math.sin(m.ph) * 6 : 0;
      hands = [{ x: shX - 4 - sw * m.face, y: shY + 13 }, { x: shX + 4 + sw * m.face, y: shY + 13 }];
      if (m.wave > 0) hands[1] = { x: shX + m.face * 9 + Math.sin(now / 50) * 3, y: shY - 10 };
      if (m.ears > 0) hands = [{ x: hdX - 5, y: hdY }, { x: hdX + 5, y: hdY }];
      if (m.grabbed) hands = [{ x: shX - 10, y: shY - 6 + Math.sin(now / 80) * 3 }, { x: shX + 10, y: shY - 6 - Math.sin(now / 80) * 3 }];
      if (m.umb) hands = [{ x: shX + m.face * 6, y: shY - 4 }, { x: shX + m.face * 7, y: shY - 2 }];
    }
    if (m.prop) life.drawProp(this, ctx, m, hands, { x: shX, y: shY }, { x: hdX, y: hdY });
    const arms = hands.map((h, i) => ik(shX + (i ? 2 : -2), shY + 1, h.x, h.y, 7.5, 7.5, -m.face));

    const limb = (a, j, e, col, w) => {
      ctx.strokeStyle = OUT; ctx.lineWidth = w + 2.4; ctx.beginPath(); ctx.moveTo(a[0], a[1]); ctx.lineTo(j.jx, j.jy); ctx.lineTo(e.ex, e.ey); ctx.stroke();
      ctx.strokeStyle = col; ctx.lineWidth = w; ctx.beginPath(); ctx.moveTo(a[0], a[1]); ctx.lineTo(j.jx, j.jy); ctx.lineTo(e.ex, e.ey); ctx.stroke();
    };
    legs.forEach((l, i) => limb([m.x + (i ? 1.5 : -1.5), hipY], l, l, PANTS, 3.6));
    // Botas
    legs.forEach((l) => { ctx.fillStyle = OUT; ctx.beginPath(); ctx.ellipse(l.ex + m.face * 1.5, l.ey - 1, 3.2, 2, 0, 0, TAU); ctx.fill(); });
    // Tronco
    ctx.strokeStyle = OUT; ctx.lineWidth = 9; ctx.beginPath(); ctx.moveTo(m.x, hipY); ctx.lineTo(shX, shY + 1); ctx.stroke();
    ctx.strokeStyle = SHIRT; ctx.lineWidth = 6.6; ctx.beginPath(); ctx.moveTo(m.x, hipY); ctx.lineTo(shX, shY + 1); ctx.stroke();
    ctx.strokeStyle = PANTS; ctx.lineWidth = 6.6; ctx.beginPath(); ctx.moveTo(m.x, hipY); ctx.lineTo(lerp(m.x, shX, 0.45), lerp(hipY, shY, 0.45)); ctx.stroke();
    // Barra carregada
    if (m.carry) this.bar(ctx, (hands[0].x + hands[1].x) / 2, (hands[0].y + hands[1].y) / 2 - 1, 0, th.pri, true);
    // Guarda-chuva
    if (m.umb) {
      const ux = shX + m.face * 7, uy = shY - 2;
      ctx.strokeStyle = '#ddd'; ctx.lineWidth = 1.4; ctx.beginPath(); ctx.moveTo(ux, uy + 4); ctx.lineTo(ux, uy - 26); ctx.stroke();
      ctx.fillStyle = th.acc; ctx.beginPath(); ctx.arc(ux, uy - 24, 17, Math.PI, 0); ctx.fill();
      ctx.fillStyle = alpha('#000000', 0.2); ctx.beginPath(); ctx.arc(ux, uy - 24, 17, Math.PI, Math.PI * 1.33); ctx.lineTo(ux, uy - 24); ctx.fill();
    }
    arms.forEach((a, i) => limb([shX + (i ? 2 : -2), shY + 1], a, a, SHIRT, 3.2));
    hands.forEach((h) => { ctx.fillStyle = OUT; ctx.beginPath(); ctx.arc(h.x, h.y, 2.6, 0, TAU); ctx.fill(); ctx.fillStyle = SKIN; ctx.beginPath(); ctx.arc(h.x, h.y, 1.6, 0, TAU); ctx.fill(); });
    // Cabeça
    ctx.fillStyle = OUT; ctx.beginPath(); ctx.arc(hdX, hdY, 7.4, 0, TAU); ctx.fill();
    ctx.fillStyle = SKIN; ctx.beginPath(); ctx.arc(hdX, hdY, 6, 0, TAU); ctx.fill();
    // Olhos
    ctx.fillStyle = OUT;
    const ex = hdX + m.face * 2.2, ey = hdY - 0.5 - m.look * 1.5;
    if (m.dizzy > 0) { ctx.font = 'bold 6px monospace'; ctx.textAlign = 'center'; ctx.fillText('x x', ex, ey + 2); }
    else if (m.sleepwalk || m.blink > 0 || m.wave > 0 || m.emote === '♥') { ctx.lineWidth = 1; ctx.strokeStyle = OUT; ctx.beginPath(); ctx.arc(ex - 2.2, ey + 0.6, 1.2, Math.PI, 0); ctx.arc(ex + 2.2, ey + 0.6, 1.2, Math.PI, 0); ctx.stroke(); }
    else if (m.emote === '!') { ctx.beginPath(); ctx.arc(ex - 2.2, ey, 1.4, 0, TAU); ctx.arc(ex + 2.2, ey, 1.4, 0, TAU); ctx.fill(); }
    else { ctx.fillRect(ex - 3, ey - 1, 1.6, 2.2); ctx.fillRect(ex + 1.4, ey - 1, 1.6, 2.2); }
    // Capacete
    life.drawAccessories(this, ctx, o, { x: hdX, y: hdY }, m.face, { x: shX, y: shY }, { x: m.x, y: hipY }, m);
    if (m.sleepwalk) this.drawHat(ctx, hdX, hdY - 3.5, lean * 0.3, 'nightcap');
    else if (m.hatOn) this.drawHat(ctx, hdX, hdY - 3.5, lean * 0.3);
    // Estrelinhas de tontura
    if (m.dizzy > 0) for (let i = 0; i < 3; i++) { const a = now / 200 + (i * TAU) / 3; text(ctx, '★', hdX + Math.cos(a) * 10, hdY - 12 + Math.sin(a) * 3, { size: 7, color: '#ffd23c', align: 'center', shadow: false }); }
    // Emote em balão
    if (m.emote && m.dizzy <= 0) {
      const bx = hdX + 12, by = hdY - 18, pop = clamp((1.4 - m.emoteT) * 8, 0, 1);
      ctx.save(); ctx.translate(bx, by); ctx.scale(pop, pop);
      ctx.fillStyle = '#fff'; roundRect(ctx, -7, -8, 14, 13, 5); ctx.fill();
      ctx.beginPath(); ctx.moveTo(-4, 4); ctx.lineTo(-8, 9); ctx.lineTo(0, 4); ctx.fill();
      text(ctx, m.emote, 0, 2, { size: 9, color: m.emote === '♥' ? '#ff4d7d' : '#141420', align: 'center', shadow: false, font: 'sans' });
      ctx.restore();
    }
  }

  drawParts(ctx) {
    for (const p of this.parts) {
      const k = 1 - p.t / p.life;
      switch (p.k) {
        case 'spark': case 'trail': ctx.fillStyle = p.col; ctx.globalAlpha = k; ctx.fillRect(p.x - 1, p.y - 1, 2, 2); break;
        case 'fire': ctx.fillStyle = p.col; ctx.globalAlpha = k; ctx.beginPath(); ctx.arc(p.x, p.y, 1.6 * k + 0.4, 0, TAU); ctx.fill(); break;
        case 'dust': ctx.fillStyle = p.col; ctx.globalAlpha = k * 0.6; ctx.beginPath(); ctx.arc(p.x, p.y, 2 + (1 - k) * 3, 0, TAU); ctx.fill(); break;
        case 'splash': ctx.fillStyle = p.col; ctx.globalAlpha = k; ctx.fillRect(p.x, p.y, 1.2, 1.2); break;
        case 'conf': ctx.fillStyle = p.col; ctx.globalAlpha = Math.min(1, k * 3); ctx.save(); ctx.translate(p.x, p.y); ctx.rotate(p.t * 10); ctx.fillRect(-2, -1, 4, 2); ctx.restore(); break;
        case 'z': ctx.globalAlpha = k; text(ctx, 'z', p.x, p.y, { size: 8 + (1 - k) * 6, color: p.col, shadow: false }); break;
        case 'heart': ctx.globalAlpha = k; text(ctx, '♥', p.x, p.y, { size: 9, color: p.col, align: 'center', shadow: false, font: 'sans' }); break;
        default: life.drawParticle(ctx, p, k); break;
        case 'note': ctx.globalAlpha = k; text(ctx, '♪', p.x, p.y, { size: 10, color: p.col, align: 'center', shadow: false, font: 'sans' }); break;
      }
    }
    ctx.globalAlpha = 1;
  }

  drawRain(ctx) {
    for (const d of this.drops) {
      if (d.snow) { ctx.fillStyle = '#f4f8ff'; ctx.beginPath(); ctx.arc(d.x, d.y, 1.4, 0, TAU); ctx.fill(); }
      else { ctx.strokeStyle = 'rgba(170,200,255,.55)'; ctx.lineWidth = 1; ctx.beginPath(); ctx.moveTo(d.x, d.y); ctx.lineTo(d.x - this.wind * 0.02 - 1, d.y - 7); ctx.stroke(); }
    }
  }
}
