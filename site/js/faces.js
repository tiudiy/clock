// faces.js — os outros mostradores. Cada um recebe a área de conteúdo (320 x 216).
// Alguns são inspirados nos mostradores do Sulphon; "Partículas" e "Som" são novos,
// pensados para o toque e o microfone da ES3C28P.

import { TAU, clamp, lerp, rnd, damp, alpha, mix, text, drawSeg, roundRect, pad2, DIAS, MESES } from './util.js';
import { audio } from './audio.js';

const W = 320, H = 216;

function hm(os, now) {
  let h = now.getHours();
  if (!os.h24) h = h % 12 || 12;
  return { h, m: now.getMinutes(), s: now.getSeconds(), ms: now.getMilliseconds() };
}
function bg(ctx, th) {
  const g = ctx.createLinearGradient(0, 0, 0, H);
  g.addColorStop(0, th.bgTop); g.addColorStop(1, th.bgBot);
  ctx.fillStyle = g; ctx.fillRect(0, 0, W, H);
}
function dateLine(ctx, th, now, y = H - 18) {
  text(ctx, `${DIAS[now.getDay()]} · ${pad2(now.getDate())} ${MESES[now.getMonth()]}`, W / 2, y, { size: 13, color: th.sub, align: 'center' });
}

// ── Neon: dígitos de 7 segmentos com brilho que pulsa ──────────────────────
const neon = {
  name: 'Neon',
  draw(ctx, now, dt, os) {
    const th = os.theme; bg(ctx, th);
    const { h, m, ms } = hm(os, now);
    const ds = [Math.floor(h / 10), h % 10, Math.floor(m / 10), m % 10];
    const xs = [22, 86, 172, 236], pulse = 0.6 + Math.sin(now / 400) * 0.25;
    ctx.save(); ctx.shadowColor = th.pri; ctx.shadowBlur = 16 * pulse;
    ds.forEach((d, i) => drawSeg(ctx, xs[i], 46, 56, 104, d, 11, th.pri, alpha(th.dim, 0.25)));
    ctx.fillStyle = alpha(th.acc, ms < 500 ? 1 : 0.25);
    [80, 118].forEach((y) => { ctx.beginPath(); ctx.arc(158, y, 6, 0, TAU); ctx.fill(); });
    ctx.restore();
    dateLine(ctx, th, now);
  },
};

// ── Analógico: ponteiros suaves com segundos "varrendo" ────────────────────
const analog = {
  name: 'Analógico',
  draw(ctx, now, dt, os) {
    const th = os.theme; bg(ctx, th);
    const cx = W / 2, cy = 104, R = 90;
    const s = now.getSeconds() + now.getMilliseconds() / 1000, m = now.getMinutes() + s / 60, h = (now.getHours() % 12) + m / 60;
    ctx.fillStyle = alpha(th.card, 0.9); ctx.beginPath(); ctx.arc(cx, cy, R, 0, TAU); ctx.fill();
    ctx.strokeStyle = alpha(th.pri, 0.4); ctx.lineWidth = 2; ctx.stroke();
    for (let i = 0; i < 60; i++) {
      const a = (i / 60) * TAU - Math.PI / 2, big = i % 5 === 0, r0 = big ? R - 12 : R - 6;
      ctx.strokeStyle = big ? th.txt : alpha(th.sub, 0.5); ctx.lineWidth = big ? 3 : 1;
      ctx.beginPath(); ctx.moveTo(cx + Math.cos(a) * r0, cy + Math.sin(a) * r0); ctx.lineTo(cx + Math.cos(a) * (R - 3), cy + Math.sin(a) * (R - 3)); ctx.stroke();
    }
    const hand = (v, len, w, col) => { const a = v * TAU - Math.PI / 2; ctx.strokeStyle = col; ctx.lineWidth = w; ctx.lineCap = 'round'; ctx.beginPath(); ctx.moveTo(cx - Math.cos(a) * 10, cy - Math.sin(a) * 10); ctx.lineTo(cx + Math.cos(a) * len, cy + Math.sin(a) * len); ctx.stroke(); };
    hand(h / 12, 48, 7, th.txt); hand(m / 60, 72, 5, th.txt); hand(s / 60, 80, 2, th.acc);
    ctx.fillStyle = th.acc; ctx.beginPath(); ctx.arc(cx, cy, 5, 0, TAU); ctx.fill();
    text(ctx, `${pad2(now.getDate())}`, cx + 48, cy + 5, { size: 13, color: th.pri, align: 'center' });
  },
};

// ── Órbita: horas, minutos e segundos como planetas ────────────────────────
const orbit = {
  name: 'Órbita',
  draw(ctx, now, dt, os) {
    const th = os.theme; bg(ctx, th);
    const cx = W / 2, cy = 100;
    const s = now.getSeconds() + now.getMilliseconds() / 1000, m = now.getMinutes() + s / 60, h = (now.getHours() % 12) + m / 60;
    [[h / 12, 40, 9, th.acc], [m / 60, 66, 7, th.pri], [s / 60, 88, 4, th.txt]].forEach(([v, r, pr, col]) => {
      ctx.strokeStyle = alpha(th.sub, 0.2); ctx.lineWidth = 1; ctx.beginPath(); ctx.arc(cx, cy, r, 0, TAU); ctx.stroke();
      const a = v * TAU - Math.PI / 2;
      ctx.strokeStyle = alpha(col, 0.6); ctx.lineWidth = 2; ctx.beginPath(); ctx.arc(cx, cy, r, -Math.PI / 2, a); ctx.stroke();
      ctx.save(); ctx.shadowColor = col; ctx.shadowBlur = 12; ctx.fillStyle = col; ctx.beginPath(); ctx.arc(cx + Math.cos(a) * r, cy + Math.sin(a) * r, pr, 0, TAU); ctx.fill(); ctx.restore();
    });
    const t = hm(os, now);
    text(ctx, `${pad2(t.h)}:${pad2(t.m)}`, cx, cy + 8, { size: 22, color: th.txt, align: 'center' });
    dateLine(ctx, th, now, H - 6);
  },
};

// ── Retrô: cartões que viram (flip clock) ──────────────────────────────────
const retro = {
  name: 'Retrô',
  prev: null, flips: [0, 0, 0, 0],
  draw(ctx, now, dt, os) {
    const th = os.theme; bg(ctx, th);
    const { h, m } = hm(os, now);
    const ds = [Math.floor(h / 10), h % 10, Math.floor(m / 10), m % 10];
    if (!this.prev) this.prev = ds.slice();
    const xs = [16, 88, 168, 240];
    ds.forEach((d, i) => {
      if (d !== this.prev[i] && this.flips[i] === 0) { this.flips[i] = 0.0001; this.from = this.from || []; this.from[i] = this.prev[i]; audio.sfx('click'); }
      let f = this.flips[i];
      if (f > 0) { f = this.flips[i] = Math.min(1, f + dt * 2.5); if (f >= 1) { this.flips[i] = 0; this.prev[i] = d; } }
      const x = xs[i], y = 44, w = 64, hh = 112;
      const card = (yy, hgt) => { ctx.fillStyle = th.card; roundRect(ctx, x, yy, w, hgt, 8); ctx.fill(); };
      const num = (n, clipTop) => { ctx.save(); ctx.beginPath(); ctx.rect(x, clipTop ? y : y + hh / 2, w, hh / 2); ctx.clip(); text(ctx, String(n), x + w / 2, y + hh / 2 + 28, { size: 80, color: th.txt, align: 'center', font: 'sans', shadow: false }); ctx.restore(); };
      card(y, hh);
      const from = this.flips[i] > 0 ? this.from[i] : d;
      num(d, true); num(this.flips[i] > 0 ? from : d, false);
      if (this.flips[i] > 0) {
        const k = this.flips[i];
        ctx.save();
        if (k < 0.5) { const s = Math.cos(k * Math.PI); ctx.translate(0, y + hh / 2); ctx.scale(1, s); ctx.translate(0, -(y + hh / 2)); card(y, hh / 2); num(from, true); }
        else { num(from, false); const s = -Math.cos(k * Math.PI); ctx.translate(0, y + hh / 2); ctx.scale(1, s); ctx.translate(0, -(y + hh / 2)); ctx.fillStyle = th.card; roundRect(ctx, x, y + hh / 2, w, hh / 2, 8); ctx.fill(); num(d, false); }
        ctx.restore();
      }
      ctx.fillStyle = 'rgba(0,0,0,.45)'; ctx.fillRect(x, y + hh / 2 - 1, w, 2);
    });
    ctx.fillStyle = th.acc; [84, 116].forEach((yy) => { ctx.beginPath(); ctx.arc(160, yy, 5, 0, TAU); ctx.fill(); });
    dateLine(ctx, th, now, H - 20);
  },
};

// ── Anéis: progresso do dia, da hora e do minuto ───────────────────────────
const rings = {
  name: 'Anéis',
  draw(ctx, now, dt, os) {
    const th = os.theme; bg(ctx, th);
    const cx = 100, cy = 104;
    const s = now.getSeconds() + now.getMilliseconds() / 1000, m = now.getMinutes() + s / 60, h = now.getHours() + m / 60;
    [[h / 24, 82, th.acc], [m / 60, 64, th.pri], [s / 60, 46, th.txt]].forEach(([v, r, col]) => {
      ctx.lineCap = 'round'; ctx.lineWidth = 12;
      ctx.strokeStyle = alpha(col, 0.15); ctx.beginPath(); ctx.arc(cx, cy, r, 0, TAU); ctx.stroke();
      ctx.strokeStyle = col; ctx.beginPath(); ctx.arc(cx, cy, r, -Math.PI / 2, -Math.PI / 2 + v * TAU); ctx.stroke();
    });
    const t = hm(os, now);
    text(ctx, `${pad2(t.h)}:${pad2(t.m)}`, 250, 96, { size: 34, color: th.txt, align: 'center', font: 'sans' });
    text(ctx, `${Math.round((h / 24) * 100)}% do dia`, 250, 122, { size: 12, color: th.sub, align: 'center' });
    text(ctx, `${DIAS[now.getDay()]} ${pad2(now.getDate())}`, 250, 142, { size: 12, color: th.acc, align: 'center' });
  },
};

// ── Palavras: a hora escrita em português ──────────────────────────────────
const NUM = ['zero', 'uma', 'duas', 'três', 'quatro', 'cinco', 'seis', 'sete', 'oito', 'nove', 'dez', 'onze', 'doze'];
const MIN = { 5: 'cinco', 10: 'dez', 15: 'quinze', 20: 'vinte', 25: 'vinte e cinco', 30: 'meia' };
function hourWords(now) {
  let h = now.getHours() % 12, m = Math.round(now.getMinutes() / 5) * 5;
  if (m === 60) { m = 0; h = (h + 1) % 12; }
  let hh = h === 0 ? (now.getHours() >= 23 || now.getHours() < 1 ? 'meia-noite' : 'meio-dia') : NUM[h];
  if (m === 0) return h === 0 ? [hh] : [h === 1 ? 'é uma' : 'são ' + hh, 'em ponto'];
  if (m <= 30) return [h === 1 ? 'é uma' : (h === 0 ? 'é ' : 'são ') + hh, 'e ' + MIN[m]];
  const n = (h + 1) % 12, nh = n === 0 ? 'meio-dia' : NUM[n];
  return [MIN[60 - m] + ' para', (n === 1 ? 'a ' : n === 0 ? 'o ' : 'as ') + nh];
}
const words = {
  name: 'Palavras',
  last: '', t: 1,
  draw(ctx, now, dt, os) {
    const th = os.theme; bg(ctx, th);
    const lines = hourWords(now), key = lines.join('|');
    if (key !== this.last) { this.last = key; this.t = 0; }
    this.t = Math.min(1, this.t + dt * 1.5);
    lines.forEach((l, i) => {
      const k = clamp(this.t * 2 - i * 0.4, 0, 1);
      ctx.globalAlpha = k;
      text(ctx, l.toUpperCase(), W / 2, 86 + i * 40 + (1 - k) * 14, { size: l.length > 12 ? 24 : 30, color: i ? th.pri : th.txt, align: 'center', font: 'sans' });
    });
    ctx.globalAlpha = 1;
    dateLine(ctx, th, now);
  },
};

// ── Matriz: chuva de caracteres que forma a hora ───────────────────────────
const matrix = {
  name: 'Matriz',
  cols: null,
  draw(ctx, now, dt, os) {
    const th = os.theme;
    ctx.fillStyle = alpha(th.bgTop, 0.35); ctx.fillRect(0, 0, W, H);
    if (!this.cols) { this.cols = Array.from({ length: 40 }, () => ({ y: rnd(-200, 0), v: rnd(60, 160) })); ctx.fillStyle = th.bgTop; ctx.fillRect(0, 0, W, H); }
    ctx.font = '700 10px "JetBrains Mono", monospace'; ctx.textAlign = 'center';
    this.cols.forEach((c, i) => {
      c.y += c.v * dt; if (c.y > H + 40) { c.y = rnd(-80, 0); c.v = rnd(60, 160); }
      const ch = String.fromCharCode(0x30a0 + Math.floor(Math.random() * 96));
      ctx.fillStyle = '#fff'; ctx.fillText(ch, i * 8 + 4, c.y);
      ctx.fillStyle = alpha(th.pri, 0.8); ctx.fillText(String.fromCharCode(0x30a0 + Math.floor(Math.random() * 96)), i * 8 + 4, c.y - 10);
    });
    const t = hm(os, now);
    ctx.save(); ctx.shadowColor = th.pri; ctx.shadowBlur = 20;
    ctx.fillStyle = alpha(th.bgTop, 0.7); roundRect(ctx, 50, 72, 220, 70, 10); ctx.fill();
    text(ctx, `${pad2(t.h)}:${pad2(t.m)}`, W / 2, 128, { size: 54, color: th.pri, align: 'center', shadow: false });
    ctx.restore();
  },
};

// ── Partículas (novo): a hora feita de centenas de pontos que fogem do dedo ─
const particles = {
  name: 'Partículas',
  pts: [], key: '', ptr: null,
  build(str) {
    const c = document.createElement('canvas'); c.width = W; c.height = H;
    const g = c.getContext('2d');
    g.fillStyle = '#fff'; g.font = '700 96px "Space Grotesk", system-ui, sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle';
    g.fillText(str, W / 2, 100);
    const d = g.getImageData(0, 0, W, H).data, tg = [];
    for (let y = 0; y < H; y += 4) for (let x = 0; x < W; x += 4) if (d[(y * W + x) * 4 + 3] > 128) tg.push({ x, y });
    while (this.pts.length < tg.length) this.pts.push({ x: rnd(0, W), y: rnd(0, H), vx: 0, vy: 0, tx: 0, ty: 0 });
    this.pts.length = tg.length;
    tg.sort(() => Math.random() - 0.5).forEach((t, i) => { this.pts[i].tx = t.x; this.pts[i].ty = t.y; });
  },
  pointer(type, x, y) { this.ptr = type === 'up' ? null : { x, y }; if (type === 'down') { for (const p of this.pts) { const d = Math.hypot(p.x - x, p.y - y); if (d < 60) { p.vx += ((p.x - x) / d) * 400; p.vy += ((p.y - y) / d) * 400; } } audio.sfx('swipe'); } return true; },
  draw(ctx, now, dt, os) {
    const th = os.theme; bg(ctx, th);
    const t = hm(os, now), key = `${pad2(t.h)}:${pad2(t.m)}`;
    if (key !== this.key) { this.key = key; this.build(key); for (const p of this.pts) { p.vx += rnd(-200, 200); p.vy += rnd(-200, 200); } }
    const loud = audio.level;
    for (const p of this.pts) {
      p.vx += (p.tx - p.x) * 18 * dt; p.vy += (p.ty - p.y) * 18 * dt;
      if (this.ptr) { const dx = p.x - this.ptr.x, dy = p.y - this.ptr.y, d2 = dx * dx + dy * dy; if (d2 < 1600) { const f = (1600 - d2) / 1600 * 900 * dt; const d = Math.sqrt(d2) || 1; p.vx += (dx / d) * f; p.vy += (dy / d) * f; } }
      if (loud > 0.15) { p.vx += rnd(-1, 1) * loud * 120; p.vy += rnd(-1, 1) * loud * 120; }
      p.vx *= 0.88; p.vy *= 0.88; p.x += p.vx * dt; p.y += p.vy * dt;
      const sp = Math.min(1, Math.hypot(p.vx, p.vy) / 200);
      ctx.fillStyle = sp > 0.2 ? mix(th.pri, th.acc, sp) : th.pri;
      ctx.fillRect(p.x - 1.5, p.y - 1.5, 3, 3);
    }
    dateLine(ctx, th, now);
    text(ctx, 'arraste o dedo', W / 2, H - 2, { size: 9, color: alpha(th.sub, 0.6), align: 'center' });
  },
};

// ── Som (novo): os dígitos pulam com o que o microfone ouve ────────────────
const sound = {
  name: 'Som',
  bars: new Float32Array(32),
  draw(ctx, now, dt, os) {
    const th = os.theme; bg(ctx, th);
    const fb = audio.freqBuf;
    for (let i = 0; i < 32; i++) {
      const v = fb && audio.micOn ? fb[2 + i * 3] / 255 : (Math.sin(now / 300 + i * 0.5) * 0.5 + 0.5) * 0.25;
      this.bars[i] = Math.max(v, this.bars[i] - dt * 1.5);
      const h = this.bars[i] * 120, x = i * 10;
      const g = ctx.createLinearGradient(0, H - h, 0, H); g.addColorStop(0, th.acc); g.addColorStop(1, alpha(th.pri, 0.2));
      ctx.fillStyle = g; roundRect(ctx, x + 1, H - h, 8, h, 3); ctx.fill();
    }
    const t = hm(os, now), lvl = audio.level;
    const ds = [Math.floor(t.h / 10), t.h % 10, Math.floor(t.m / 10), t.m % 10], xs = [34, 94, 176, 236];
    ds.forEach((d, i) => { const b = (this.bars[4 + i * 6] || 0) * 18; drawSeg(ctx, xs[i], 30 - b, 50, 92, d, 10, th.txt, alpha(th.dim, 0.2)); });
    ctx.fillStyle = th.acc; [60, 92].forEach((y) => { ctx.beginPath(); ctx.arc(160, y, 5 + lvl * 4, 0, TAU); ctx.fill(); });
    if (!audio.micOn) text(ctx, 'ligue o microfone ↗', W / 2, 148, { size: 11, color: th.sub, align: 'center' });
  },
};

export const FACES = [neon, analog, orbit, retro, rings, words, matrix, particles, sound];
