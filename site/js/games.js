// games.js — a página de jogos. Seis joguinhos curtos, cada um usa um sentido do relógio:
// toque na tela, microfone (voz, sopro, palma) ou alto-falante. Sem microfone, segurar o dedo na tela
// faz o papel da voz, então todos funcionam em qualquer lugar.

import { TAU, clamp, lerp, rnd, irnd, pick, damp, alpha, text, roundRect } from './util.js';
import { audio } from './audio.js';

const W = 320, H = 216;

// O operário em miniatura, usado em vários jogos.
function miniMan(c, x, y, th, { run = 0, arms = 0, jet = false, face = 1, s = 1 } = {}) {
  c.save(); c.translate(x, y); c.scale(face * s, s);
  c.lineCap = 'round'; c.strokeStyle = '#141420'; c.lineWidth = 4.5;
  const l = Math.sin(run) * 5;
  c.beginPath(); c.moveTo(0, -12); c.lineTo(-l, 0); c.moveTo(0, -12); c.lineTo(l, 0); c.stroke();
  c.strokeStyle = th.acc; c.lineWidth = 2.6; c.beginPath(); c.moveTo(0, -12); c.lineTo(-l, 0); c.moveTo(0, -12); c.lineTo(l, 0); c.stroke();
  c.strokeStyle = '#141420'; c.lineWidth = 7; c.beginPath(); c.moveTo(0, -12); c.lineTo(0, -24); c.stroke();
  c.strokeStyle = '#f2f2f8'; c.lineWidth = 4.6; c.beginPath(); c.moveTo(0, -12); c.lineTo(0, -24); c.stroke();
  c.strokeStyle = '#141420'; c.lineWidth = 4; c.beginPath(); c.moveTo(0, -22); c.lineTo(6, -22 - arms * 8); c.moveTo(0, -22); c.lineTo(-5, -16 - arms * 10); c.stroke();
  c.strokeStyle = '#f2f2f8'; c.lineWidth = 2.2; c.beginPath(); c.moveTo(0, -22); c.lineTo(6, -22 - arms * 8); c.moveTo(0, -22); c.lineTo(-5, -16 - arms * 10); c.stroke();
  if (jet) { c.fillStyle = '#888'; roundRect(c, -8, -26, 5, 11, 2); c.fill(); }
  c.fillStyle = '#141420'; c.beginPath(); c.arc(0, -30, 6.4, 0, TAU); c.fill();
  c.fillStyle = '#ffd9b8'; c.beginPath(); c.arc(0, -30, 5.2, 0, TAU); c.fill();
  c.fillStyle = '#141420'; c.fillRect(2, -31, 1.5, 2);
  c.fillStyle = '#ffc61e'; c.beginPath(); c.arc(0, -33, 5.6, Math.PI, 0); c.fill(); c.fillRect(-7.5, -33.5, 15, 2);
  c.restore();
}

function bg(c, th, t = 0, hills = true) {
  const g = c.createLinearGradient(0, 0, 0, H); g.addColorStop(0, th.bgTop); g.addColorStop(1, th.bgBot);
  c.fillStyle = g; c.fillRect(0, 0, W, H);
  if (hills) for (let i = 0; i < 4; i++) { c.fillStyle = alpha(th.card, 0.6); const x = ((-(t * 20) + i * 120) % 480 + 480) % 480 - 60; c.beginPath(); c.arc(x, 210, 60, 0, TAU); c.fill(); }
}

function meter(c, th, v, label) {
  c.fillStyle = alpha(th.sub, 0.25); roundRect(c, W - 14, 30, 6, 150, 3); c.fill();
  c.fillStyle = v > 0.6 ? th.acc : th.pri; roundRect(c, W - 14, 30 + 150 * (1 - v), 6, 150 * v, 3); c.fill();
  text(c, label, W - 11, 192, { size: 8, color: th.sub, align: 'center' });
}

// ─── Os jogos ──────────────────────────────────────────────────────────────
export const GAMES = [
  {
    id: 'voo', nome: 'Voo', icone: '🚀', entrada: 'toque ou palma', dica: 'toque ou bata palma para voar',
    init(G) { Object.assign(this, { st: 'ready', y: 100, vy: 0, pipes: [], score: 0, t: 0, spawn: 0 }); },
    flap(G) { if (this.st !== 'play') { if (this.st === 'dead' && this.t < 0.6) return; this.init(G); this.st = 'play'; } this.vy = -230; audio.sfx('flap'); },
    down(G) { this.flap(G); }, clap(G) { this.flap(G); },
    update(G, dt) {
      this.t += dt; if (this.st !== 'play') return;
      this.vy += 700 * dt; this.y += this.vy * dt; this.spawn -= dt;
      if (this.spawn <= 0) { this.spawn = 1.5; this.pipes.push({ x: W + 20, gap: rnd(55, 150), passed: false }); }
      for (const p of this.pipes) { p.x -= 100 * dt; if (!p.passed && p.x < 70) { p.passed = true; this.score++; audio.sfx('score'); } }
      this.pipes = this.pipes.filter((p) => p.x > -40);
      if (this.y < 6 || this.y > H - 6 || this.pipes.some((p) => Math.abs(p.x - 80) < 22 && Math.abs(this.y - p.gap) > 32)) { this.st = 'dead'; this.t = 0; audio.sfx('die'); G.best('voo', this.score); }
    },
    draw(G, c, th) {
      bg(c, th, this.t);
      for (const p of this.pipes) { c.fillStyle = th.pri; roundRect(c, p.x - 14, -10, 28, p.gap - 22, 4); c.fill(); roundRect(c, p.x - 14, p.gap + 32, 28, H, 4); c.fill(); }
      c.save(); c.translate(80, this.y); c.rotate(clamp(this.vy / 600, -0.5, 0.8));
      if (this.st === 'play' && this.vy < 0) { c.fillStyle = '#ffb030'; c.beginPath(); c.moveTo(-8, -10); c.lineTo(-11, 2 + Math.random() * 6); c.lineTo(-4, -10); c.fill(); }
      miniMan(c, 0, 14, th, { jet: true, arms: 1, s: 0.75 }); c.restore();
      text(c, String(this.score), W / 2, 34, { size: 24, color: th.txt, align: 'center', font: 'sans' });
      if (this.st !== 'play') G.banner(c, th, this.st === 'dead' ? 'ops!' : 'VOO', this.dica);
    },
  },
  {
    id: 'grito', nome: 'Pulo no Grito', icone: '🗣️', entrada: 'voz', dica: 'grite ou cante para pular · quanto mais alto, mais alto ele pula',
    init(G) { Object.assign(this, { st: 'ready', y: 0, vy: 0, obs: [], dist: 0, t: 0, spawn: 1, speed: 120, run: 0 }); },
    down(G) { if (this.st !== 'play' && (this.st !== 'dead' || this.t > 0.6)) { this.init(G); this.st = 'play'; } },
    update(G, dt) {
      this.t += dt; const v = G.voice();
      if (this.st !== 'play') return;
      this.run += dt * 14; this.dist += this.speed * dt / 10; this.speed += dt * 3;
      if (this.y === 0 && v > 0.22) { this.vy = -(200 + v * 300); audio.sfx('jump'); }
      if (this.y < 0 || this.vy < 0) { this.vy += 900 * dt; this.y = Math.min(0, this.y + this.vy * dt); if (this.y === 0) this.vy = 0; }
      this.spawn -= dt;
      if (this.spawn <= 0) { this.spawn = rnd(1.1, 2.2); this.obs.push({ x: W + 10, w: irnd(12, 22), h: irnd(14, 34) }); }
      for (const o of this.obs) o.x -= this.speed * dt;
      this.obs = this.obs.filter((o) => o.x > -30);
      if (this.obs.some((o) => o.x < 66 && o.x + o.w > 54 && -this.y < o.h)) { this.st = 'dead'; this.t = 0; audio.sfx('die'); G.best('grito', Math.floor(this.dist)); }
    },
    draw(G, c, th) {
      bg(c, th, this.t * (this.st === 'play' ? 3 : 0.3));
      c.fillStyle = alpha(th.dim, 0.8); c.fillRect(0, 180, W, 2);
      for (const o of this.obs) { c.fillStyle = '#8a5a32'; c.fillRect(o.x, 180 - o.h, o.w, o.h); c.strokeStyle = '#3a2412'; c.strokeRect(o.x, 180 - o.h, o.w, o.h); }
      miniMan(c, 60, 180 + this.y, th, { run: this.st === 'play' && this.y === 0 ? this.run : 0, arms: this.y < 0 ? 1 : 0 });
      text(c, `${Math.floor(this.dist)} m`, W / 2, 34, { size: 22, color: th.txt, align: 'center', font: 'sans' });
      meter(c, th, G.voice(), audio.micOn ? 'voz' : 'dedo');
      if (this.st !== 'play') G.banner(c, th, this.st === 'dead' ? 'bateu!' : 'PULO NO GRITO', this.dica);
    },
  },
  {
    id: 'balao', nome: 'Balão', icone: '🎈', entrada: 'sopro', dica: 'sopre para encher · toque para soltar antes de estourar',
    init(G) { Object.assign(this, { st: 'ready', s: 0.1, limit: rnd(0.72, 1), fly: 0, t: 0, parts: [], score: 0 }); },
    down(G) {
      if (this.st === 'ready' || this.st === 'end') { if (this.st === 'end' && this.t < 0.6) return; this.init(G); this.st = 'play'; G.held = !audio.micOn; return; }
      if (this.st === 'play' && audio.micOn) this.release(G);
    },
    up(G) { if (this.st === 'play' && !audio.micOn && this.s > 0.15) this.release(G); },
    release(G) { this.st = 'fly'; this.t = 0; this.score = Math.round(this.s * 100); audio.sfx('yay'); G.best('balao', this.score); },
    update(G, dt) {
      this.t += dt;
      const blow = audio.micOn ? Math.max(audio.low * 1.2, audio.level) : G.held ? 0.8 : 0;
      if (this.st === 'play') {
        if (blow > 0.25) { this.s += blow * dt * 0.35; if (Math.random() < dt * 4) audio.noise(0.08, { vol: 0.03, filter: 600 }); }
        if (this.s > this.limit) { this.st = 'end'; this.t = 0; this.score = 0; audio.sfx('boom'); for (let i = 0; i < 30; i++) { const a = rnd(0, TAU), v = rnd(60, 160); this.parts.push({ x: W / 2, y: 90, vx: Math.cos(a) * v, vy: Math.sin(a) * v, t: 0 }); } }
      }
      if (this.st === 'fly') { this.fly += dt * 60; if (this.t > 2.5) { this.st = 'end'; this.t = 0; } }
      for (const p of this.parts) { p.t += dt; p.vy += 200 * dt; p.x += p.vx * dt; p.y += p.vy * dt; }
      this.parts = this.parts.filter((p) => p.t < 1.2);
    },
    draw(G, c, th) {
      bg(c, th, 0, false);
      const r = 10 + this.s * 60, by = 100 - this.fly - (r - 10) * 0.3, wob = Math.sin(this.t * 3) * 3;
      if (this.st !== 'end' || this.score > 0) {
        if (this.st !== 'end') {
          c.strokeStyle = alpha('#ffffff', 0.6); c.lineWidth = 1; c.beginPath(); c.moveTo(W / 2 + wob, by + r); c.quadraticCurveTo(W / 2 - 10, by + r + 30, this.st === 'fly' ? W / 2 + wob : 170, this.st === 'fly' ? by + r + 50 : 168); c.stroke();
          const tense = clamp((this.s / this.limit - 0.7) / 0.3, 0, 1);
          c.fillStyle = this.s > 0.8 ? '#ff4d6d' : th.acc; c.beginPath(); c.ellipse(W / 2 + wob + (Math.random() - 0.5) * tense * 3, by, r * 0.9, r, 0, 0, TAU); c.fill();
          c.fillStyle = alpha('#ffffff', 0.35); c.beginPath(); c.ellipse(W / 2 + wob - r * 0.35, by - r * 0.4, r * 0.18, r * 0.3, -0.5, 0, TAU); c.fill();
        }
      }
      for (const p of this.parts) { c.fillStyle = th.acc; c.globalAlpha = 1 - p.t / 1.2; c.fillRect(p.x, p.y, 3, 2); } c.globalAlpha = 1;
      if (this.st !== 'fly') miniMan(c, 176, 198, th, { arms: this.st === 'play' ? 0.6 : 0, face: -1 });
      text(c, `${Math.round(this.s * 100)}`, W / 2, 34, { size: 26, color: th.txt, align: 'center', font: 'sans' });
      meter(c, th, audio.micOn ? Math.max(audio.low, audio.level) : G.held ? 0.8 : 0, audio.micOn ? 'sopro' : 'dedo');
      if (this.st === 'ready') G.banner(c, th, 'BALÃO', this.dica);
      if (this.st === 'end') G.banner(c, th, this.score ? `${this.score} pontos!` : 'POW!', this.score ? 'toque para jogar de novo' : 'estourou! toque para tentar de novo');
    },
  },
  {
    id: 'pega', nome: 'Pega-Barras', icone: '🧺', entrada: 'arrastar', dica: 'arraste o operário · pegue as barras, fuja das pedras',
    init(G) { Object.assign(this, { st: 'ready', x: W / 2, tx: W / 2, items: [], score: 0, lives: 3, t: 0, spawn: 0.5, speed: 70 }); },
    down(G, x) { if (this.st !== 'play') { if (this.st === 'dead' && this.t < 0.6) return; this.init(G); this.st = 'play'; } this.tx = x; },
    move(G, x) { this.tx = x; },
    update(G, dt) {
      this.t += dt; if (this.st !== 'play') return;
      this.x = damp(this.x, clamp(this.tx, 14, W - 24), 12, dt); this.speed += dt * 2; this.spawn -= dt;
      if (this.spawn <= 0) { this.spawn = rnd(0.5, 1.0); const r = Math.random(); this.items.push({ x: rnd(16, W - 30), y: -10, k: r < 0.12 ? 'gold' : r < 0.35 ? 'rock' : 'bar', a: rnd(0, 3), va: rnd(-4, 4) }); }
      for (const it of this.items) {
        it.y += this.speed * dt; it.a += it.va * dt;
        if (!it.done && it.y > 168 && it.y < 190 && Math.abs(it.x - this.x) < 18) {
          it.done = true;
          if (it.k === 'rock') { this.lives--; audio.sfx('oops'); if (this.lives <= 0) { this.st = 'dead'; this.t = 0; audio.sfx('die'); G.best('pega', this.score); } }
          else { this.score += it.k === 'gold' ? 5 : 1; audio.sfx(it.k === 'gold' ? 'yay' : 'place'); }
        }
      }
      this.items = this.items.filter((it) => !it.done && it.y < H + 10);
    },
    draw(G, c, th) {
      bg(c, th, 0);
      for (const it of this.items) {
        c.save(); c.translate(it.x, it.y); c.rotate(it.a);
        if (it.k === 'rock') { c.fillStyle = '#7a7a86'; c.beginPath(); c.arc(0, 0, 7, 0, TAU); c.fill(); c.fillStyle = '#5a5a66'; c.beginPath(); c.arc(-2, -2, 2.4, 0, TAU); c.fill(); }
        else { c.fillStyle = it.k === 'gold' ? '#ffd23c' : th.pri; roundRect(c, -12, -4, 24, 8, 4); c.fill(); }
        c.restore();
      }
      c.fillStyle = '#8a5a32'; c.fillRect(this.x - 14, 176, 28, 6);
      miniMan(c, this.x, 200, th, { arms: 1 });
      text(c, String(this.score), W / 2, 34, { size: 24, color: th.txt, align: 'center', font: 'sans' });
      text(c, '♥'.repeat(Math.max(0, this.lives)), W - 14, 30, { size: 14, color: '#ff4d7d', font: 'sans', align: 'right' });
      if (this.st !== 'play') G.banner(c, th, this.st === 'dead' ? 'fim!' : 'PEGA-BARRAS', this.dica);
    },
  },
  {
    id: 'reflexo', nome: 'Reflexo', icone: '⚡', entrada: 'toque ou palma', dica: 'espere a bandeira cair · toque ou bata palma o mais rápido que puder',
    init(G) { Object.assign(this, { st: 'ready', t: 0, wait: 0, ms: 0 }); },
    hit(G) {
      if (this.st === 'ready' || this.st === 'result' || this.st === 'early') { if (this.t < 0.4 && this.st !== 'ready') return; this.st = 'wait'; this.t = 0; this.wait = rnd(1.5, 4); return; }
      if (this.st === 'wait') { this.st = 'early'; this.t = 0; audio.sfx('oops'); return; }
      if (this.st === 'go') { this.ms = Math.round(this.t * 1000); this.st = 'result'; this.t = 0; audio.sfx('score'); G.best('reflexo', this.ms, true); }
    },
    down(G) { this.hit(G); }, clap(G) { this.hit(G); },
    update(G, dt) { this.t += dt; if (this.st === 'wait' && this.t > this.wait) { this.st = 'go'; this.t = 0; audio.tone(1500, 0.15, { type: 'square', vol: 0.2 }); } },
    draw(G, c, th) {
      bg(c, th, 0, false);
      if (this.st === 'go') { c.fillStyle = alpha(th.pri, 0.25); c.fillRect(0, 0, W, H); }
      miniMan(c, 140, 180, th, { arms: this.st === 'go' ? 0 : 1, s: 1.4 });
      const up = this.st !== 'go';
      c.strokeStyle = '#ddd'; c.lineWidth = 2; c.beginPath(); c.moveTo(151, up ? 128 : 160); c.lineTo(up ? 151 : 185, up ? 92 : 168); c.stroke();
      c.fillStyle = '#ff4d4d'; c.beginPath(); if (up) { c.moveTo(151, 92); c.lineTo(178, 100); c.lineTo(151, 108); } else { c.moveTo(185, 168); c.lineTo(178, 186); c.lineTo(170, 166); } c.fill();
      const msg = { ready: 'REFLEXO', wait: 'espere...', go: 'JÁ!', early: 'cedo demais!', result: `${this.ms} ms` }[this.st];
      text(c, msg, W / 2, 50, { size: this.st === 'go' ? 40 : 24, color: this.st === 'go' ? th.acc : th.txt, align: 'center', font: 'sans' });
      const b = G.bests.reflexo; if (b) text(c, `recorde ${b} ms`, W / 2, 70, { size: 11, color: th.sub, align: 'center' });
      if (this.st === 'ready' || this.st === 'result' || this.st === 'early') text(c, 'toque para começar', W / 2, 206, { size: 10, color: th.sub, align: 'center' });
    },
  },
  {
    id: 'seq', nome: 'Sequência', icone: '🎵', entrada: 'toque e som', dica: 'ouça e repita a sequência de cores',
    init(G) { Object.assign(this, { st: 'ready', seq: [], i: 0, t: 0, lit: -1, litT: 0, level: 0 }); },
    notes: [262, 330, 392, 523],
    cols: ['#ff4d6d', '#ffd23c', '#28f0aa', '#3cc8ff'],
    pad(x, y) { if (y < 30 || y > 206) return -1; return (x < W / 2 ? 0 : 1) + (y < 118 ? 0 : 2); },
    next(G) { this.seq.push(irnd(0, 3)); this.level = this.seq.length; this.st = 'show'; this.i = 0; this.t = -0.5; },
    flash(k, d = 0.35) { this.lit = k; this.litT = d; audio.tone(this.notes[k], d, { type: 'triangle', vol: 0.18 }); },
    down(G, x, y) {
      if (this.st === 'ready' || this.st === 'dead') { if (this.st === 'dead' && this.t < 0.6) return; this.init(G); this.next(G); return; }
      if (this.st !== 'input') return;
      const k = this.pad(x, y); if (k < 0) return;
      this.flash(k, 0.25);
      if (k !== this.seq[this.i]) { this.st = 'dead'; this.t = 0; audio.sfx('die'); G.best('seq', this.level - 1); return; }
      this.i++; if (this.i >= this.seq.length) { this.st = 'wait'; this.t = 0; }
    },
    update(G, dt) {
      this.t += dt; this.litT -= dt; if (this.litT <= 0) this.lit = -1;
      if (this.st === 'show' && this.t > 0.55) { this.t = 0; if (this.i < this.seq.length) this.flash(this.seq[this.i++]); else { this.st = 'input'; this.i = 0; } }
      if (this.st === 'wait' && this.t > 0.8) this.next(G);
    },
    draw(G, c, th) {
      bg(c, th, 0, false);
      for (let k = 0; k < 4; k++) {
        const x = (k % 2) * (W / 2) + 6, y = 30 + Math.floor(k / 2) * 88;
        c.fillStyle = this.lit === k ? this.cols[k] : alpha(this.cols[k], 0.28); roundRect(c, x, y, W / 2 - 12, 82, 12); c.fill();
        if (this.lit === k) { c.save(); c.shadowColor = this.cols[k]; c.shadowBlur = 20; c.strokeStyle = '#fff'; c.lineWidth = 2; roundRect(c, x, y, W / 2 - 12, 82, 12); c.stroke(); c.restore(); }
      }
      c.fillStyle = th.bgTop; c.beginPath(); c.arc(W / 2, 118, 26, 0, TAU); c.fill();
      text(c, String(this.level), W / 2, 126, { size: 22, color: th.txt, align: 'center', font: 'sans' });
      const msg = { ready: 'toque para começar', show: 'ouça...', input: 'sua vez', wait: 'isso!', dead: `errou · nível ${this.level - 1}` }[this.st];
      text(c, msg, W / 2, 22, { size: 11, color: th.sub, align: 'center' });
    },
  },
];

export class Games {
  constructor(os) {
    this.os = os;
    this.cur = null;
    this.held = false;
    this.bests = JSON.parse(localStorage.getItem('tc-games') || '{}');
    GAMES.forEach((g) => g.init(this));
  }
  get list() { return GAMES; }
  open(id) { this.cur = GAMES.find((g) => g.id === id) || null; if (this.cur) this.cur.init(this); audio.sfx('tap'); }
  // "voz": o microfone, ou o dedo segurado na tela quando não há microfone
  voice() { return audio.micOn ? audio.level : this.held ? 0.75 : 0; }
  best(id, v, lower = false) {
    const b = this.bests[id];
    if (b == null || (lower ? v < b : v > b)) { this.bests[id] = v; localStorage.setItem('tc-games', JSON.stringify(this.bests)); }
  }
  banner(c, th, title, sub) {
    c.fillStyle = alpha(th.bgTop, 0.75); roundRect(c, 30, 70, W - 60, 64, 12); c.fill();
    text(c, title, W / 2, 98, { size: 20, color: th.txt, align: 'center', font: 'sans' });
    const words = sub.split(' · ');
    words.forEach((w, i) => text(c, w, W / 2, 114 + i * 12, { size: 9.5, color: th.sub, align: 'center' }));
  }
  // Ponteiro: devolve false quando o toque é num botão desenhado (o sistema cuida dele)
  pointer(type, x, y) {
    if (!this.cur) return false;
    if (type === 'down' && x < 70 && y < 26) return false;
    if (type === 'down') { this.held = true; this.cur.down?.(this, x, y); }
    if (type === 'move') this.cur.move?.(this, x, y);
    if (type === 'up') { this.held = false; this.cur.up?.(this, x, y); }
    return true;
  }
  tap() { if (this.cur) this.cur.down?.(this, this.os.lastX ?? 160, this.os.lastY ?? 100); }
  clap() { this.cur?.clap?.(this); }

  draw(c, now, dt) {
    const os = this.os, th = os.theme;
    if (!this.cur) {
      bg(c, th, now / 1000, true);
      text(c, 'escolha um jogo', W / 2, 18, { size: 10, color: th.sub, align: 'center' });
      GAMES.forEach((g, i) => {
        const x = 10 + (i % 3) * 102, y = 26 + Math.floor(i / 3) * 92;
        c.fillStyle = alpha(th.card, 0.92); roundRect(c, x, y, 96, 86, 12); c.fill();
        c.strokeStyle = alpha(th.pri, 0.35); c.lineWidth = 1; roundRect(c, x, y, 96, 86, 12); c.stroke();
        const bob = Math.sin(now / 400 + i) * 2;
        text(c, g.icone, x + 48, y + 38 + bob, { size: 26, align: 'center', font: 'sans', shadow: false });
        text(c, g.nome, x + 48, y + 60, { size: 11, color: th.txt, align: 'center', font: 'sans' });
        text(c, g.entrada, x + 48, y + 75, { size: 8.5, color: th.pri, align: 'center' });
        os.buttons.push({ x, y, w: 96, h: 86, fn: () => this.open(g.id) });
      });
      return;
    }
    this.cur.update(this, dt);
    this.cur.draw(this, c, th);
    os.btn(c, 6, 4, 58, 20, '‹ jogos', () => { this.cur = null; });
  }
}
