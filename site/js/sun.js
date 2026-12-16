// sun.js — nascer e pôr do sol e fase da lua, as mesmas contas que o chip faz.
// Algoritmo do NOAA simplificado (precisão de ~1 minuto), sem internet.

const rad = Math.PI / 180;

export function sunTimes(date, lat, lon) {
  const tz = -date.getTimezoneOffset() / 60;
  const start = new Date(date.getFullYear(), 0, 0);
  const N = Math.floor((date - start) / 86400000);
  const g = (2 * Math.PI / 365) * (N - 1);
  const eqt = 229.18 * (0.000075 + 0.001868 * Math.cos(g) - 0.032077 * Math.sin(g) - 0.014615 * Math.cos(2 * g) - 0.040849 * Math.sin(2 * g));
  const decl = 0.006918 - 0.399912 * Math.cos(g) + 0.070257 * Math.sin(g) - 0.006758 * Math.cos(2 * g) + 0.000907 * Math.sin(2 * g) - 0.002697 * Math.cos(3 * g) + 0.00148 * Math.sin(3 * g);
  const cosH = (Math.cos(90.833 * rad) / (Math.cos(lat * rad) * Math.cos(decl))) - Math.tan(lat * rad) * Math.tan(decl);
  if (cosH > 1) return { rise: 12, set: 12, polar: 'noite' };
  if (cosH < -1) return { rise: 0, set: 24, polar: 'dia' };
  const ha = Math.acos(cosH) / rad;
  const noon = 720 - 4 * lon - eqt + tz * 60;
  return { rise: (noon - 4 * ha) / 60, set: (noon + 4 * ha) / 60, noon: noon / 60 };
}

// Fase da lua: 0 = nova, 0,5 = cheia. Ciclo sinódico a partir de uma lua nova conhecida.
export function moonPhase(date) {
  const ref = Date.UTC(2000, 0, 6, 18, 14);
  const syn = 29.530588853;
  const days = (date.getTime() - ref) / 86400000;
  return ((days % syn) + syn) % syn / syn;
}
export function moonName(p) {
  if (p < 0.03 || p > 0.97) return 'Lua nova';
  if (p < 0.22) return 'Crescente';
  if (p < 0.28) return 'Quarto crescente';
  if (p < 0.47) return 'Crescente gibosa';
  if (p < 0.53) return 'Lua cheia';
  if (p < 0.72) return 'Minguante gibosa';
  if (p < 0.78) return 'Quarto minguante';
  return 'Minguante';
}
export const moonLit = (p) => Math.round((1 - Math.cos(p * 2 * Math.PI)) / 2 * 100);
export const fmtH = (h) => { h = ((h % 24) + 24) % 24; const hh = Math.floor(h), mm = Math.round((h - hh) * 60); return `${String(mm === 60 ? hh + 1 : hh).padStart(2, '0')}:${String(mm % 60).padStart(2, '0')}`; };
