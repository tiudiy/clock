// os.js — o "sistema operacional" do relógio: tela 320x240, barra de status, páginas,
// gestos de toque (tocar, tocar 2x, segurar, deslizar) e as estatísticas de "linhas alteradas".
// Na placa real isso roda no ESP32-S3; aqui roda num <canvas> com a mesma lógica.

import { THEMES, TAU, clamp, lerp, rnd, damp, alpha, mix, text, roundRect, pad2, DIAS, MESES, Emitter, ease } from './util.js';
import { Builder } from './builder.js';
import { FACES } from './faces.js';
import { audio } from './audio.js';
import { Games } from './games.js';
import { Agenda } from './agenda.js';
import { OUTFITS } from './life.js';
import { sunTimes, moonPhase, moonName, moonLit, fmtH } from './sun.js';

export const SW = 320, SH = 240, SB = 24, CH = SH - SB;
const SCALE = 2;

export class OS extends Emitter {
  constructor() {
    super();
    this.canvas = document.createElement('canvas');
    this.canvas.width = SW * SCALE; this.canvas.height = SH * SCALE;
    this.ctx = this.canvas.getContext('2d', { willReadFrequently: true });
    this.themeIdx = 0;
    this.h24 = true;
    this.face = 0;               // 0 = Construtor, 1.. = FACES
    this.page = 0;
    this.prevPage = 0;
    this.slide = 1;              // 0..1 animação de troca de página
    this.slideDir = 1;
    this.timeOffset = 0;         // ms somados ao relógio real (para demonstrações)
    this.timeOverride = null;    // função que devolve um Date (rolagem da página)
    this.brightness = 1;
    this.message = '';
    this.temp = null;
    this.lat = -23.55; this.lon = -46.63; this.city = 'São Paulo';
    this.builder = new Builder(this);
    this.buttons = [];
    this.statsOn = false;
    this.stats = { rows: 0, bytes: 0, fps: 0 };
    this.prevRows = null;
    this.rowHeat = new Float32Array(SH);
    this.alarm = null;           // { t, level, snoozed }
    this.ptr = null;
    this.tapCount = 0;
    this.tapTimer = null;
    this.holdTimer = null;
    this.ripples = [];
    this.focus = { run: false, left: 25 * 60, work: true, done: 0 };
    this.timer = { run: false, left: 0, total: 0, ring: 0 };
    this.sw = { run: false, t: 0, laps: [] };
    this.breathe = { t: 0, pat: 0 };
    this.outfit = 'auto';
    this.tempOverride = null;
    this.games = new Games(this);
    this.agenda = new Agenda(this);
    this.weather = this.demoWeather();
    this._fpsT = 0; this._fpsN = 0;
    this.updateSun();
    this.PAGES = [
      { name: 'RELÓGIO', hint: 'toque: acenar · 2x: 12/24h · deslize ↕: mostrador', draw: (c, n, dt) => this.pgClock(c, n, dt) },
      { name: 'CLIMA', hint: 'toque: atualizar', draw: (c, n, dt) => this.pgWeather(c, n, dt) },
      { name: 'CÉU', hint: 'sol e lua da sua cidade', draw: (c, n, dt) => this.pgSky(c, n, dt) },
      { name: 'FOCO', hint: 'toque: iniciar · 2x: zerar', draw: (c, n, dt) => this.pgFocus(c, n, dt) },
      { name: 'TIMER', hint: 'toque nos botões', draw: (c, n, dt) => this.pgTimer(c, n, dt) },
      { name: 'CRONÔMETRO', hint: 'toque: iniciar · 2x: volta', draw: (c, n, dt) => this.pgStopwatch(c, n, dt) },
      { name: 'RESPIRAR', hint: 'siga o círculo · sopre para expirar', draw: (c, n, dt) => this.pgBreathe(c, n, dt) },
      { name: 'JOGOS', hint: 'escolha um jogo · microfone ou toque', draw: (c, n, dt) => this.games.draw(c, n, dt) },
      { name: 'AJUSTES', hint: 'toque para mudar', draw: (c, n, dt) => this.pgSettings(c, n, dt) },
      { name: 'AGENDA', hint: 'próximos compromissos e avisos', draw: (c, n) => this.agenda.page(c, n, SW, CH, this.theme, this) },
    ];
    // Microfone → reações
    audio.on('clap', (n) => this.onClap(n));
    audio.on('blow', (s) => { if (this.page === 0 && this.face === 0) this.builder.onBlow(s); if (this.page === 6) this.breathe.blow = 1; });
    audio.on('loud', () => { if (this.page === 0 && this.face === 0) this.builder.onLoud(); });
  }

  get theme() { return THEMES[this.themeIdx]; }
  now() { return this.timeOverride ? this.timeOverride() : new Date(Date.now() + this.timeOffset); }
  setTheme(i) { this.themeIdx = (i + THEMES.length) % THEMES.length; this.emit('theme', this.theme, this.themeIdx); }
  setFace(i) { this.face = (i + FACES.length + 1) % (FACES.length + 1); this.emit('face', this.face); }
  faceName(i = this.face) { return i === 0 ? 'Construtor' : FACES[i - 1].name; }
  get faceCount() { return FACES.length + 1; }

  goPage(p, dir) {
    p = (p + this.PAGES.length) % this.PAGES.length;
    if (p === this.page) return;
    this.prevPage = this.page; this.page = p; this.slide = 0;
    this.slideDir = dir ?? (p > this.prevPage ? 1 : -1);
    audio.sfx('page');
    this.emit('page', p);
  }

  updateSun() {
    const d = new Date();
    const s = sunTimes(d, this.lat, this.lon);
    this.sun = { ...s, phase: moonPhase(d) };
  }

  demoWeather() {
    const hrs = Array.from({ length: 12 }, (_, i) => ({ t: 22 + Math.sin(i / 3) * 4 + rnd(-1, 1), p: clamp(Math.sin(i / 2 + 1) * 60, 0, 100), c: i % 5 === 3 ? 'rain' : i % 4 === 0 ? 'cloud' : 'clear' }));
    return { now: 24, feels: 26, hum: 62, wind: 9, code: 'clear', hrs, days: [['SEG', 27, 18, 'clear'], ['TER', 25, 17, 'cloud'], ['QUA', 22, 16, 'rain'], ['QUI', 26, 18, 'clear']], demo: true };
  }

  async fetchWeather() {
    // Open-Meteo: gratuito, sem chave. O firmware usa a mesma API (CC BY 4.0).
    const url = `https://api.open-meteo.com/v1/forecast?latitude=${this.lat.toFixed(2)}&longitude=${this.lon.toFixed(2)}&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,wind_speed_10m&hourly=temperature_2m,precipitation_probability,weather_code&daily=temperature_2m_max,temperature_2m_min,weather_code&forecast_days=4&timezone=auto`;
    const r = await fetch(url); const j = await r.json();
    const kind = (c) => (c >= 95 ? 'storm' : c >= 71 && c <= 86 ? 'snow' : c >= 51 ? 'rain' : c >= 2 ? 'cloud' : 'clear');
    const h0 = new Date().getHours();
    this.weather = {
      now: Math.round(j.current.temperature_2m), feels: Math.round(j.current.apparent_temperature), hum: j.current.relative_humidity_2m, wind: Math.round(j.current.wind_speed_10m), code: kind(j.current.weather_code),
      hrs: Array.from({ length: 12 }, (_, i) => ({ t: j.hourly.temperature_2m[h0 + i], p: j.hourly.precipitation_probability[h0 + i] ?? 0, c: kind(j.hourly.weather_code[h0 + i]) })),
      days: j.daily.time.map((d, i) => [DIAS[new Date(d + 'T12:00').getDay()], Math.round(j.daily.temperature_2m_max[i]), Math.round(j.daily.temperature_2m_min[i]), kind(j.daily.weather_code[i])]),
      demo: false,
    };
    this.temp = this.weather.now;
    const c = this.weather.code;
    this.builder.realWeather = c === 'cloud' ? 'clear' : c;
    this.emit('weather', this.weather);
  }

  // ─── Entrada ──────────────────────────────────────────────────────────────
  // x,y em pixels lógicos da tela (0..320, 0..240)
  pointer(type, x, y) {
    if (type === 'down') {
      audio.setEnabled && audio.ctx && audio.ctx.state === 'suspended' && audio.ctx.resume();
      this.ripples.push({ x, y, t: 0 }); this.lastX = x; this.lastY = y - SB;
      if (this.alarm) { this.snooze(); return; }
      if (this.agenda.cur && y < SB + 58) { this.agenda.dismiss(); return; }
      this.ptr = { x0: x, y0: y, x, y, t0: performance.now(), consumed: false, moved: false };
      if (y > SB && this.slide >= 1) {
        const handler = this.contentPointer();
        if (handler && handler('down', x, y - SB)) { this.ptr.consumed = true; return; }
      }
      clearTimeout(this.holdTimer);
      this.holdTimer = setTimeout(() => { if (this.ptr && !this.ptr.moved && !this.ptr.consumed) { this.ptr.consumed = true; this.hold(); } }, 650);
      return;
    }
    if (!this.ptr) return;
    if (type === 'move') {
      this.ptr.x = x; this.ptr.y = y;
      if (Math.hypot(x - this.ptr.x0, y - this.ptr.y0) > 8) this.ptr.moved = true;
      if (this.ptr.consumed) { const h = this.contentPointer(); h && h('move', x, y - SB); }
      return;
    }
    if (type === 'up') {
      clearTimeout(this.holdTimer);
      const p = this.ptr; this.ptr = null;
      if (p.consumed) { const h = this.contentPointer(); h && h('up', x, y - SB); return; }
      const dx = x - p.x0, dy = y - p.y0;
      if (Math.abs(dx) > 40 && Math.abs(dx) > Math.abs(dy)) { this.goPage(this.page + (dx < 0 ? 1 : -1), dx < 0 ? 1 : -1); audio.sfx('swipe'); return; }
      if (Math.abs(dy) > 40 && this.page === 0) { this.setFace(this.face + (dy < 0 ? 1 : -1)); audio.sfx('swipe'); return; }
      if (p.moved) return;
      // Botões na tela
      const b = this.buttons.find((b) => x >= b.x && x <= b.x + b.w && y - SB >= b.y && y - SB <= b.y + b.h);
      if (b) { b.fn(); audio.sfx('tap'); b.flash = 1; return; }
      this.tapCount++;
      clearTimeout(this.tapTimer);
      this.tapTimer = setTimeout(() => { const n = this.tapCount; this.tapCount = 0; this.tap(n); }, 260);
    }
  }

  contentPointer() {
    if (this.page === 0 && this.face === 0) return (t, x, y) => this.builder.pointer(t, x, y);
    if (this.page === 0 && this.face > 0 && FACES[this.face - 1].pointer) return (t, x, y) => FACES[this.face - 1].pointer(t, x, y);
    if (this.page === 7) return (t, x, y) => this.games.pointer(t, x, y);
    return null;
  }

  // Gestos de "um botão só" (também usados pelo botão físico simulado)
  tap(n = 1) {
    audio.sfx('tap');
    this.emit('gesture', n === 1 ? 'tap' : n === 2 ? 'double' : 'triple');
    if (this.alarm) return this.snooze();
    const p = this.page;
    if (n >= 3) { if (p === 0) this.setFace(this.face + 1); return; }
    if (p === 0) { if (n === 2) { this.h24 = !this.h24; this.emit('h24', this.h24); } else if (this.face === 0) this.builder.tap(); return; }
    if (p === 1) { this.fetchWeather().catch(() => {}); return; }
    if (p === 3) { if (n === 2) { this.focus.run = false; this.focus.left = 25 * 60; this.focus.work = true; } else this.focus.run = !this.focus.run; return; }
    if (p === 4) { if (this.timer.ring) { this.timer.ring = 0; return; } if (n === 2) { this.timer.left += 300; this.timer.total = this.timer.left; } else this.timer.run = !this.timer.run && this.timer.left > 0; return; }
    if (p === 5) { if (n === 2) { if (this.sw.run) this.sw.laps.unshift(this.sw.t); else { this.sw.t = 0; this.sw.laps = []; } } else this.sw.run = !this.sw.run; this.emit('stopwatch', this.sw.run); return; }
    if (p === 6) { this.breathe.pat = (this.breathe.pat + 1) % 3; this.breathe.t = 0; return; }
    if (p === 7) { this.games.tap(); return; }
    if (p === 8) { this.setTheme(this.themeIdx + 1); return; }
  }
  hold() { this.emit('gesture', 'hold'); audio.sfx('swipe'); this.goPage(this.page + 1, 1); }

  onClap(n) {
    this.emit('clap', n);
    if (this.alarm) return this.snooze();
    if (this.agenda.cur) return this.agenda.dismiss();
    if (this.page === 0 && this.face === 0) this.builder.onClap(n);
    else if (this.page === 7) this.games.clap();
    else if (this.page === 5 && n >= 2) { this.sw.run = !this.sw.run; }
  }

  // ─── Alarme ───────────────────────────────────────────────────────────────
  ring() { this.alarm = { t: 0, level: 0 }; this._beepT = 0; this.emit('alarm', true); }
  snooze() { if (!this.alarm) return; this.alarm = null; audio.sfx('done'); this.builder.emote('♪', 1.5); this.emit('alarm', false); }

  // ─── Laço principal ───────────────────────────────────────────────────────
  update(dt) {
    dt = Math.min(dt, 0.05);
    const now = this.now();
    audio.updateMic(dt);
    this.builder.update(dt, now);
    this.agenda.update(dt, now);
    if (this.slide < 1) this.slide = Math.min(1, this.slide + dt * 3.2);
    // Apps rodando em segundo plano
    if (this.focus.run) { this.focus.left -= dt; if (this.focus.left <= 0) { this.focus.work = !this.focus.work; if (this.focus.work) this.focus.done++; this.focus.left = (this.focus.work ? 25 : 5) * 60; audio.sfx('done'); } }
    if (this.timer.run) { this.timer.left -= dt; if (this.timer.left <= 0) { this.timer.left = 0; this.timer.run = false; this.timer.ring = 1; audio.sfx('done'); } }
    if (this.sw.run) this.sw.t += dt;
    if (this.alarm) { this.alarm.t += dt; this.alarm.level = clamp(this.alarm.t / 12, 0, 1); this._beepT -= dt; if (this._beepT <= 0) { this._beepT = 1.1; audio.alarmBeep(this.alarm.level); } }
    this.ripples = this.ripples.filter((r) => (r.t += dt) < 0.5);
    this._fpsT += dt; this._fpsN++;
    if (this._fpsT > 0.5) { this.stats.fps = Math.round(this._fpsN / this._fpsT); this._fpsT = 0; this._fpsN = 0; }
    this.render(dt, now);
  }

  render(dt, now) {
    const c = this.ctx, th = this.theme;
    c.setTransform(SCALE, 0, 0, SCALE, 0, 0);
    this.buttons = [];
    // Conteúdo (com deslize entre páginas)
    c.save(); c.beginPath(); c.rect(0, SB, SW, CH); c.clip();
    if (this.slide < 1) {
      const k = ease.inOutCubic(this.slide), off = SW * this.slideDir;
      c.save(); c.translate(-off * k, SB); this.PAGES[this.prevPage].draw(c, now, dt); c.restore();
      this.buttons = [];
      c.save(); c.translate(off * (1 - k), SB); this.PAGES[this.page].draw(c, now, dt); c.restore();
    } else {
      c.save(); c.translate(0, SB); this.PAGES[this.page].draw(c, now, dt); c.restore();
    }
    c.restore();
    this.drawStatus(c, now);
    this.agenda.draw(c, SW, SB, th);
    if (this.alarm) this.drawAlarm(c, now);
    // Toques: ondinhas onde o dedo encostou
    for (const r of this.ripples) { c.strokeStyle = `rgba(255,255,255,${0.6 * (1 - r.t / 0.5)})`; c.lineWidth = 2; c.beginPath(); c.arc(r.x, r.y, 4 + r.t * 40, 0, TAU); c.stroke(); }
    if (this.brightness < 1) { c.fillStyle = `rgba(0,0,0,${1 - this.brightness})`; c.fillRect(0, 0, SW, SH); }
    if (this.statsOn) this.measure();
  }

  drawStatus(c, now) {
    const th = this.theme;
    c.fillStyle = mix(th.bgTop, '#000000', 0.35); c.fillRect(0, 0, SW, SB);
    c.fillStyle = alpha(th.pri, 0.25); c.fillRect(0, SB - 1, SW, 1);
    const h = this.h24 ? now.getHours() : now.getHours() % 12 || 12;
    text(c, `${pad2(h)}:${pad2(now.getMinutes())}`, 8, 16, { size: 12, color: th.txt });
    this.agenda.drawBell(c, 58, th);
    text(c, this.PAGES[this.page].name, SW / 2, 13, { size: 11, color: th.pri, align: 'center' });
    // pontos das páginas
    const n = this.PAGES.length, x0 = SW / 2 - (n - 1) * 4;
    for (let i = 0; i < n; i++) { c.fillStyle = i === this.page ? th.acc : alpha(th.sub, 0.4); c.fillRect(x0 + i * 8 - (i === this.page ? 2 : 1), 18, i === this.page ? 4 : 2, 2); }
    // microfone, wi-fi e bateria
    let x = SW - 10;
    c.strokeStyle = th.sub; c.lineWidth = 1; c.strokeRect(x - 16, 7, 16, 9); c.fillStyle = th.sub; c.fillRect(x, 9.5, 1.5, 4);
    c.fillStyle = th.pri; c.fillRect(x - 14.5, 8.5, 11, 6);
    x -= 26;
    for (let i = 0; i < 3; i++) { c.strokeStyle = alpha(th.sub, 0.9); c.beginPath(); c.arc(x, 16, 3 + i * 3, -Math.PI * 0.75, -Math.PI * 0.25); c.stroke(); }
    if (audio.micOn) {
      x -= 18;
      const l = audio.level;
      c.fillStyle = l > 0.05 ? th.acc : th.sub; roundRect(c, x - 2, 5, 5, 8, 2.5); c.fill();
      c.strokeStyle = c.fillStyle; c.beginPath(); c.arc(x + 0.5, 10, 5, 0.1 * Math.PI, 0.9 * Math.PI); c.stroke();
      c.fillStyle = th.acc; c.fillRect(x + 6, 16 - l * 12, 2, l * 12);
    }
  }

  drawAlarm(c, now) {
    const th = this.theme, a = this.alarm, pulse = (Math.sin(a.t * 6) + 1) / 2;
    c.fillStyle = `rgba(0,0,0,.65)`; c.fillRect(0, 0, SW, SH);
    const g = c.createRadialGradient(SW / 2, SH / 2, 10, SW / 2, SH / 2, 160);
    g.addColorStop(0, alpha(th.acc, 0.25 + pulse * 0.3 * a.level)); g.addColorStop(1, 'rgba(0,0,0,0)');
    c.fillStyle = g; c.fillRect(0, 0, SW, SH);
    text(c, '⏰', SW / 2 + Math.sin(a.t * 40) * 3 * a.level, 82, { size: 34, align: 'center', font: 'sans' });
    text(c, `${pad2(now.getHours())}:${pad2(now.getMinutes())}`, SW / 2, 140, { size: 46, color: th.txt, align: 'center', font: 'sans' });
    if (a.label) text(c, a.label, SW / 2, 104, { size: 14, color: th.acc, align: 'center', font: 'sans' });
    text(c, 'toque na tela ou bata palma', SW / 2, 172, { size: 12, color: th.sub, align: 'center' });
    c.fillStyle = alpha(th.pri, 0.3); c.fillRect(60, 190, 200, 6); c.fillStyle = th.pri; c.fillRect(60, 190, 200 * a.level, 6);
    text(c, 'volume', SW / 2, 212, { size: 10, color: th.sub, align: 'center' });
  }

  // Mede quantas linhas mudaram desde o último quadro — é assim que o firmware economiza o barramento SPI.
  measure() {
    const img = this.ctx.getImageData(0, 0, this.canvas.width, this.canvas.height).data;
    const W4 = this.canvas.width * 4;
    const rows = new Uint32Array(SH);
    for (let y = 0; y < SH; y++) {
      const off = y * SCALE * W4; let h = 2166136261;
      for (let i = 0; i < W4; i += 8) { h ^= img[off + i] | (img[off + i + 1] << 8) | (img[off + i + 2] << 16); h = Math.imul(h, 16777619); }
      rows[y] = h >>> 0;
    }
    let changed = 0;
    if (this.prevRows) for (let y = 0; y < SH; y++) { const ch = rows[y] !== this.prevRows[y]; if (ch) changed++; this.rowHeat[y] = ch ? 1 : this.rowHeat[y] * 0.85; }
    this.prevRows = rows;
    this.stats.rows = changed;
    this.stats.bytes = changed * SW * 2;
  }

  // ─── Páginas ──────────────────────────────────────────────────────────────
  btn(c, x, y, w, h, label, fn, { primary = false } = {}) {
    const th = this.theme;
    c.fillStyle = primary ? th.pri : alpha(th.cardHi, 0.9); roundRect(c, x, y, w, h, 8); c.fill();
    text(c, label, x + w / 2, y + h / 2 + 4, { size: 12, color: primary ? '#000' : th.txt, align: 'center', shadow: !primary });
    this.buttons.push({ x, y, w, h, fn });
  }

  pgClock(c, now, dt) {
    if (this.face === 0) this.builder.draw(c, now);
    else FACES[this.face - 1].draw(c, now, dt, this);
  }

  icon(c, kind, x, y, s, t) {
    const th = this.theme;
    if (kind === 'clear') {
      c.save(); c.translate(x, y); c.rotate(t / 3000); c.strokeStyle = '#ffd860'; c.lineWidth = 2 * s;
      for (let i = 0; i < 8; i++) { const a = (i / 8) * TAU; c.beginPath(); c.moveTo(Math.cos(a) * 12 * s, Math.sin(a) * 12 * s); c.lineTo(Math.cos(a) * 16 * s, Math.sin(a) * 16 * s); c.stroke(); }
      c.restore(); c.fillStyle = '#ffd860'; c.beginPath(); c.arc(x, y, 9 * s, 0, TAU); c.fill(); return;
    }
    const cloud = (cx, cy, col) => { c.fillStyle = col; [[-8, 2, 7], [0, -3, 9], [9, 2, 7]].forEach(([dx, dy, r]) => { c.beginPath(); c.arc(cx + dx * s, cy + dy * s, r * s, 0, TAU); c.fill(); }); c.fillRect(cx - 8 * s, cy + 2 * s, 17 * s, 7 * s); };
    if (kind === 'cloud') { this.icon(c, 'clear', x + 7 * s, y - 6 * s, s * 0.6, t); cloud(x + Math.sin(t / 900) * 2 * s, y, '#d8e0ee'); return; }
    cloud(x, y - 3 * s, kind === 'storm' ? '#7a8090' : '#b8c4d8');
    if (kind === 'rain' || kind === 'storm') { c.strokeStyle = '#7ab8ff'; c.lineWidth = 1.5 * s; for (let i = 0; i < 3; i++) { const k = ((t / 400 + i / 3) % 1); c.globalAlpha = 1 - k; c.beginPath(); c.moveTo(x + (i - 1) * 7 * s, y + 8 * s + k * 10 * s); c.lineTo(x + (i - 1) * 7 * s - 2 * s, y + 12 * s + k * 10 * s); c.stroke(); } c.globalAlpha = 1; }
    if (kind === 'storm' && (t / 150) % 12 < 1) { c.fillStyle = '#ffe14a'; c.beginPath(); c.moveTo(x, y + 4 * s); c.lineTo(x - 4 * s, y + 13 * s); c.lineTo(x, y + 12 * s); c.lineTo(x - 3 * s, y + 20 * s); c.lineTo(x + 5 * s, y + 9 * s); c.lineTo(x + 1 * s, y + 10 * s); c.fill(); }
    if (kind === 'snow') { c.fillStyle = '#fff'; for (let i = 0; i < 3; i++) { const k = ((t / 1200 + i / 3) % 1); c.beginPath(); c.arc(x + (i - 1) * 7 * s + Math.sin(t / 300 + i) * 2, y + 8 * s + k * 10 * s, 1.6 * s, 0, TAU); c.fill(); } }
    void th;
  }

  pgWeather(c, now, dt) {
    const th = this.theme, w = this.weather, t = performance.now();
    this.bgFill(c);
    this.icon(c, w.code, 52, 52, 1.8, t);
    text(c, `${w.now}°`, 100, 66, { size: 44, color: th.txt, font: 'sans' });
    text(c, `sensação ${w.feels}° · umidade ${w.hum}% · vento ${w.wind} km/h`, 100, 84, { size: 10, color: th.sub });
    text(c, w.demo ? `${this.city} · exemplo` : this.city, 100, 26, { size: 10, color: th.acc });
    // Próximas 12 horas
    const max = Math.max(...w.hrs.map((h) => h.t)), min = Math.min(...w.hrs.map((h) => h.t));
    c.beginPath();
    w.hrs.forEach((h, i) => { const x = 18 + i * 26, y = 140 - ((h.t - min) / (max - min || 1)) * 30; c.fillStyle = alpha(th.pri, h.p / 160); c.fillRect(x - 8, 150 - h.p * 0.3, 16, h.p * 0.3); i ? c.lineTo(x, y) : c.moveTo(x, y); });
    c.strokeStyle = th.pri; c.lineWidth = 2; c.stroke();
    w.hrs.forEach((h, i) => { if (i % 3 === 0) { const x = 18 + i * 26; text(c, `${Math.round(h.t)}°`, x, 104, { size: 9, color: th.txt, align: 'center' }); text(c, `${pad2((now.getHours() + i) % 24)}h`, x, 162, { size: 9, color: th.sub, align: 'center' }); } });
    w.days.forEach((d, i) => { const x = 40 + i * 80; this.icon(c, d[3], x - 14, 190, 0.6, t + i * 300); text(c, d[0], x + 2, 186, { size: 10, color: th.sub }); text(c, `${d[1]}°/${d[2]}°`, x + 2, 200, { size: 10, color: th.txt }); });
  }

  bgFill(c) { const th = this.theme, g = c.createLinearGradient(0, 0, 0, CH); g.addColorStop(0, th.bgTop); g.addColorStop(1, th.bgBot); c.fillStyle = g; c.fillRect(0, 0, SW, CH); }

  pgSky(c, now) {
    const th = this.theme, s = this.sun; this.bgFill(c);
    const h = now.getHours() + now.getMinutes() / 60;
    const cx = SW / 2, base = 120, R = 110;
    c.strokeStyle = alpha(th.sub, 0.35); c.setLineDash([3, 4]); c.beginPath(); c.arc(cx, base, R, Math.PI, 0); c.stroke(); c.setLineDash([]);
    c.fillStyle = alpha(th.dim, 0.6); c.fillRect(20, base, SW - 40, 1);
    const f = clamp((h - s.rise) / (s.set - s.rise), 0, 1), a = Math.PI + f * Math.PI;
    const up = h > s.rise && h < s.set;
    const sx = cx + Math.cos(a) * R, sy = base + Math.sin(a) * R;
    if (up) { const g = c.createRadialGradient(sx, sy, 2, sx, sy, 26); g.addColorStop(0, 'rgba(255,216,96,.7)'); g.addColorStop(1, 'rgba(255,216,96,0)'); c.fillStyle = g; c.fillRect(sx - 30, sy - 30, 60, 60); }
    c.fillStyle = up ? '#ffd860' : alpha('#ffd860', 0.3); c.beginPath(); c.arc(up ? sx : cx - R, up ? sy : base, 8, 0, TAU); c.fill();
    text(c, `↑ ${fmtH(s.rise)}`, 22, base + 18, { size: 12, color: th.txt });
    text(c, `${fmtH(s.set)} ↓`, SW - 22, base + 18, { size: 12, color: th.txt, align: 'right' });
    const len = s.set - s.rise;
    text(c, `luz do dia ${Math.floor(len)}h ${pad2(Math.round((len % 1) * 60))}m`, cx, base + 18, { size: 11, color: th.sub, align: 'center' });
    // Lua
    const p = s.phase, mx = 60, my = 180;
    c.fillStyle = '#2a3040'; c.beginPath(); c.arc(mx, my, 16, 0, TAU); c.fill();
    const k = Math.cos(p * TAU), waxing = p < 0.5;
    c.fillStyle = '#eef2ff'; c.beginPath(); c.arc(mx, my, 16, -Math.PI / 2, Math.PI / 2, !waxing); c.ellipse(mx, my, Math.abs(k) * 16, 16, 0, Math.PI / 2, -Math.PI / 2, (k > 0) === waxing); c.fill();
    text(c, moonName(p), 90, 178, { size: 13, color: th.txt });
    text(c, `${moonLit(p)}% iluminada · ${this.city}`, 90, 194, { size: 10, color: th.sub });
  }

  ring2(c, cx, cy, r, v, col, w = 10) {
    c.lineCap = 'round'; c.lineWidth = w; c.strokeStyle = alpha(col, 0.15); c.beginPath(); c.arc(cx, cy, r, 0, TAU); c.stroke();
    c.strokeStyle = col; c.beginPath(); c.arc(cx, cy, r, -Math.PI / 2, -Math.PI / 2 + v * TAU); c.stroke();
  }

  pgFocus(c) {
    const th = this.theme, f = this.focus; this.bgFill(c);
    const total = (f.work ? 25 : 5) * 60, v = 1 - f.left / total;
    this.ring2(c, 96, 104, 70, v, f.work ? th.pri : th.acc, 12);
    text(c, `${pad2(Math.floor(f.left / 60))}:${pad2(Math.floor(f.left % 60))}`, 96, 112, { size: 28, color: th.txt, align: 'center', font: 'sans' });
    text(c, f.work ? 'FOCO' : 'PAUSA', 96, 134, { size: 11, color: f.work ? th.pri : th.acc, align: 'center' });
    text(c, 'hoje', 240, 60, { size: 11, color: th.sub, align: 'center' });
    for (let i = 0; i < 8; i++) { c.fillStyle = i < f.done ? th.pri : alpha(th.dim, 0.6); c.beginPath(); c.arc(204 + (i % 4) * 24, 84 + Math.floor(i / 4) * 24, 8, 0, TAU); c.fill(); }
    this.btn(c, 196, 150, 90, 34, f.run ? 'pausar' : 'iniciar', () => (f.run = !f.run), { primary: true });
  }

  pgTimer(c) {
    const th = this.theme, t = this.timer; this.bgFill(c);
    const v = t.total ? t.left / t.total : 0;
    this.ring2(c, SW / 2, 74, 52, v, t.ring ? th.acc : th.pri, 9);
    if (t.ring && Math.floor(performance.now() / 250) % 2) { c.fillStyle = alpha(th.acc, 0.2); c.fillRect(0, 0, SW, CH); }
    text(c, `${pad2(Math.floor(t.left / 60))}:${pad2(Math.ceil(t.left % 60) % 60)}`, SW / 2, 84, { size: 28, color: th.txt, align: 'center', font: 'sans' });
    const add = (s) => () => { t.left += s; t.total = Math.max(t.total, t.left); t.ring = 0; };
    this.btn(c, 14, 148, 66, 32, '+1 min', add(60));
    this.btn(c, 86, 148, 66, 32, '+5 min', add(300));
    this.btn(c, 158, 148, 66, 32, 'zerar', () => { t.left = 0; t.total = 0; t.run = false; t.ring = 0; });
    this.btn(c, 230, 148, 76, 32, t.run ? 'pausar' : 'iniciar', () => { t.run = !t.run && t.left > 0; t.ring = 0; }, { primary: true });
  }

  pgStopwatch(c) {
    const th = this.theme, s = this.sw; this.bgFill(c);
    const t = s.t, cs = Math.floor((t % 1) * 100);
    text(c, `${pad2(Math.floor(t / 60))}:${pad2(Math.floor(t % 60))}`, 120, 76, { size: 46, color: th.txt, align: 'center', font: 'sans' });
    text(c, `.${pad2(cs)}`, 196, 76, { size: 22, color: th.pri });
    const a = (t % 60) / 60 * TAU - Math.PI / 2;
    c.strokeStyle = alpha(th.pri, 0.2); c.lineWidth = 2; c.beginPath(); c.arc(270, 60, 30, 0, TAU); c.stroke();
    c.strokeStyle = th.acc; c.beginPath(); c.moveTo(270, 60); c.lineTo(270 + Math.cos(a) * 26, 60 + Math.sin(a) * 26); c.stroke();
    s.laps.slice(0, 3).forEach((l, i) => text(c, `volta ${s.laps.length - i}   ${pad2(Math.floor(l / 60))}:${pad2(Math.floor(l % 60))}.${pad2(Math.floor((l % 1) * 100))}`, 20, 112 + i * 16, { size: 11, color: i ? th.sub : th.txt }));
    this.btn(c, 196, 150, 50, 34, 'volta', () => { if (s.run) s.laps.unshift(s.t); else { s.t = 0; s.laps = []; } });
    this.btn(c, 252, 150, 56, 34, s.run ? 'parar' : 'iniciar', () => (s.run = !s.run), { primary: true });
  }

  pgBreathe(c, now, dt) {
    const th = this.theme, b = this.breathe; this.bgFill(c);
    const pats = [[4, 4, 4, 4, 'quadrada 4-4-4-4'], [4, 7, 8, 0, '4-7-8 relaxar'], [5, 0, 5, 0, 'coerente 5-5']];
    const p = pats[b.pat], total = p[0] + p[1] + p[2] + p[3];
    b.t = (b.t + dt) % total;
    let ph, k, t = b.t;
    if (t < p[0]) { ph = 'inspire'; k = t / p[0]; }
    else if ((t -= p[0]) < p[1]) { ph = 'segure'; k = 1; }
    else if ((t -= p[1]) < p[2]) { ph = 'expire'; k = 1 - t / p[2]; }
    else { ph = 'segure'; k = 0; }
    const r = 30 + ease.inOutCubic(k) * 50;
    const g = c.createRadialGradient(SW / 2, 100, 4, SW / 2, 100, r); g.addColorStop(0, alpha(th.acc, 0.7)); g.addColorStop(1, alpha(th.pri, 0.15));
    c.fillStyle = g; c.beginPath(); c.arc(SW / 2, 100, r, 0, TAU); c.fill();
    c.strokeStyle = th.pri; c.lineWidth = 2; c.stroke();
    // Expirar soprando no microfone: anel acende
    b.blow = Math.max(0, (b.blow || 0) - dt * 2);
    if (b.blow > 0 && ph === 'expire') { c.strokeStyle = alpha('#ffffff', b.blow); c.lineWidth = 4; c.beginPath(); c.arc(SW / 2, 100, r + 8, 0, TAU); c.stroke(); }
    text(c, ph.toUpperCase(), SW / 2, 106, { size: 18, color: th.txt, align: 'center', font: 'sans' });
    text(c, p[4] + ' · toque p/ trocar', SW / 2, 204, { size: 10, color: th.sub, align: 'center' });
  }

  pgSettings(c) {
    const th = this.theme; this.bgFill(c);
    text(c, 'TEMA', 16, 24, { size: 10, color: th.sub });
    THEMES.forEach((t, i) => {
      const x = 16 + i * 42, y = 32;
      c.fillStyle = t.bgBot; roundRect(c, x, y, 36, 36, 8); c.fill();
      c.fillStyle = t.pri; c.beginPath(); c.arc(x + 13, y + 18, 7, 0, TAU); c.fill();
      c.fillStyle = t.acc; c.beginPath(); c.arc(x + 24, y + 18, 5, 0, TAU); c.fill();
      if (i === this.themeIdx) { c.strokeStyle = '#fff'; c.lineWidth = 2; roundRect(c, x - 1, y - 1, 38, 38, 9); c.stroke(); }
      this.buttons.push({ x, y, w: 36, h: 36, fn: () => this.setTheme(i) });
    });
    text(c, `tema: ${th.name}`, 16, 86, { size: 11, color: th.txt });
    const row = (y, label, val, fn) => { text(c, label, 16, y + 20, { size: 12, color: th.txt }); this.btn(c, 210, y + 4, 94, 26, val, fn, { primary: val === 'ligado' || val === '24h' }); };
    const oName = this.outfit === 'auto' ? 'auto' : OUTFITS[this.outfit].nome;
    row(186, 'Personagem', oName, () => { this.outfit = this.outfit === 'auto' ? 0 : this.outfit + 1 >= OUTFITS.length ? 'auto' : this.outfit + 1; this.emit('outfit', this.outfit); });
    row(96, 'Formato da hora', this.h24 ? '24h' : '12h', () => { this.h24 = !this.h24; this.emit('h24', this.h24); });
    row(126, 'Som (alto-falante)', audio.enabled ? 'ligado' : 'desligado', () => audio.setEnabled(!audio.enabled));
    row(156, 'Microfone', audio.micOn ? 'ligado' : 'desligado', () => this.emit('mic-request'));
  }
}
