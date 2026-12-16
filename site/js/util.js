// util.js — temas, matemática e utilidades compartilhadas por todos os módulos.

// Sete temas, herdados da tabela de cores do firmware Sulphon (s_core.h) e convertidos para CSS.
export const THEMES = [
  { name: 'Aurora', bgTop: '#060a1e', bgBot: '#16062c', card: '#181e3e', cardHi: '#2c3460', pri: '#00dcff', acc: '#c878ff', txt: '#ffffff', sub: '#96a5cd', dim: '#3c466e', led: '#19aaff' },
  { name: 'Brasa', bgTop: '#160604', bgBot: '#2c0c06', card: '#3a1a14', cardHi: '#5c2a1e', pri: '#ff7a28', acc: '#ffd65a', txt: '#ffffff', sub: '#d7ac96', dim: '#683e32', led: '#ff3200' },
  { name: 'Menta', bgTop: '#021412', bgBot: '#04221a', card: '#0e342c', cardHi: '#1a5244', pri: '#28f0aa', acc: '#b4ff5a', txt: '#ffffff', sub: '#96d0c0', dim: '#325c52', led: '#1eff5a' },
  { name: 'Sakura', bgTop: '#1c0816', bgBot: '#2a0c24', card: '#421c36', cardHi: '#662e52', pri: '#ff70b6', acc: '#8ccdff', txt: '#ffffff', sub: '#deacca', dim: '#663e5c', led: '#ff2878' },
  { name: 'Mono', bgTop: '#08080a', bgBot: '#16161a', card: '#24242a', cardHi: '#3e3e48', pri: '#ececf2', acc: '#ffb63c', txt: '#ffffff', sub: '#9898a2', dim: '#484852', led: '#aa968c' },
  { name: 'Solar', bgTop: '#000006', bgBot: '#040414', card: '#121226', cardHi: '#262642', pri: '#ffc61e', acc: '#46c0ff', txt: '#ffffff', sub: '#8e98c0', dim: '#323858', led: '#ff6e00' },
  { name: 'Oceano', bgTop: '#000c1c', bgBot: '#001e34', card: '#082846', cardHi: '#104068', pri: '#3cc8ff', acc: '#00ffc8', txt: '#ffffff', sub: '#8cbedc', dim: '#28506e', led: '#0a96ff' },
];

export const TAU = Math.PI * 2;
export const clamp = (v, a, b) => (v < a ? a : v > b ? b : v);
export const lerp = (a, b, t) => a + (b - a) * t;
export const rnd = (a, b) => a + Math.random() * (b - a);
export const irnd = (a, b) => Math.floor(rnd(a, b + 1));
export const pick = (arr) => arr[Math.floor(Math.random() * arr.length)];
export const ease = {
  outCubic: (t) => 1 - Math.pow(1 - t, 3),
  inOutCubic: (t) => (t < 0.5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2),
  outBack: (t) => { const c = 1.70158; return 1 + (c + 1) * Math.pow(t - 1, 3) + c * Math.pow(t - 1, 2); },
  outElastic: (t) => (t === 0 || t === 1 ? t : Math.pow(2, -10 * t) * Math.sin((t * 10 - 0.75) * (TAU / 3)) + 1),
};
// Aproxima um valor de um alvo de forma independente da taxa de quadros.
export const damp = (a, b, k, dt) => lerp(a, b, 1 - Math.exp(-k * dt));

// Segmentos de 7 barras: bit0 = a (topo) ... bit6 = g (meio). Mesma tabela do firmware.
export const SEG_MASK = [0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f];

export const DIAS = ['DOM', 'SEG', 'TER', 'QUA', 'QUI', 'SEX', 'SÁB'];
export const MESES = ['JAN', 'FEV', 'MAR', 'ABR', 'MAI', 'JUN', 'JUL', 'AGO', 'SET', 'OUT', 'NOV', 'DEZ'];
export const pad2 = (n) => String(n).padStart(2, '0');

// Mistura duas cores hex: t=0 -> a, t=1 -> b.
export function mix(a, b, t) {
  const pa = parseInt(a.slice(1), 16), pb = parseInt(b.slice(1), 16);
  const r = Math.round(lerp((pa >> 16) & 255, (pb >> 16) & 255, t));
  const g = Math.round(lerp((pa >> 8) & 255, (pb >> 8) & 255, t));
  const bl = Math.round(lerp(pa & 255, pb & 255, t));
  return `rgb(${r},${g},${bl})`;
}
export function alpha(hex, a) {
  const p = parseInt(hex.slice(1), 16);
  return `rgba(${(p >> 16) & 255},${(p >> 8) & 255},${p & 255},${a})`;
}

// Desenha um "dígito de 7 segmentos" genérico (usado por várias faces).
export function drawSeg(ctx, x, y, w, h, digit, th, on, off) {
  const m = SEG_MASK[digit] ?? 0;
  const segs = [
    [x + th / 2, y, w - th, th], [x + w - th, y + th / 2, th, h / 2 - th / 2], [x + w - th, y + h / 2, th, h / 2 - th / 2],
    [x + th / 2, y + h - th, w - th, th], [x, y + h / 2, th, h / 2 - th / 2], [x, y + th / 2, th, h / 2 - th / 2],
    [x + th / 2, y + h / 2 - th / 2, w - th, th],
  ];
  segs.forEach((s, i) => {
    const lit = (m >> i) & 1;
    if (!lit && !off) return;
    ctx.fillStyle = lit ? on : off;
    roundRect(ctx, s[0], s[1], s[2], s[3], th / 2);
    ctx.fill();
  });
}

export function roundRect(ctx, x, y, w, h, r) {
  r = Math.min(r, w / 2, h / 2);
  ctx.beginPath();
  ctx.moveTo(x + r, y);
  ctx.arcTo(x + w, y, x + w, y + h, r);
  ctx.arcTo(x + w, y + h, x, y + h, r);
  ctx.arcTo(x, y + h, x, y, r);
  ctx.arcTo(x, y, x + w, y, r);
  ctx.closePath();
}

// Texto com sombra escura, legível sobre qualquer fundo.
export function text(ctx, s, x, y, { size = 10, color = '#fff', align = 'left', weight = 700, font = 'mono', base = 'alphabetic', shadow = true } = {}) {
  ctx.font = `${weight} ${size}px ${font === 'mono' ? '"JetBrains Mono", ui-monospace, Menlo, Consolas, monospace' : '"Space Grotesk", system-ui, sans-serif'}`;
  ctx.textAlign = align;
  ctx.textBaseline = base;
  if (shadow) { ctx.fillStyle = 'rgba(0,0,0,.55)'; ctx.fillText(s, x + 1, y + 1); }
  ctx.fillStyle = color;
  ctx.fillText(s, x, y);
}

// Pequeno emissor de eventos.
export class Emitter {
  constructor() { this.l = {}; }
  on(e, f) { (this.l[e] ||= []).push(f); return () => (this.l[e] = this.l[e].filter((x) => x !== f)); }
  emit(e, ...a) { (this.l[e] || []).forEach((f) => f(...a)); }
}

export const prefersReducedMotion = () => window.matchMedia('(prefers-reduced-motion: reduce)').matches;
