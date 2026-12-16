// agenda.js — pequena agenda, alarmes e central de avisos do relógio.
//
// Três jeitos de um aviso chegar:
//  1. Eventos e alarmes salvos no próprio relógio (painel do site ou da placa).
//  2. Um calendário em formato iCal (.ics): Google Agenda, Outlook, iCloud. O relógio baixa e avisa antes.
//  3. Um tópico do ntfy.sh: qualquer coisa que faça um pedido HTTP ou mande um e-mail vira aviso na tela
//     (e-mail, WhatsApp pelo celular Android, Zapier, IFTTT, Home Assistant, um script).
//
// Na placa a lógica é a mesma: os eventos ficam na memória (NVS), o .ics é baixado a cada 15 minutos
// e o ntfy é lido como um fluxo JSON (https://ntfy.sh/<tópico>/json).

import { TAU, clamp, alpha, text, roundRect, pad2, ease } from './util.js';
import { audio } from './audio.js';

export const SRC = {
  agenda: { nome: 'Agenda', cor: '#ffb020', g: '◷' },
  alarme: { nome: 'Alarme', cor: '#ff5a5a', g: '⏰' },
  email: { nome: 'E-mail', cor: '#4f8cff', g: '@' },
  whatsapp: { nome: 'WhatsApp', cor: '#25d366', g: '✆' },
  chat: { nome: 'Mensagem', cor: '#e8508a', g: '✉' },
  aviso: { nome: 'Aviso', cor: '#b58cff', g: '!' },
};
export const srcOf = (k) => SRC[k] || SRC.aviso;

const DIAS_UTEIS = [1, 2, 3, 4, 5];
const DEMO = [
  { title: 'Daily da equipe', hm: '09:30', days: DIAS_UTEIS, lead: 5, kind: 'evento' },
  { title: 'Reunião com cliente', hm: '14:00', days: [0, 1, 2, 3, 4, 5, 6], lead: 10, kind: 'evento' },
  { title: 'Ligar para o fornecedor', hm: '16:30', days: DIAS_UTEIS, lead: 0, kind: 'evento' },
  { title: 'Beber água', hm: '10:30', days: [0, 1, 2, 3, 4, 5, 6], lead: 0, kind: 'evento' },
  { title: 'Academia', hm: '18:15', days: [1, 3, 5], lead: 0, kind: 'alarme' },
];

const hmToMin = (hm) => { const [h, m] = hm.split(':').map(Number); return h * 60 + m; };
const dayKey = (d) => `${d.getFullYear()}-${pad2(d.getMonth() + 1)}-${pad2(d.getDate())}`;

export class Agenda {
  constructor(os) {
    this.os = os;
    const saved = JSON.parse(localStorage.getItem('tc-agenda') || 'null');
    this.events = saved?.events || DEMO.map((e, i) => ({ id: 'd' + i, src: 'local', ...e }));
    this.dnd = saved?.dnd || { on: false, from: 22, to: 7 };
    this.cal = []; // eventos vindos do .ics: { id, title, at (ms), src: 'google' }
    this.history = [];
    this.queue = [];
    this.cur = null;
    this.fired = new Set();
    this.lastMin = -1;
    this._rep = 0;
  }
  save() { localStorage.setItem('tc-agenda', JSON.stringify({ events: this.events, dnd: this.dnd })); this.os.emit('agenda', this); }
  add(e) { this.events.push({ id: 'e' + Date.now().toString(36), src: 'local', lead: 10, kind: 'evento', days: null, ...e }); this.save(); }
  remove(id) { this.events = this.events.filter((e) => e.id !== id); this.save(); }

  // Ocorrências de um dia, em ordem: { title, at: Date, ev }
  day(now) {
    const out = [], dk = dayKey(now), wd = now.getDay();
    for (const e of this.events) {
      if (e.days ? !e.days.includes(wd) : e.date !== dk) continue;
      const at = new Date(now); const m = hmToMin(e.hm); at.setHours(Math.floor(m / 60), m % 60, 0, 0);
      out.push({ title: e.title, at, ev: e });
    }
    for (const e of this.cal) { const at = new Date(e.at); if (dayKey(at) === dk) out.push({ title: e.title, at, ev: e }); }
    return out.sort((a, b) => a.at - b.at);
  }
  next(now) { return this.day(now).find((o) => o.at > now) || null; }
  quiet(now) { if (!this.dnd.on) return false; const h = now.getHours(); return this.dnd.from > this.dnd.to ? h >= this.dnd.from || h < this.dnd.to : h >= this.dnd.from && h < this.dnd.to; }

  // Um aviso novo: { src, title, msg, prio (1..5), when }
  notify(n) {
    n = { prio: 3, msg: '', ...n, id: Math.random().toString(36).slice(2), time: this.os.now() };
    this.history.unshift(n); this.history.length = Math.min(this.history.length, 30);
    this.queue.push(n);
    this.os.emit('notify', n);
    return n;
  }
  dismiss() { if (!this.cur) return false; this.cur.n.read = true; this.cur = null; audio.sfx('tap'); return true; }
  get unread() { return this.history.filter((n) => !n.read).length; }

  chime(n) {
    if (this.quiet(this.os.now()) && n.prio < 5) return;
    const t = (f, d, o = {}) => audio.tone(f, d, { type: 'triangle', vol: 0.16, ...o });
    switch (n.src) {
      case 'email': t(988, 0.08); setTimeout(() => t(1319, 0.12), 90); break;
      case 'whatsapp': t(740, 0.05, { type: 'sine' }); setTimeout(() => t(1109, 0.08, { type: 'sine' }), 70); break;
      case 'agenda': [523, 659, 784].forEach((f, i) => setTimeout(() => t(f, 0.18), i * 140)); break;
      case 'chat': t(660, 0.06); setTimeout(() => t(660, 0.06), 110); break;
      default: t(880, 0.1); setTimeout(() => t(1175, 0.16), 120);
    }
  }

  update(dt, now) {
    // Confere a agenda uma vez por minuto
    const mk = now.getHours() * 60 + now.getMinutes();
    if (mk !== this.lastMin) {
      this.lastMin = mk;
      const dk = dayKey(now);
      for (const o of this.day(now)) {
        const om = o.at.getHours() * 60 + o.at.getMinutes(), lead = o.ev.lead ?? 10, key = `${dk}|${o.ev.id}|`;
        if (lead > 0 && om - lead === mk && !this.fired.has(key + 'pre')) {
          this.fired.add(key + 'pre');
          this.notify({ src: 'agenda', title: o.title, msg: `em ${lead} min · ${pad2(o.at.getHours())}:${pad2(o.at.getMinutes())}`, prio: 3 });
        }
        if (om === mk && !this.fired.has(key + 'now')) {
          this.fired.add(key + 'now');
          if (o.ev.kind === 'alarme') { this.os.ring(); this.os.alarm.label = o.title; }
          else this.notify({ src: 'agenda', title: o.title, msg: 'agora', prio: 4 });
        }
      }
    }
    // Mostra a fila, um aviso por vez
    if (!this.cur && this.queue.length && !this.os.alarm) {
      const n = this.queue.shift();
      this.cur = { n, t: 0, life: n.prio >= 5 ? Infinity : n.prio >= 4 ? 14 : 9 };
      this.chime(n);
    }
    if (this.cur) {
      this.cur.t += dt;
      // O operário levanta a plaquinha assim que estiver livre (se estiver montando, termina a peça antes)
      const B = this.os.builder;
      if (!this.cur.sign && this.cur.t < this.cur.life - 3 && this.os.page === 0 && this.os.face === 0 && !B.m.sleeping && !B.task?.busy && !B.m.air) {
        this.cur.sign = true; B.task = { kind: 'idle', what: 'letter', t: 5.5, src: this.cur.n.src }; B.m.sit = 0;
      }
      if (this.cur.n.prio >= 5) { this._rep -= dt; if (this._rep <= 0) { this._rep = 8; if (this.cur.t > 1) this.chime(this.cur.n); } }
      if (this.cur.t > this.cur.life) { this.cur = null; }
    }
  }

  // Sininho na barra de status
  drawBell(c, x, th) {
    const u = this.unread, q = this.dnd.on && this.quiet(this.os.now());
    c.save(); c.translate(x, 11);
    c.fillStyle = q ? alpha(th.sub, 0.6) : u ? th.acc : alpha(th.sub, 0.8);
    c.beginPath(); c.moveTo(-4.5, 3); c.quadraticCurveTo(-4.5, -5, 0, -5.5); c.quadraticCurveTo(4.5, -5, 4.5, 3); c.closePath(); c.fill();
    c.fillRect(-5.5, 2.5, 11, 1.6); c.beginPath(); c.arc(0, 5.2, 1.4, 0, TAU); c.fill();
    if (q) { c.strokeStyle = th.sub; c.lineWidth = 1.4; c.beginPath(); c.moveTo(-6, -6); c.lineTo(6, 6); c.stroke(); }
    if (u) { c.fillStyle = '#ff4d5e'; c.beginPath(); c.arc(5, -4, 4.2, 0, TAU); c.fill(); text(c, String(Math.min(u, 9)), 5, -1.6, { size: 6.5, color: '#fff', align: 'center', font: 'sans' }); }
    c.restore();
  }

  // O cartão que desce do topo
  draw(c, SW, SB, th) {
    const cur = this.cur; if (!cur) return;
    const n = cur.n, s = srcOf(n.src);
    const kin = ease.outBack ? ease.outBack(clamp(cur.t / 0.45, 0, 1)) : clamp(cur.t / 0.45, 0, 1);
    const kout = cur.life === Infinity ? 0 : clamp((cur.t - cur.life + 0.4) / 0.4, 0, 1);
    const y = SB + 4 - 64 * (1 - kin) - 64 * kout, x = 8, w = SW - 16, h = 50;
    c.save();
    c.shadowColor = 'rgba(0,0,0,.5)'; c.shadowBlur = 12; c.shadowOffsetY = 3;
    c.fillStyle = alpha(th.card, 0.97); roundRect(c, x, y, w, h, 12); c.fill();
    c.restore();
    if (n.prio >= 5) { c.strokeStyle = alpha(s.cor, 0.5 + 0.5 * Math.sin(cur.t * 8)); c.lineWidth = 2; roundRect(c, x, y, w, h, 12); c.stroke(); }
    c.fillStyle = s.cor; roundRect(c, x, y, 4, h, 2); c.fill();
    c.fillStyle = s.cor; c.beginPath(); c.arc(x + 26, y + h / 2, 14, 0, TAU); c.fill();
    text(c, s.g, x + 26, y + h / 2 + 5, { size: 15, color: '#fff', align: 'center', font: 'sans' });
    text(c, `${s.nome}${n.from ? ' · ' + n.from : ''}`, x + 48, y + 14, { size: 9, color: th.sub });
    const t = n.time; text(c, `${pad2(t.getHours())}:${pad2(t.getMinutes())}`, x + w - 10, y + 14, { size: 9, color: th.sub, align: 'right' });
    text(c, fit(c, n.title, w - 60, 13, true), x + 48, y + 30, { size: 13, color: th.txt, font: 'sans' });
    if (n.msg) text(c, fit(c, n.msg, w - 60, 10), x + 48, y + 44, { size: 10, color: th.sub });
    // barrinha do tempo restante
    if (cur.life !== Infinity) { c.fillStyle = alpha(s.cor, 0.5); c.fillRect(x + 12, y + h - 2, (w - 24) * (1 - cur.t / cur.life), 1.5); }
  }

  // Página AGENDA
  page(c, now, SW, CH, th, os) {
    os.bgFill(c);
    const list = this.day(now), nx = this.next(now);
    // Próximo compromisso
    c.fillStyle = alpha(th.card, 0.9); roundRect(c, 10, 8, SW - 20, 58, 12); c.fill();
    text(c, 'PRÓXIMO', 22, 24, { size: 9, color: th.pri });
    if (nx) {
      const min = Math.round((nx.at - now) / 60000), hh = Math.floor(min / 60);
      text(c, fit(c, nx.title, 190, 15, true), 22, 44, { size: 15, color: th.txt, font: 'sans' });
      text(c, `${pad2(nx.at.getHours())}:${pad2(nx.at.getMinutes())}${nx.ev.kind === 'alarme' ? ' · alarme' : ''}`, 22, 58, { size: 10, color: th.sub });
      text(c, hh ? `${hh}h ${pad2(min % 60)}` : `${min} min`, SW - 22, 46, { size: 20, color: th.acc, align: 'right', font: 'sans' });
    } else text(c, 'nada mais hoje', 22, 46, { size: 14, color: th.sub, font: 'sans' });
    // Linha do dia
    text(c, 'HOJE', 14, 84, { size: 9, color: th.sub });
    const shown = list.slice(0, 5);
    shown.forEach((o, i) => {
      const y = 98 + i * 16, past = o.at < now, isNext = o === nx;
      const s = o.ev.kind === 'alarme' ? SRC.alarme : o.ev.src === 'google' ? { cor: '#4f8cff' } : SRC.agenda;
      c.fillStyle = past ? alpha(th.sub, 0.4) : s.cor; c.beginPath(); c.arc(18, y - 3, 3, 0, TAU); c.fill();
      text(c, `${pad2(o.at.getHours())}:${pad2(o.at.getMinutes())}`, 28, y, { size: 10, color: past ? alpha(th.sub, 0.6) : isNext ? th.acc : th.txt });
      text(c, fit(c, o.title, 118, 10), 64, y, { size: 10, color: past ? alpha(th.sub, 0.6) : th.txt });
    });
    if (!shown.length) text(c, 'sem eventos', 18, 100, { size: 10, color: th.sub });
    // Últimos avisos
    text(c, 'AVISOS', 194, 84, { size: 9, color: th.sub });
    this.history.slice(0, 4).forEach((n, i) => {
      const y = 92 + i * 22, s = srcOf(n.src);
      c.fillStyle = alpha(th.card, n.read ? 0.5 : 0.95); roundRect(c, 190, y, SW - 200, 19, 6); c.fill();
      c.fillStyle = s.cor; c.beginPath(); c.arc(200, y + 9.5, 5, 0, TAU); c.fill();
      text(c, s.g, 200, y + 12.5, { size: 7, color: '#fff', align: 'center', font: 'sans' });
      text(c, fit(c, n.title, 100, 9), 209, y + 13, { size: 9, color: n.read ? th.sub : th.txt });
    });
    if (!this.history.length) text(c, 'nenhum aviso', 194, 100, { size: 10, color: th.sub });
    os.btn(c, 10, CH - 30, 110, 24, this.dnd.on ? 'não perturbe ✓' : 'não perturbe', () => { this.dnd.on = !this.dnd.on; this.save(); }, { primary: this.dnd.on });
    os.btn(c, 128, CH - 30, 86, 24, 'testar aviso', () => this.notify({ src: 'aviso', title: 'Teste do relógio', msg: 'os avisos estão funcionando', prio: 3 }));
    os.btn(c, 222, CH - 30, 88, 24, 'limpar', () => { this.history = []; this.cur = null; });
  }

  // ─── Calendário iCal (.ics) ──────────────────────────────────────────────
  // Lê eventos de um texto .ics. Entende eventos únicos e repetições diárias/semanais simples.
  loadICS(txt, now = this.os.now()) {
    const lines = txt.replace(/\r\n[ \t]/g, '').replace(/\n[ \t]/g, '').split(/\r?\n/);
    const out = []; let ev = null;
    const parseDT = (v, params) => {
      const m = v.match(/^(\d{4})(\d{2})(\d{2})(?:T(\d{2})(\d{2})(\d{2})?(Z)?)?/); if (!m) return null;
      const [, Y, M, D, h = '9', mi = '0', s = '0', z] = m;
      return z ? new Date(Date.UTC(+Y, +M - 1, +D, +h, +mi, +s)) : new Date(+Y, +M - 1, +D, +h, +mi, +s);
    };
    for (const l of lines) {
      if (l === 'BEGIN:VEVENT') { ev = {}; continue; }
      if (l === 'END:VEVENT') { if (ev?.start && ev.title) out.push(ev); ev = null; continue; }
      if (!ev) continue;
      const i = l.indexOf(':'); if (i < 0) continue;
      const [name, ...params] = l.slice(0, i).split(';'), val = l.slice(i + 1);
      if (name === 'SUMMARY') ev.title = val.replace(/\\,/g, ',').replace(/\\n/g, ' ');
      if (name === 'DTSTART') ev.start = parseDT(val, params);
      if (name === 'RRULE') ev.rrule = Object.fromEntries(val.split(';').map((p) => p.split('=')));
    }
    // Expande os próximos 7 dias
    const DAYS = { SU: 0, MO: 1, TU: 2, WE: 3, TH: 4, FR: 5, SA: 6 };
    const from = new Date(now); from.setHours(0, 0, 0, 0); const to = new Date(from.getTime() + 7 * 864e5);
    this.cal = [];
    out.forEach((e, k) => {
      const push = (d) => { if (d >= from && d < to) this.cal.push({ id: `ics${k}-${d.getTime()}`, title: e.title, at: d.getTime(), src: 'google', lead: 10, kind: 'evento' }); };
      if (!e.rrule) return push(e.start);
      const by = e.rrule.BYDAY ? e.rrule.BYDAY.split(',').map((d) => DAYS[d.slice(-2)]) : [e.start.getDay()];
      for (let d = new Date(from); d < to; d = new Date(d.getTime() + 864e5)) {
        if (d < new Date(e.start.toDateString())) continue;
        if (e.rrule.FREQ === 'WEEKLY' && !by.includes(d.getDay())) continue;
        if (e.rrule.FREQ !== 'WEEKLY' && e.rrule.FREQ !== 'DAILY') continue;
        const x = new Date(d); x.setHours(e.start.getHours(), e.start.getMinutes(), 0, 0); push(x);
      }
    });
    this.os.emit('agenda', this);
    return this.cal.length;
  }
}

function fit(c, s, w, size, sans = false) {
  c.font = `700 ${size}px ${sans ? '"Space Grotesk", system-ui, sans-serif' : '"JetBrains Mono", ui-monospace, Menlo, Consolas, monospace'}`;
  if (c.measureText(s).width <= w) return s;
  while (s.length > 1 && c.measureText(s + '…').width > w) s = s.slice(0, -1);
  return s + '…';
}
