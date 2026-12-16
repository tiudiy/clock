// life.js — a vida do operário fora do trabalho: rotina do dia, reações ao clima e à temperatura,
// e as roupas (versões do personagem). O builder.js chama estas funções; aqui fica só o "jeito de ser" dele.

import { TAU, clamp, lerp, rnd, irnd, pick, damp, alpha, text, roundRect } from './util.js';
import { audio } from './audio.js';

// Mesmas medidas do builder.js
const GY = 168, CW = 320;
const CRATE = { x0: 266, x1: 310, top: GY - 26, cx: 288 };
const BED_X = 196, PLANT_X = 304, SNOWMAN_X = 232, CHAIR_X = 150;

// ─── Roupas ─────────────────────────────────────────────────────────────────
// shirt/pants: cores do corpo ('acc' = cor de destaque do tema). hat: qual chapéu desenhar.
export const OUTFITS = [
  { id: 'operario', nome: 'Operário', shirt: '#f2f2f8', pants: 'acc', hat: 'hard' },
  { id: 'astronauta', nome: 'Astronauta', shirt: '#e8ecf4', pants: '#d0d6e2', hat: 'helmet' },
  { id: 'chef', nome: 'Chef', shirt: '#ffffff', pants: '#2a2a35', hat: 'chef' },
  { id: 'pirata', nome: 'Pirata', shirt: '#f4f4f4', pants: '#3a2a1a', hat: 'bandana', stripes: '#d83a3a', patch: true },
  { id: 'ninja', nome: 'Ninja', shirt: '#22222c', pants: '#22222c', hat: 'ninja', mask: true },
  { id: 'mago', nome: 'Mago', shirt: '#4a3aa8', pants: '#4a3aa8', hat: 'wizard', beard: '#e8e8f0' },
  { id: 'noel', nome: 'Papai Noel', shirt: '#d42a2a', pants: '#d42a2a', hat: 'santa', beard: '#ffffff', belt: true },
  { id: 'caipira', nome: 'Caipira', shirt: '#e85a3a', pants: '#3a5aa8', hat: 'straw', plaid: true },
];
// Roupa automática pela data: dezembro Noel, junho/julho festa junina, resto operário.
export function autoOutfit(now) {
  const mo = now.getMonth();
  if (mo === 11) return 6;
  if (mo === 5 || mo === 6) return 7;
  return 0;
}
export function outfitOf(B, now) {
  const o = B.os.outfit;
  return OUTFITS[o === 'auto' || o == null ? autoOutfit(now) : o] || OUTFITS[0];
}

export function drawHat(B, ctx, x, y, a, kind) {
  ctx.save(); ctx.translate(x, y); ctx.rotate(a);
  switch (kind) {
    case 'hard':
      ctx.fillStyle = '#ffc61e'; ctx.beginPath(); ctx.arc(0, 0, 6.5, Math.PI, 0); ctx.fill();
      ctx.fillRect(-8.5, -0.5, 17, 2.5); ctx.fillStyle = '#d99a00'; ctx.fillRect(-1, -6.5, 2, 6.5); break;
    case 'helmet':
      ctx.fillStyle = 'rgba(180,220,255,.35)'; ctx.strokeStyle = '#e8ecf4'; ctx.lineWidth = 1.6;
      ctx.beginPath(); ctx.arc(0, 3.5, 10, 0, TAU); ctx.fill(); ctx.stroke();
      ctx.fillStyle = 'rgba(255,255,255,.7)'; ctx.beginPath(); ctx.ellipse(-4, -1, 2, 3.5, -0.5, 0, TAU); ctx.fill();
      ctx.fillStyle = '#ff5c3a'; ctx.fillRect(-1, -8, 2, 3); break;
    case 'chef':
      ctx.fillStyle = '#ffffff'; ctx.fillRect(-5.5, -7, 11, 7);
      [-4, 0, 4].forEach((dx) => { ctx.beginPath(); ctx.arc(dx, -8, 4, 0, TAU); ctx.fill(); });
      ctx.strokeStyle = '#ccc'; ctx.lineWidth = 0.6; ctx.strokeRect(-5.5, -2, 11, 2); break;
    case 'bandana':
      ctx.fillStyle = '#d83a3a'; ctx.beginPath(); ctx.arc(0, 0.5, 6.6, Math.PI, 0); ctx.fill();
      ctx.beginPath(); ctx.moveTo(-6, 0); ctx.lineTo(-11, 3); ctx.lineTo(-9, -1); ctx.fill();
      ctx.fillStyle = '#fff'; [-3, 1, 4].forEach((dx) => ctx.fillRect(dx, -3, 1.2, 1.2)); break;
    case 'ninja':
      ctx.fillStyle = '#22222c'; ctx.beginPath(); ctx.arc(0, 3, 7.6, Math.PI, 0); ctx.fill();
      ctx.fillStyle = '#d83a3a'; ctx.fillRect(-7, 0, 14, 2);
      ctx.beginPath(); ctx.moveTo(-7, 1); ctx.lineTo(-13, -1 + Math.sin(performance.now() / 120) * 2); ctx.lineTo(-13, 3); ctx.fill(); break;
    case 'wizard':
      ctx.fillStyle = '#4a3aa8'; ctx.beginPath(); ctx.moveTo(-8, 1); ctx.lineTo(8, 1); ctx.lineTo(2, -16); ctx.closePath(); ctx.fill();
      ctx.fillStyle = '#ffd23c'; ctx.font = '6px sans-serif'; ctx.textAlign = 'center'; ctx.fillText('★', 0, -4); ctx.fillText('✦', 3, -10); break;
    case 'santa':
      ctx.fillStyle = '#d42a2a'; ctx.beginPath(); ctx.moveTo(-7, 0); ctx.quadraticCurveTo(0, -12, 10, -6); ctx.lineTo(6, 0); ctx.closePath(); ctx.fill();
      ctx.fillStyle = '#fff'; roundRect(ctx, -8, -1, 16, 3.4, 1.7); ctx.fill(); ctx.beginPath(); ctx.arc(10.5, -6, 2.4, 0, TAU); ctx.fill(); break;
    case 'straw':
      ctx.fillStyle = '#e8c45a'; ctx.beginPath(); ctx.ellipse(0, 0.5, 11, 2.6, 0, 0, TAU); ctx.fill();
      ctx.beginPath(); ctx.arc(0, 0, 5.6, Math.PI, 0); ctx.fill(); ctx.fillStyle = '#c84a2a'; ctx.fillRect(-5.6, -1.5, 11.2, 1.6); break;
    case 'nightcap':
      ctx.fillStyle = B.os.theme.acc; ctx.beginPath(); ctx.moveTo(-7, 0); ctx.quadraticCurveTo(2, -10, 12, 2); ctx.lineTo(5, 0); ctx.closePath(); ctx.fill();
      ctx.fillStyle = '#fff'; ctx.beginPath(); ctx.arc(12, 2, 2.2, 0, TAU); ctx.fill(); roundRect(ctx, -7.5, -1, 13, 3, 1.5); ctx.fill(); break;
    case 'sun':
      ctx.fillStyle = '#ff9a3a'; ctx.beginPath(); ctx.ellipse(0, 0.5, 9, 2.2, 0, 0, TAU); ctx.fill(); ctx.beginPath(); ctx.arc(0, 0, 5.4, Math.PI, 0); ctx.fill(); break;
  }
  ctx.restore();
}

// Detalhes do rosto e do corpo de cada roupa (depois da cabeça)
export function drawAccessories(B, ctx, o, hd, face, sh, hip, m) {
  const OUT = '#141420';
  if (o.beard) { ctx.fillStyle = o.beard; ctx.beginPath(); ctx.arc(hd.x + face * 1.5, hd.y + 3.5, 5, 0, Math.PI); ctx.fill(); ctx.beginPath(); ctx.arc(hd.x + face * 1.5, hd.y + 5, 3.5, 0, TAU); ctx.fill(); }
  if (o.patch) { ctx.fillStyle = OUT; ctx.beginPath(); ctx.arc(hd.x + face * 4, hd.y - 0.5, 1.9, 0, TAU); ctx.fill(); ctx.strokeStyle = OUT; ctx.lineWidth = 0.7; ctx.beginPath(); ctx.moveTo(hd.x - 6, hd.y - 4); ctx.lineTo(hd.x + 6, hd.y + 1); ctx.stroke(); }
  if (o.mask) { ctx.fillStyle = '#22222c'; ctx.fillRect(hd.x - 6, hd.y + 0.8, 12, 5); }
  if (o.belt) { ctx.fillStyle = OUT; ctx.fillRect(hip.x - 4, hip.y - 4, 8, 2); ctx.fillStyle = '#ffd23c'; ctx.fillRect(hip.x - 1, hip.y - 4, 2, 2); }
  if (o.stripes) { ctx.strokeStyle = o.stripes; ctx.lineWidth = 1; for (let k = 0.25; k < 0.9; k += 0.22) { const x = lerp(hip.x, sh.x, k), y = lerp(hip.y, sh.y, k); ctx.beginPath(); ctx.moveTo(x - 3, y); ctx.lineTo(x + 3, y); ctx.stroke(); } }
  if (o.plaid) { ctx.strokeStyle = 'rgba(255,240,200,.6)'; ctx.lineWidth = 0.6; for (let k = 0.5; k < 0.95; k += 0.18) { const x = lerp(hip.x, sh.x, k), y = lerp(hip.y, sh.y, k); ctx.beginPath(); ctx.moveTo(x - 3, y); ctx.lineTo(x + 3, y); ctx.stroke(); } }
  if (m.shades) { ctx.fillStyle = OUT; ctx.fillRect(hd.x + face * 2.2 - 4.4, hd.y - 1.8, 3.6, 2.4); ctx.fillRect(hd.x + face * 2.2 + 0.8, hd.y - 1.8, 3.6, 2.4); ctx.fillRect(hd.x + face * 2.2 - 1, hd.y - 1.2, 2, 0.8); }
  if (m.scarf) { ctx.fillStyle = '#d83a3a'; roundRect(ctx, sh.x - 4.5, sh.y - 2, 9, 3.4, 1.7); ctx.fill(); ctx.fillRect(sh.x - face * 2 - 1, sh.y, 2.4, 7); }
}

// ─── Mundo: cama, planta, poças, boneco de neve, cadeira de praia ───────────
export function initWorld(B) {
  B.bed = { p: 0 };            // 0 = enrolada, 1 = arrumada
  B.plant = { h: 6, water: 0 };
  B.puddles = [];
  B.snowman = { stage: 0 };
  B.chair = 0;
}

export function updateWorld(B, dt, now) {
  const m = B.m, wx = B.wx(), temp = B.os.tempOverride ?? B.os.temp ?? 24;
  // Planta cresce durante o dia e murcha um pouco à noite; regar dá um empurrão.
  const h = now.getHours() + now.getMinutes() / 60;
  const target = 6 + clamp((h - 6) / 12, 0, 1) * 8 + B.plant.water * 4;
  B.plant.h = damp(B.plant.h, target, 0.3, dt);
  B.plant.water = Math.max(0, B.plant.water - dt / 600);
  // Poças com chuva; secam com sol
  if (wx === 'rain' || wx === 'storm') {
    if (B.puddles.length < 3 && Math.random() < dt * 0.3) B.puddles.push({ x: rnd(20, 250), w: 0 });
    for (const p of B.puddles) p.w = Math.min(16, p.w + dt * 2);
  } else for (const p of B.puddles) p.w -= dt * 0.8;
  B.puddles = B.puddles.filter((p) => p.w > 0);
  if (wx !== 'snow' && B.snowman.stage > 0 && Math.random() < dt * 0.01) B.snowman.stage--;
  // Calor e frio aparecem no corpo
  m.hot = temp >= 30; m.cold = temp <= 14 || wx === 'snow';
  m.scarf = m.cold && !m.sleeping;
  if (m.hot && !m.sleeping && Math.random() < dt * 1.5) B.part('sweat', m.x + rnd(-5, 5), m.y - 44, rnd(-15, 15), -20, 0.7, '#8fd0ff', 200);
  if (m.cold && !m.sleeping && Math.random() < dt * 1.2) B.part('breath', m.x + m.face * 8, m.y - 36, m.face * 12, -6, 1, '#ffffff', -4);
  if (m.cold && !m.sleeping && !m.air && !m.moving) m.shiver = Math.sin(now / 40) * 0.6; else m.shiver = 0;
  B.chair = damp(B.chair, B.task?.what === 'relax' && B.task.ph ? 1 : 0, 4, dt);
}

export function drawWorld(B, ctx, now) {
  const th = B.os.theme;
  // Poças
  for (const p of B.puddles) { ctx.fillStyle = 'rgba(120,170,255,.35)'; ctx.beginPath(); ctx.ellipse(p.x, GY + 2, p.w, 2.2, 0, 0, TAU); ctx.fill(); ctx.fillStyle = 'rgba(255,255,255,.25)'; ctx.fillRect(p.x - p.w * 0.4, GY + 1.5, p.w * 0.3, 0.8); }
  // Planta no vaso em cima da caixa
  const pl = B.plant, px = PLANT_X, py = CRATE.top;
  ctx.strokeStyle = '#3aa85a'; ctx.lineWidth = 1.6; ctx.beginPath(); ctx.moveTo(px, py - 5); ctx.quadraticCurveTo(px + Math.sin(now / 900) * 2 + B.wind * 0.02, py - 5 - pl.h / 2, px + Math.sin(now / 700) * 1.5 + B.wind * 0.03, py - 5 - pl.h); ctx.stroke();
  ctx.fillStyle = '#4ac86a';
  for (let k = 1; k <= Math.floor(pl.h / 4); k++) { const y = py - 5 - k * 4, s = k % 2 ? 1 : -1; ctx.beginPath(); ctx.ellipse(px + s * 3, y, 3, 1.5, s * 0.5, 0, TAU); ctx.fill(); }
  if (pl.h > 12) { const fx = px + Math.sin(now / 700) * 1.5 + B.wind * 0.03, fy = py - 5 - pl.h; ctx.fillStyle = '#ff7ab0'; for (let k = 0; k < 5; k++) { const a = (k / 5) * TAU; ctx.beginPath(); ctx.arc(fx + Math.cos(a) * 2.2, fy + Math.sin(a) * 2.2, 1.6, 0, TAU); ctx.fill(); } ctx.fillStyle = '#ffd23c'; ctx.beginPath(); ctx.arc(fx, fy, 1.3, 0, TAU); ctx.fill(); }
  ctx.fillStyle = '#c8643a'; ctx.beginPath(); ctx.moveTo(px - 5, py - 6); ctx.lineTo(px + 5, py - 6); ctx.lineTo(px + 4, py); ctx.lineTo(px - 4, py); ctx.closePath(); ctx.fill();
  // Boneco de neve
  const s = B.snowman.stage;
  if (s > 0) {
    ctx.fillStyle = '#f4f8ff'; ctx.strokeStyle = 'rgba(0,0,0,.25)'; ctx.lineWidth = 0.8;
    ctx.beginPath(); ctx.arc(SNOWMAN_X, GY - 8, 8, 0, TAU); ctx.fill(); ctx.stroke();
    if (s > 1) { ctx.beginPath(); ctx.arc(SNOWMAN_X, GY - 21, 6, 0, TAU); ctx.fill(); ctx.stroke(); }
    if (s > 2) { ctx.beginPath(); ctx.arc(SNOWMAN_X, GY - 31, 4.5, 0, TAU); ctx.fill(); ctx.stroke(); ctx.fillStyle = '#141420'; ctx.fillRect(SNOWMAN_X - 2, GY - 32.5, 1.2, 1.2); ctx.fillRect(SNOWMAN_X + 1, GY - 32.5, 1.2, 1.2); ctx.fillStyle = '#ff8a2a'; ctx.beginPath(); ctx.moveTo(SNOWMAN_X, GY - 31); ctx.lineTo(SNOWMAN_X + 6, GY - 30); ctx.lineTo(SNOWMAN_X, GY - 29.5); ctx.fill(); }
    if (s > 3) { ctx.fillStyle = '#141420'; ctx.fillRect(SNOWMAN_X - 4, GY - 36, 8, 1.5); ctx.fillRect(SNOWMAN_X - 2.5, GY - 41, 5, 5); ctx.strokeStyle = '#6b4424'; ctx.lineWidth = 1; ctx.beginPath(); ctx.moveTo(SNOWMAN_X - 5, GY - 22); ctx.lineTo(SNOWMAN_X - 12, GY - 28); ctx.moveTo(SNOWMAN_X + 5, GY - 22); ctx.lineTo(SNOWMAN_X + 12, GY - 27); ctx.stroke(); ctx.fillStyle = '#d83a3a'; ctx.fillRect(SNOWMAN_X - 4, GY - 27, 8, 2); }
  }
  // Cadeira de praia (fim de semana)
  if (B.chair > 0.05) {
    ctx.globalAlpha = B.chair;
    const cx = CHAIR_X;
    ctx.strokeStyle = '#8a5a32'; ctx.lineWidth = 1.4; ctx.beginPath(); ctx.moveTo(cx - 10, GY); ctx.lineTo(cx + 6, GY - 10); ctx.moveTo(cx + 8, GY); ctx.lineTo(cx - 6, GY - 8); ctx.stroke();
    for (let k = 0; k < 4; k++) { ctx.fillStyle = k % 2 ? '#ffffff' : th.acc; ctx.beginPath(); ctx.moveTo(cx - 8 + k * 4, GY - 8); ctx.lineTo(cx - 4 + k * 4, GY - 8); ctx.lineTo(cx - 10 + k * 4 + 14, GY - 20); ctx.lineTo(cx - 14 + k * 4 + 14, GY - 20); ctx.closePath(); ctx.fill(); }
    ctx.globalAlpha = 1;
  }
  // Cama (aparece quando está arrumada)
  if (B.bed.p > 0.02) {
    const p = B.bed.p, w = 38 * p;
    ctx.fillStyle = '#5a6a9a'; roundRect(ctx, BED_X - 20, GY - 5, w, 5, 2); ctx.fill();
    ctx.fillStyle = '#e8ecf8'; roundRect(ctx, BED_X - 20, GY - 7, w, 3, 1.5); ctx.fill();
    if (p > 0.6) { ctx.fillStyle = '#ffffff'; roundRect(ctx, BED_X + 10, GY - 11, 9, 5, 2.5); ctx.fill(); }
    if (p < 0.98) { ctx.fillStyle = '#5a6a9a'; ctx.beginPath(); ctx.arc(BED_X - 20 + w, GY - 4, 4.5 * (1 - p) + 1, 0, TAU); ctx.fill(); }
  }
}

// Desenha o operário dormindo na cama, coberto, de touca.
export function drawSleeping(B, ctx, now, o) {
  const m = B.m, th = B.os.theme, OUT = '#141420', SKIN = '#ffd9b8';
  const inBed = B.bed.p > 0.9, x = inBed ? BED_X : m.x, y = inBed ? GY - 6 : m.y;
  const br = Math.sin(now / 700) * 0.8;
  if (!inBed) return false;
  // corpo sob o cobertor
  ctx.fillStyle = OUT; roundRect(ctx, x - 19, y - 9 - br, 30, 9 + br, 4.5); ctx.fill();
  ctx.fillStyle = th.acc; roundRect(ctx, x - 18, y - 8 - br, 28, 7.5 + br, 4); ctx.fill();
  ctx.strokeStyle = alpha('#ffffff', 0.35); ctx.lineWidth = 0.7;
  for (let k = 0; k < 4; k++) { ctx.beginPath(); ctx.moveTo(x - 14 + k * 7, y - 8 - br); ctx.lineTo(x - 14 + k * 7, y - 1); ctx.stroke(); }
  ctx.fillStyle = '#ffffff'; ctx.fillRect(x + 4, y - 8 - br, 6, 7.5 + br);
  // cabeça no travesseiro
  ctx.fillStyle = OUT; ctx.beginPath(); ctx.arc(x + 15, y - 8, 6.8, 0, TAU); ctx.fill();
  ctx.fillStyle = SKIN; ctx.beginPath(); ctx.arc(x + 15, y - 8, 5.5, 0, TAU); ctx.fill();
  ctx.strokeStyle = OUT; ctx.lineWidth = 0.9; ctx.beginPath(); ctx.arc(x + 14, y - 8, 1.2, 0, Math.PI); ctx.arc(x + 18, y - 8, 1.2, 0, Math.PI); ctx.stroke();
  drawHat(B, ctx, x + 14, y - 12, -0.3, 'nightcap');
  return true;
}

// ─── Rotina: o que ele faz em cada hora ─────────────────────────────────────
export const ROTINA = [
  { de: 6, ate: 7.5, o: 'Acorda, arruma a cama, toma café e faz polichinelo', acts: ['coffee', 'exercise'] },
  { de: 7.5, ate: 11.5, o: 'Trabalha: pole as barras, passeia, solta pipa', acts: [] },
  { de: 10, ate: 10.5, o: 'Pausa do café', acts: ['coffee'] },
  { de: 11.5, ate: 13.5, o: 'Almoça a marmita sentado na caixa', acts: ['lunch'] },
  { de: 13.5, ate: 16, o: 'Lê o jornal e toma um cafezinho', acts: ['paper', 'coffee'] },
  { de: 16, ate: 18, o: 'Varre o chão e deixa tudo arrumado', acts: ['sweep'] },
  { de: 18, ate: 19.5, o: 'Rega a planta em cima da caixa', acts: ['water'] },
  { de: 19.5, ate: 22.5, o: 'Toca violão e lê um livro', acts: ['guitar', 'book'] },
  { de: 22.5, ate: 30, o: 'Arruma a cama, põe a touca e dorme', acts: [] },
];

export const bedtime = (now) => { const h = now.getHours() + now.getMinutes() / 60; return h >= 22.5 || h < 6; };

export function pickIdle(B, now) {
  const wx = B.wx(), temp = B.os.tempOverride ?? B.os.temp ?? 24, r = Math.random();
  const h = now.getHours() + now.getMinutes() / 60, dow = now.getDay();
  // 1) clima manda primeiro
  if (wx === 'storm') return r < 0.6 ? { kind: 'idle', what: 'hide', t: rnd(4, 6) } : null;
  if (wx === 'rain') return r < 0.35 && B.puddles.length ? { kind: 'idle', what: 'puddle', t: 3, p: pick(B.puddles) } : null;
  if (wx === 'snow' && B.snowman.stage < 4 && r < 0.6) return { kind: 'idle', what: 'snowman', t: 3.5 };
  if (temp >= 30 && r < 0.5) return { kind: 'idle', what: pick(['icecream', 'fan']), t: rnd(4, 6) };
  if (temp <= 14 && r < 0.4) return { kind: 'idle', what: 'warm', t: rnd(3, 4) };
  // 2) fim de semana: cadeira de praia
  if ((dow === 0 || dow === 6) && h >= 9 && h < 17 && r < 0.45) return { kind: 'idle', what: 'relax', t: rnd(8, 12) };
  // 3) rotina do horário
  const slots = ROTINA.filter((s) => h >= s.de && h < s.ate && s.acts.length);
  if (slots.length && Math.random() < 0.7) {
    const what = pick(pick(slots).acts);
    const dur = { lunch: 14, coffee: 6, exercise: 5, paper: 8, sweep: 7, water: 5, guitar: 9, book: 8 }[what] ?? 5;
    return { kind: 'idle', what, t: dur };
  }
  return null;
}

// Cada atividade: devolve true quando acabou. m.prop diz qual objeto desenhar na mão.
export function runIdle(B, T, dt, now) {
  const m = B.m, th = B.os.theme;
  const sitAt = (x) => { if (!T.ph) { if (B.walk(x, dt)) T.ph = 1; return false; } m.sit = damp(m.sit, 1, 8, dt); return true; };
  switch (T.what) {
    case 'coffee': {
      if (!T.ph) { if (B.walk(T.x ?? (T.x = rnd(40, 240)), dt)) T.ph = 1; return false; }
      m.prop = 'mug'; T.s = (T.s ?? 0) + dt;
      const sip = (T.s % 2.2) > 1.6; m.propSip = sip;
      if (Math.random() < dt * 3) B.part('steam', m.x + m.face * (sip ? 6 : 10), m.y - (sip ? 40 : 30), rnd(-4, 4), -12, 1, '#ffffff', -6);
      if (T.t <= 0) { B.emote('☕', 1); return true; } return false;
    }
    case 'exercise': {
      T.s = (T.s ?? 0) + dt; const k = (Math.sin(T.s * 9) + 1) / 2;
      m.hands = [{ x: m.x - 6 - k * 6, y: m.y - 30 - k * 18 }, { x: m.x + 6 + k * 6, y: m.y - 30 - k * 18 }];
      m.legSpread = k * 5; if (k > 0.97 && !T.j) { T.j = 1; audio.sfx('step'); } if (k < 0.1) T.j = 0;
      if (T.t <= 0) { m.legSpread = 0; B.emote('💪', 1); return true; } return false;
    }
    case 'lunch': {
      if (!sitAt(CRATE.x0 - 12)) return false;
      m.face = -1; m.prop = 'lunch'; T.s = (T.s ?? 0) + dt;
      m.propBite = (T.s % 1.4) < 0.5;
      if (m.propBite && Math.random() < dt * 4) B.part('crumb', m.x - 6, m.y - 26, rnd(-15, 5), -10, 0.6, '#f4e0a0', 300);
      // passarinho vem buscar as migalhas
      const bd = B.birds.find((b) => b.st === 'away'); if (bd && T.s > 3 && !T.bird) { T.bird = 1; bd.t = 0; }
      if (T.t <= 0) { m.sit = 0; B.emote('😋', 1.4); audio.sfx('yay'); return true; } return false;
    }
    case 'letter': {
      // Chegou um aviso: ele vai até o meio e levanta a plaquinha com o ícone
      if (!T.ph) { if (B.walk(T.x ?? (T.x = 150), dt)) { T.ph = 1; audio.sfx('click'); } return false; }
      m.prop = 'letter'; m.propSrc = T.src; m.face = 1; m.look = 0;
      if (T.t <= 0) { m.prop = null; return true; } return false;
    }
    case 'paper': { if (!sitAt(T.x ?? (T.x = pick([60, 140, 220])))) return false; m.prop = 'paper'; m.look = 0; if (T.t <= 0) { m.sit = 0; return true; } return false; }
    case 'book': { if (!sitAt(T.x ?? (T.x = pick([60, 140, 220])))) return false; m.prop = 'book'; if (Math.random() < dt * 0.3) audio.sfx('click'); if (T.t <= 0) { m.sit = 0; return true; } return false; }
    case 'guitar': {
      if (!sitAt(T.x ?? (T.x = pick([60, 140, 220])))) return false;
      m.prop = 'guitar'; T.s = (T.s ?? 0) + dt; m.propStrum = Math.sin(T.s * 10);
      if (Math.random() < dt * 1.6) { B.part('note', m.x + rnd(-6, 10), m.y - 40, rnd(-8, 8), -26, 1.4, th.acc, -10); audio.tone(pick([262, 330, 392, 440, 523]), 0.35, { type: 'triangle', vol: 0.06 }); }
      if (T.t <= 0) { m.sit = 0; B.emote('♪', 1); return true; } return false;
    }
    case 'sweep': {
      T.s = (T.s ?? 0) + dt; m.prop = 'broom'; m.propSweep = Math.sin(T.s * 8);
      if (!T.dir) T.dir = 1;
      B.walk(m.x + T.dir * 20, dt, 26); if (m.x > 250) T.dir = -1; if (m.x < 20) T.dir = 1;
      if (Math.random() < dt * 6) B.dust(m.x + m.face * 12, GY, 1);
      if (T.t <= 0) { B.emote('✨', 1); return true; } return false;
    }
    case 'water': {
      if (!T.ph) { if (B.walk(CRATE.x1 - 22, dt)) T.ph = 1; return false; }
      m.face = 1; m.prop = 'can';
      if (Math.random() < dt * 14) B.part('splash', PLANT_X - 5, CRATE.top - 18, rnd(10, 30), rnd(-10, 10), 0.4, '#8fd0ff', 400);
      B.plant.water = Math.min(1, B.plant.water + dt * 0.3);
      if (T.t <= 0) { B.emote('🌱', 1.4); return true; } return false;
    }
    case 'icecream': {
      if (!T.ph) { if (B.walk(T.x ?? (T.x = rnd(40, 240)), dt)) T.ph = 1; return false; }
      m.prop = 'icecream'; m.shades = true; T.s = (T.s ?? 0) + dt; m.propSip = (T.s % 1.6) > 1.1;
      if (Math.random() < dt * 0.8) B.part('drip', m.x + m.face * 9, m.y - 30, 0, 10, 0.8, '#ff9ac8', 300);
      if (T.t <= 0) { m.shades = false; return true; } return false;
    }
    case 'fan': {
      m.shades = true; T.s = (T.s ?? 0) + dt; m.hands = [{ x: m.x + m.face * 8 + Math.sin(T.s * 22) * 3, y: m.y - 40 }, null];
      if (T.t <= 0) { m.shades = false; B.emote('🥵', 1); return true; } return false;
    }
    case 'warm': {
      T.s = (T.s ?? 0) + dt; const k = Math.sin(T.s * 20) * 2;
      m.hands = [{ x: m.x + m.face * 6 + k, y: m.y - 34 }, { x: m.x + m.face * 7 - k, y: m.y - 33 }];
      if (Math.random() < dt * 3) B.part('breath', m.x + m.face * 8, m.y - 36, m.face * 8, -4, 0.8, '#ffffff', -4);
      if (T.t <= 0) { B.emote('🥶', 1); return true; } return false;
    }
    case 'hide': {
      if (!T.ph) { if (B.walk(CRATE.x0 - 10, dt, 120)) T.ph = 1; return false; }
      m.face = 1; m.crouch = 1; m.shiverHard = 1;
      const hd = { x: m.x, y: m.y - 34 }; m.hands = [{ x: hd.x - 6, y: hd.y - 6 }, { x: hd.x + 6, y: hd.y - 6 }];
      if (T.t <= 0) { m.shiverHard = 0; return true; } return false;
    }
    case 'puddle': {
      if (!T.p) { if (!B.puddles.length) B.puddles.push({ x: rnd(40, 240), w: 12 }); T.p = pick(B.puddles); }
      const p = T.p; if (!B.puddles.includes(p)) return true;
      if (!T.ph) { if (B.walk(p.x, dt)) { T.ph = 1; m.vy = -220; m.air = true; audio.sfx('jump'); } return false; }
      if (T.ph === 1 && !m.air) { T.ph = 2; for (let k = 0; k < 14; k++) B.part('splash', p.x + rnd(-6, 6), GY, rnd(-60, 60), rnd(-120, -60), 0.6, '#8fd0ff', 400); audio.sfx('land'); B.emote('😆', 1.2); }
      if (T.ph === 2) { T.land = (T.land ?? 0) + dt; if (T.t > 0 && T.land > 0.7) { T.land = 0; T.ph = 1; m.vy = -220; m.air = true; audio.sfx('jump'); } }
      return T.ph === 2 && T.t <= 0;
    }
    case 'snowman': {
      if (!T.ph) { if (B.walk(SNOWMAN_X - 14, dt)) T.ph = 1; return false; }
      m.face = 1; T.s = (T.s ?? 0) + dt; m.crouch = 0.6; const k = Math.sin(T.s * 12) * 3;
      m.hands = [{ x: SNOWMAN_X - 6 + k, y: GY - 10 - B.snowman.stage * 6 }, { x: SNOWMAN_X - 4 - k, y: GY - 8 - B.snowman.stage * 6 }];
      if (Math.random() < dt * 5) B.part('splash', SNOWMAN_X - 4, GY - 12, rnd(-20, 20), -30, 0.4, '#ffffff', 300);
      T.g = (T.g ?? 0) + dt;
      if (T.g > 2.2 && B.snowman.stage < 4) { T.g = 0; B.snowman.stage++; B.emote(B.snowman.stage >= 4 ? '⛄' : '❄', 1.2); if (B.snowman.stage >= 4) { audio.sfx('yay'); T.t = Math.min(T.t, 1.5); } }
      return T.t <= 0;
    }
    case 'relax': {
      if (!T.ph) { if (B.walk(CHAIR_X + 2, dt)) T.ph = 1; return false; }
      m.face = 1; m.sit = damp(m.sit, 1.3, 6, dt); m.lean = -0.35; m.shades = true; m.prop = 'drink';
      if (T.t <= 0) { m.sit = 0; m.shades = false; m.lean = 0; return true; } return false;
    }
  }
  return true;
}

// Arrumar a cama e dormir; de manhã, dobrar a cama.
export function runBed(B, T, dt, now) {
  const m = B.m;
  T.t = (T.t ?? 0) + dt;
  if (!T.ph) { if (B.walk(BED_X - 26, dt, 50)) { T.ph = 1; T.t = 0; } return false; }
  if (T.ph === 1) { m.face = 1; m.crouch = 1; m.hands = [{ x: BED_X - 20 + B.bed.p * 38, y: GY - 6 }, { x: BED_X - 16 + B.bed.p * 38, y: GY - 6 }]; B.bed.p = Math.min(1, B.bed.p + dt * 0.8); if (B.bed.p >= 1) { T.ph = 2; T.t = 0; audio.sfx('swipe'); } return false; }
  if (T.ph === 2) { // afofa o travesseiro
    if (!T.w) { if (B.walk(BED_X + 2, dt, 40)) T.w = 1; return false; }
    m.crouch = 0.9; const k = Math.sin(T.t * 18) * 2; m.hands = [{ x: BED_X + 11 + k, y: GY - 10 }, { x: BED_X + 18 - k, y: GY - 10 }];
    if (T.t > 0.9) { T.ph = 3; T.t = 0; m.hatOn = true; B.emote('🥱', 1.2); } return false;
  }
  if (T.ph === 3) { m.sleeping = true; m.x = BED_X; T.ph = 4; return false; }
  // dormindo
  T.zt = (T.zt ?? 0) + dt;
  if (T.zt > 1.4) { T.zt = 0; B.part('z', BED_X + 20, GY - 22, rnd(4, 10), -16, 2.4, '#bcd', 0); }
  if (!bedtime(now) && B.forceNight !== true) { m.sleeping = false; B.task = { kind: 'wakeup' }; return false; }
  return !m.sleeping;
}

export function runWakeup(B, T, dt) {
  const m = B.m;
  T.t = (T.t ?? 0) + dt;
  if (T.t < 1.6) { const k = Math.sin((T.t / 1.6) * Math.PI); m.hands = [{ x: m.x - 4, y: m.y - 40 - k * 16 }, { x: m.x + 4, y: m.y - 40 - k * 16 }]; if (T.t < 0.1) B.emote('🥱', 1.4); return false; }
  m.crouch = 1; m.face = 1; m.hands = [{ x: BED_X - 20 + B.bed.p * 38, y: GY - 6 }, { x: BED_X - 16 + B.bed.p * 38, y: GY - 6 }];
  B.bed.p = Math.max(0, B.bed.p - dt * 0.9);
  if (B.bed.p <= 0) { B.emote('☀', 1.4); return true; }
  return false;
}

// Objeto na mão
const SRC_COL = { agenda: ['#ffb020', '◷'], alarme: ['#ff5a5a', '⏰'], email: ['#4f8cff', '@'], whatsapp: ['#25d366', '✆'], chat: ['#e8508a', '✉'], aviso: ['#b58cff', '!'] };
export function drawProp(B, ctx, m, hands, sh, hd) {
  const th = B.os.theme, OUT = '#141420';
  const h = hands[1] || hands[0];
  switch (m.prop) {
    case 'letter': {
      const S = SRC_COL[m.propSrc] || SRC_COL.aviso, bob = Math.sin(performance.now() / 160) * 1.2;
      const x = hd.x, y = hd.y - 22 + bob;
      ctx.strokeStyle = '#8a5a32'; ctx.lineWidth = 1.5; ctx.beginPath(); ctx.moveTo(x, y + 7); ctx.lineTo(x, hd.y - 4); ctx.stroke();
      ctx.fillStyle = S[0]; roundRect(ctx, x - 12, y - 8, 24, 16, 3); ctx.fill(); ctx.strokeStyle = OUT; ctx.lineWidth = 1; roundRect(ctx, x - 12, y - 8, 24, 16, 3); ctx.stroke();
      text(ctx, S[1], x, y + 4.5, { size: 11, color: '#fff', align: 'center', font: 'sans', shadow: false });
      m.hands = null; hands[0] = { x: x - 3, y: hd.y - 6 + bob }; hands[1] = { x: x + 3, y: hd.y - 8 + bob };
      break;
    }
    case 'mug': { const x = m.propSip ? hd.x + m.face * 6 : h.x, y = m.propSip ? hd.y + 3 : h.y - 3; ctx.fillStyle = OUT; roundRect(ctx, x - 3.5, y - 4, 7, 7, 1.5); ctx.fill(); ctx.fillStyle = '#ffffff'; roundRect(ctx, x - 2.6, y - 3, 5.2, 5.4, 1); ctx.fill(); ctx.fillStyle = '#6b3a1a'; ctx.fillRect(x - 2.6, y - 3, 5.2, 1.4); ctx.strokeStyle = '#ffffff'; ctx.lineWidth = 1; ctx.beginPath(); ctx.arc(x + m.face * 3.6, y - 0.5, 1.6, 0, TAU); ctx.stroke(); break; }
    case 'lunch': {
      const x = m.x - 8, y = m.y - 16;
      ctx.fillStyle = '#b8c0cc'; roundRect(ctx, x - 7, y - 1, 14, 6, 1.5); ctx.fill();
      ctx.fillStyle = '#9aa2ae'; ctx.save(); ctx.translate(x - 7, y - 1); ctx.rotate(-1.1); ctx.fillRect(0, -1, 14, 1.6); ctx.restore();
      ctx.fillStyle = '#ffffff'; ctx.fillRect(x - 6, y, 6, 3); ctx.fillStyle = '#6b3a1a'; ctx.fillRect(x, y, 3, 3); ctx.fillStyle = '#4ac86a'; ctx.fillRect(x + 3, y, 3, 3);
      const fy = m.propBite ? hd.y + 3 : y - 2, fx = m.propBite ? hd.x - 5 : x + 2;
      ctx.strokeStyle = '#ddd'; ctx.lineWidth = 1; ctx.beginPath(); ctx.moveTo(fx, fy); ctx.lineTo(fx + 4, fy + 4); ctx.stroke();
      m.hands = null; hands[1] = { x: fx + 4, y: fy + 4 }; break;
    }
    case 'paper': { const x = hd.x + m.face * 5, y = hd.y + 4; ctx.fillStyle = '#f4f2ea'; ctx.fillRect(x - 9, y - 8, 18, 13); ctx.fillStyle = '#9a9a9a'; for (let k = 0; k < 4; k++) ctx.fillRect(x - 7, y - 6 + k * 3, k === 0 ? 14 : 10, 1); ctx.fillStyle = OUT; ctx.fillRect(x + 2, y - 6, 4, 4); break; }
    case 'book': { const x = hd.x + m.face * 6, y = hd.y + 7; ctx.fillStyle = th.acc; ctx.fillRect(x - 6, y - 4, 12, 7); ctx.fillStyle = '#fffaf0'; ctx.fillRect(x - 5.4, y - 3.6, 5, 6); ctx.fillRect(x + 0.4, y - 3.6, 5, 6); break; }
    case 'guitar': {
      const x = m.x + m.face * 2, y = m.y - 17;
      ctx.save(); ctx.translate(x, y); ctx.rotate(-0.5 * m.face);
      ctx.fillStyle = '#b8652a'; ctx.beginPath(); ctx.ellipse(0, 0, 6, 4.5, 0, 0, TAU); ctx.fill(); ctx.beginPath(); ctx.ellipse(5, 0, 4, 3.5, 0, 0, TAU); ctx.fill();
      ctx.fillStyle = OUT; ctx.beginPath(); ctx.arc(2, 0, 1.5, 0, TAU); ctx.fill(); ctx.fillStyle = '#6b3a1a'; ctx.fillRect(8, -1, 14, 2); ctx.restore();
      hands[0] = { x: x + m.face * 12, y: y - 7 }; hands[1] = { x: x + m.propStrum * 2, y: y + 1 }; break;
    }
    case 'broom': { const x = h.x, y = h.y, bx = m.x + m.face * (12 + m.propSweep * 4); ctx.strokeStyle = '#8a5a32'; ctx.lineWidth = 1.4; ctx.beginPath(); ctx.moveTo(x - m.face * 3, y - 6); ctx.lineTo(bx, GY - 4); ctx.stroke(); ctx.fillStyle = '#e8c45a'; ctx.beginPath(); ctx.moveTo(bx - 4, GY - 4); ctx.lineTo(bx + 4, GY - 4); ctx.lineTo(bx + 6, GY); ctx.lineTo(bx - 6, GY); ctx.fill(); hands[0] = { x: x - m.face * 3, y: y - 6 }; break; }
    case 'can': { const x = h.x + 4, y = h.y - 2; ctx.fillStyle = '#3aa85a'; roundRect(ctx, x - 4, y - 3, 8, 6, 1.5); ctx.fill(); ctx.strokeStyle = '#3aa85a'; ctx.lineWidth = 1.4; ctx.beginPath(); ctx.moveTo(x + 4, y - 1); ctx.lineTo(x + 10, y - 6); ctx.stroke(); hands[1] = { x: x - 4, y: y - 3 }; break; }
    case 'icecream': { const x = m.propSip ? hd.x + m.face * 7 : h.x, y = m.propSip ? hd.y + 2 : h.y - 4; ctx.fillStyle = '#e8b45a'; ctx.beginPath(); ctx.moveTo(x - 2.6, y); ctx.lineTo(x + 2.6, y); ctx.lineTo(x, y + 7); ctx.fill(); ctx.fillStyle = '#ff9ac8'; ctx.beginPath(); ctx.arc(x, y - 1, 3.2, 0, TAU); ctx.fill(); if (m.propSip) hands[1] = { x, y: y + 5 }; break; }
    case 'drink': { const x = h.x, y = h.y - 4; ctx.fillStyle = 'rgba(255,200,80,.9)'; ctx.fillRect(x - 2, y - 4, 4, 6); ctx.strokeStyle = '#ff5c8a'; ctx.lineWidth = 0.8; ctx.beginPath(); ctx.moveTo(x, y - 4); ctx.lineTo(x + 2, y - 8); ctx.stroke(); break; }
  }
}

export function drawParticle(ctx, p, k) {
  switch (p.k) {
    case 'sweat': case 'drip': ctx.fillStyle = p.col; ctx.globalAlpha = k; ctx.beginPath(); ctx.arc(p.x, p.y, 1.2, 0, TAU); ctx.fill(); return true;
    case 'breath': case 'steam': ctx.fillStyle = p.col; ctx.globalAlpha = k * 0.5; ctx.beginPath(); ctx.arc(p.x, p.y, 1.5 + (1 - k) * 3, 0, TAU); ctx.fill(); return true;
    case 'crumb': ctx.fillStyle = p.col; ctx.globalAlpha = k; ctx.fillRect(p.x, p.y, 1.2, 1.2); return true;
  }
  return false;
}
