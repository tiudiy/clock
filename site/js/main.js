// main.js — liga tudo: sistema do relógio, palco 3D, rolagem, botões da página e microfone.

import { THEMES, pad2, clamp, prefersReducedMotion } from './util.js';
import { OS, SW, SH } from './os.js';
import { Stage, PARTS } from './stage3d.js';
import { audio } from './audio.js';
import { FACES } from './faces.js';
import { fmtH, moonName, moonLit } from './sun.js';
import { OUTFITS } from './life.js';
import { GAMES } from './games.js';
import { srcOf } from './agenda.js';

const $ = (s, el = document) => el.querySelector(s);
const $$ = (s, el = document) => [...el.querySelectorAll(s)];

const os = new OS();
window.os = os; // para brincar no console: os.builder.fireworks(10)

// ─── Palco: 3D quando dá, canvas 2D quando não dá ──────────────────────────
const stageEl = $('#stage');
let stage = null;
try { stage = new Stage(stageEl, os); } catch (e) { console.warn(e); }
if (!stage || !stage.ok) {
  const c = os.canvas; c.classList.add('fallback'); stageEl.appendChild(c);
  const toScreen = (e) => { const r = c.getBoundingClientRect(); return [((e.clientX - r.left) / r.width) * SW, ((e.clientY - r.top) / r.height) * SH]; };
  c.addEventListener('pointerdown', (e) => { c.setPointerCapture(e.pointerId); os.pointer('down', ...toScreen(e)); });
  c.addEventListener('pointermove', (e) => os.pointer('move', ...toScreen(e)));
  c.addEventListener('pointerup', (e) => os.pointer('up', ...toScreen(e)));
  stage = null;
}
window.stage = stage;
if (stage) stage.on('screen-touch', () => ($('#stageHint').style.opacity = 0));

// ─── Tema: troca as variáveis CSS da página inteira ────────────────────────
function applyTheme(th) {
  const r = document.documentElement.style;
  for (const k of ['bg1', 'bg2', 'card', 'cardHi', 'pri', 'acc', 'sub', 'dim']) r.setProperty('--' + k, th[k === 'bg1' ? 'bgTop' : k === 'bg2' ? 'bgBot' : k]);
  $('meta[name="theme-color"]').content = th.bgTop;
  stage?.setLedColor(th.led);
  $$('#themeRow button').forEach((b, i) => b.classList.toggle('on', i === os.themeIdx));
  localStorage.setItem('tc-theme', os.themeIdx);
}
os.on('theme', applyTheme);

// ─── Animações de entrada ──────────────────────────────────────────────────
$$('.split').forEach((el) => {
  let i = 0;
  el.innerHTML = el.textContent.trim().split(/\s+/).map((w) => `<span class="w"><span style="--i:${i++}">${w}</span></span>`).join(' ');
});
const io = new IntersectionObserver((es) => es.forEach((e) => e.isIntersecting && e.target.classList.add('in')), { threshold: 0.15 });
$$('.reveal, .split').forEach((el) => io.observe(el));

// Botões "magnéticos" e brilho que segue o mouse
if (!prefersReducedMotion()) {
  $$('.magnetic').forEach((b) => {
    b.addEventListener('pointermove', (e) => { const r = b.getBoundingClientRect(); b.style.transform = `translate(${(e.clientX - r.left - r.width / 2) * 0.25}px, ${(e.clientY - r.top - r.height / 2) * 0.35}px)`; });
    b.addEventListener('pointerleave', () => (b.style.transform = ''));
  });
  addEventListener('pointermove', (e) => { document.body.style.setProperty('--mx', e.clientX + 'px'); document.body.style.setProperty('--my', e.clientY + 'px'); });
}

// ─── Som e microfone ───────────────────────────────────────────────────────
const soundBtn = $('#soundBtn'), micBtn = $('#micBtn'), micBtn2 = $('#micBtn2');
soundBtn.onclick = () => audio.setEnabled(!audio.enabled);
audio.on('sound', (on) => { soundBtn.setAttribute('aria-pressed', on); if (on) audio.sfx('yay'); });
async function toggleMic() {
  if (audio.micOn) return audio.stopMic();
  try { await audio.startMic(); toast('🎙️ microfone ligado: bata uma palma'); }
  catch { toast('microfone bloqueado pelo navegador'); }
}
micBtn.onclick = toggleMic; micBtn2.onclick = toggleMic;
os.on('mic-request', toggleMic);
audio.on('mic', (on) => { micBtn.setAttribute('aria-pressed', on); micBtn2.textContent = on ? 'Desligar o microfone' : 'Ligar o microfone'; $('#micMeter').hidden = !on; });
audio.on('clap', (n) => { toast(n >= 2 ? '👏👏 duas palmas' : '👏 palma'); hitGesture('clap'); });

let toastT;
function toast(msg) { const t = $('#gestureToast'); t.textContent = msg; t.classList.add('show'); clearTimeout(toastT); toastT = setTimeout(() => t.classList.remove('show'), 1400); }

// ─── Pad de toque (homenagem ao sensor único do original) ──────────────────
const pad = $('#pad'), ring = $('.pad-ring'), taps = $$('.pad-taps i');
let padDown = 0, padCount = 0, padTimer, holdRaf;
const GESTURE_NAMES = { tap: 'toque', double: 'toque duplo', triple: 'toque triplo', hold: 'segurar → próxima página', swipe: 'deslizar', swipev: 'deslizar', clap: 'palma' };
function hitGesture(g) { $$('.gestures li').forEach((li) => li.classList.toggle('hit', li.dataset.g === g)); setTimeout(() => $$('.gestures li').forEach((li) => li.classList.remove('hit')), 900); }
os.on('gesture', (g) => { hitGesture(g); toast(GESTURE_NAMES[g]); });
pad.addEventListener('pointerdown', (e) => {
  padDown = performance.now(); pad.classList.add('down'); audio.sfx('click');
  const r = document.createElement('span'); r.className = 'ripple';
  const b = pad.getBoundingClientRect(); r.style.left = e.clientX - b.left + 'px'; r.style.top = e.clientY - b.top + 'px'; r.style.transform = 'translate(-50%,-50%)';
  pad.appendChild(r); setTimeout(() => r.remove(), 650);
  const loop = () => { const k = clamp((performance.now() - padDown) / 650, 0, 1); ring.style.strokeDashoffset = 339.3 * (1 - k); if (padDown) holdRaf = requestAnimationFrame(loop); };
  loop();
});
const padUp = () => {
  if (!padDown) return;
  const held = performance.now() - padDown; padDown = 0; pad.classList.remove('down'); cancelAnimationFrame(holdRaf); ring.style.strokeDashoffset = 339.3;
  if (held > 650) { os.hold(); padCount = 0; taps.forEach((t) => t.classList.remove('on')); return; }
  padCount++; taps.forEach((t, i) => t.classList.toggle('on', i < padCount));
  clearTimeout(padTimer);
  padTimer = setTimeout(() => { os.tap(Math.min(padCount, 3)); padCount = 0; setTimeout(() => taps.forEach((t) => t.classList.remove('on')), 300); }, 280);
};
pad.addEventListener('pointerup', padUp); pad.addEventListener('pointerleave', padUp);
addEventListener('keydown', (e) => { if (e.code === 'Space' && document.activeElement === document.body) { e.preventDefault(); os.tap(1); } if (e.key === 'ArrowRight') os.goPage(os.page + 1, 1); if (e.key === 'ArrowLeft') os.goPage(os.page - 1, -1); });

// ─── Construtor: controles ─────────────────────────────────────────────────
const b = os.builder;
$$('#wxSeg button').forEach((btn) => btn.onclick = () => { b.weather = btn.dataset.wx; $$('#wxSeg button').forEach((x) => x.classList.toggle('on', x === btn)); audio.sfx('tap'); });
$('#plusMin').onclick = () => { const n = os.now(); os.timeOffset += (60 - n.getSeconds()) * 1000 - n.getMilliseconds() + 50; showClock(); };
$('#fireBtn').onclick = () => { showClock(); b.fireworks(6); };
$('#birdBtn').onclick = () => { showClock(); b.callBird(); };
$('#nightBtn').onclick = () => { showClock(); const n = b.isNight(os.now()); b.forceNight = !n; if (!b.forceNight) b.m.sleeping = false; };
$('#knockBtn').onclick = () => { showClock(); const on = b.slots.map((v, i) => (v ? i : -1)).filter((i) => i >= 0); if (on.length) b.knock(on[Math.floor(Math.random() * on.length)], 0); };
function showClock() { if (os.page !== 0) os.goPage(0); if (os.face !== 0) os.setFace(0); }

// ─── Páginas ───────────────────────────────────────────────────────────────
const PAGE_INFO = [
  ['Relógio', 'dez mostradores, clima e alarme embaixo'], ['Clima', 'agora, 12 horas e 4 dias, ícones animados'], ['Céu', 'nascer, pôr do sol e fase da lua'],
  ['Foco', 'pomodoro 25/5 com contagem do dia'], ['Timer', 'botões +1 e +5 minutos na tela'], ['Cronômetro', 'voltas; duas palmas liga e para'],
  ['Respirar', 'três ritmos; sopre para expirar'], ['Jogos', 'seis jogos de voz, sopro e toque'], ['Ajustes', 'tema, 12/24h, som, microfone e roupa'], ['Agenda', 'próximo compromisso, o dia e os avisos'],
];
const times = ['08:00', '08:15', '08:30', '08:45', '09:00', '09:15', '09:30', '09:45', '10:00', '10:15'];
$('#pageGrid').innerHTML = PAGE_INFO.map(([n, d], i) => `<button class="pg" data-p="${i}"><em>${times[i]}</em><b>${n}</b><span>${d}</span></button>`).join('');
$$('#pageGrid .pg').forEach((el) => el.onclick = () => os.goPage(+el.dataset.p));
os.on('page', (p) => $$('#pageGrid .pg').forEach((el) => el.classList.toggle('on', +el.dataset.p === p)));

// ─── Rotina do dia, temperatura e roupas ──────────────────────────────────
const ROUTINE = [
  ['06:20', 'Acorda e faz polichinelo', 'exercise'], ['07:00', 'Café da manhã', 'coffee'], ['12:00', 'Almoço: marmita na caixa', 'lunch'],
  ['14:00', 'Jornal da tarde', 'paper'], ['16:30', 'Varre o chão', 'sweep'], ['18:30', 'Rega a planta', 'water'],
  ['20:00', 'Violão', 'guitar'], ['21:30', 'Um livro antes de dormir', 'book'], ['23:00', 'Arruma a cama e dorme', null],
];
$('#routineGrid').innerHTML = ROUTINE.map(([h, n], i) => `<button class="pg" data-i="${i}"><em>${h}</em><b>${n}</b></button>`).join('');
$$('#routineGrid .pg').forEach((el) => el.onclick = () => {
  const [h, , w] = ROUTINE[+el.dataset.i];
  showClock(); b.forceNight = null;
  const [hh, mm] = h.split(':').map(Number); dayOverride = hh * 60 + mm;
  b.jumpTo(w, w === 'lunch' ? 16 : 12);
  $$('#routineGrid .pg').forEach((x) => x.classList.toggle('on', x === el)); audio.sfx('tap');
});
$$('#tempSeg button').forEach((btn) => btn.onclick = () => {
  showClock(); os.tempOverride = btn.dataset.t === '' ? null : +btn.dataset.t;
  $$('#tempSeg button').forEach((x) => x.classList.toggle('on', x === btn));
  if (b.task?.kind === 'idle') b.task = null; b.idleT = 0; audio.sfx('tap');
});
$$('#wxSeg2 button').forEach((btn) => btn.onclick = () => {
  showClock(); b.weather = btn.dataset.wx;
  $$('#wxSeg2 button, #wxSeg button').forEach((x) => x.classList.toggle('on', x.dataset.wx === btn.dataset.wx));
  if (b.task?.kind === 'idle') b.task = null; b.idleT = 0; audio.sfx('tap');
});
const OUTFIT_ICON = ['👷', '👨‍🚀', '👨‍🍳', '🏴‍☠️', '🥷', '🧙', '🎅', '🤠'];
$('#outfitRow').innerHTML = `<button class="btn sm on" data-o="auto">Automático</button>` + OUTFITS.map((o, i) => `<button class="btn sm" data-o="${i}">${OUTFIT_ICON[i] || ''} ${o.nome}</button>`).join('');
function markOutfit() { $$('#outfitRow button').forEach((x) => x.classList.toggle('on', x.dataset.o === String(os.outfit))); }
$$('#outfitRow button').forEach((btn) => btn.onclick = () => { showClock(); os.outfit = btn.dataset.o === 'auto' ? 'auto' : +btn.dataset.o; markOutfit(); b.emote('★', 1); audio.sfx('yay'); });
os.on('outfit', markOutfit);

// ─── Jogos ─────────────────────────────────────────────────────────────────
$('#gameGrid').innerHTML = GAMES.map((g) => `<button class="pg" data-g="${g.id}"><em>${g.icone} ${g.entrada}</em><b>${g.nome}</b><span>${g.dica}</span></button>`).join('');
$$('#gameGrid .pg').forEach((el) => el.onclick = () => { if (os.page !== 7) os.goPage(7); os.games.open(el.dataset.g); $$('#gameGrid .pg').forEach((x) => x.classList.toggle('on', x === el)); });

// ─── Agenda e avisos ───────────────────────────────────────────────────────
const ag = os.agenda;
const DEMO_N = {
  email: { src: 'email', from: 'Marina (financeiro)', title: 'Orçamento aprovado', msg: 'Pode seguir com a compra das peças.' },
  whatsapp: { src: 'whatsapp', from: 'Mãe', title: 'Já almoçou?', msg: 'Não esquece de comer, hein' },
  chat: { src: 'chat', from: '#projetos', title: 'Deploy do site no ar', msg: 'Versão 2.3 publicada sem erros' },
  agenda: { src: 'agenda', title: 'Reunião com cliente', msg: 'em 10 min · 14:00', prio: 3 },
  urgente: { src: 'aviso', title: 'Servidor fora do ar', msg: 'Toque para confirmar que viu', prio: 5 },
};
function goClock() { if (os.page !== 0) os.goPage(0); if (os.face !== 0) os.setFace(0); }
$$('#notifBtns button').forEach((btn) => btn.onclick = () => { goClock(); ag.notify({ ...DEMO_N[btn.dataset.n] }); });
$('#jump1350').onclick = () => { goClock(); dayOverride = 13 * 60 + 50; b.jumpTo(null); toast('13:50 · o lembrete chega em instantes'); };
// LED do farol na cor do aviso
os.on('notify', (n) => { if (stage) { stage.setLedColor(srcOf(n.src).cor); stage.ledBoost = 1; clearTimeout(stage._ledT); stage._ledT = setTimeout(() => stage.setLedColor(os.theme.led), 4000); } });

const DIA_REP = { hoje: null, uteis: [1, 2, 3, 4, 5], todos: [0, 1, 2, 3, 4, 5, 6] };
const repName = (e) => !e.days ? 'só hoje' : e.days.length === 7 ? 'todo dia' : e.days.join() === '1,2,3,4,5' ? 'dias úteis' : e.days.map((d) => ['dom', 'seg', 'ter', 'qua', 'qui', 'sex', 'sáb'][d]).join(', ');
function renderEvents() {
  const evs = [...ag.events].sort((a, b) => a.hm.localeCompare(b.hm));
  $('#evList').innerHTML = evs.map((e) => `<li><em>${e.hm}</em><span>${e.kind === 'alarme' ? '⏰ ' : ''}${e.title.replace(/</g, '&lt;')}</span><small>${repName(e)}${e.lead ? ` · avisa ${e.lead} min antes` : ''}</small><button data-id="${e.id}" title="Apagar">✕</button></li>`).join('')
    + ag.cal.slice(0, 6).map((e) => { const d = new Date(e.at); return `<li><em>${pad2(d.getHours())}:${pad2(d.getMinutes())}</em><span>📅 ${e.title.replace(/</g, '&lt;')}</span><small>${d.toLocaleDateString('pt-BR', { weekday: 'short', day: '2-digit' })} · calendário</small></li>`; }).join('');
  $$('#evList button').forEach((x) => x.onclick = () => ag.remove(x.dataset.id));
}
os.on('agenda', renderEvents); renderEvents();
$('#evAdd').onclick = () => {
  const title = $('#evTitle').value.trim() || 'Compromisso', hm = $('#evTime').value || '15:00';
  const days = DIA_REP[$('#evRep').value], n = os.now();
  ag.add({ title, hm, lead: +$('#evLead').value, kind: $('#evKind').value, days, date: days ? null : `${n.getFullYear()}-${pad2(n.getMonth() + 1)}-${pad2(n.getDate())}` });
  $('#evTitle').value = ''; toast('📅 salvo na agenda do relógio'); if (os.page !== 9) os.goPage(9);
};
const hrs = Array.from({ length: 24 }, (_, h) => `<option value="${h}">${pad2(h)}:00</option>`).join('');
$('#dndFrom').innerHTML = hrs; $('#dndTo').innerHTML = hrs;
$('#dndFrom').value = ag.dnd.from; $('#dndTo').value = ag.dnd.to;
const dndUI = () => { $('#dndBtn').textContent = ag.dnd.on ? 'Ligado' : 'Desligado'; $('#dndBtn').classList.toggle('primary', ag.dnd.on); };
$('#dndBtn').onclick = () => { ag.dnd.on = !ag.dnd.on; ag.save(); };
$('#dndFrom').onchange = (e) => { ag.dnd.from = +e.target.value; ag.save(); };
$('#dndTo').onchange = (e) => { ag.dnd.to = +e.target.value; ag.save(); };
os.on('agenda', dndUI); dndUI();

// Calendário .ics
$('#icsUrl').value = localStorage.getItem('tc-ics') || '';
$('#icsFetch').onclick = async () => {
  const url = $('#icsUrl').value.trim(); if (!url) return;
  localStorage.setItem('tc-ics', url);
  $('#icsStatus').textContent = 'buscando...';
  try { const r = await fetch(url); const n = ag.loadICS(await r.text()); $('#icsStatus').textContent = `${n} eventos nos próximos 7 dias.`; }
  catch { $('#icsStatus').textContent = 'O calendário bloqueou a busca pelo navegador. Baixe o arquivo .ics e use "Abrir arquivo .ics". Na placa, a busca funciona direto.'; }
};
$('#icsFile').onchange = async (e) => { const f = e.target.files[0]; if (!f) return; const n = ag.loadICS(await f.text()); $('#icsStatus').textContent = `${n} eventos nos próximos 7 dias, lidos de ${f.name}.`; os.goPage(9); };

// ntfy: avisos de verdade, de qualquer lugar
let ntfy = null;
const topicUI = (t) => { const tt = t || 'SEU-TOPICO'; $('#ntfyCurl').textContent = `curl -d "Reunião em 10 min" -H "Tags: agenda" ntfy.sh/${tt}`; $('#ntfyMail').textContent = `ntfy-${tt}@ntfy.sh`; };
$('#ntfyTopic').value = localStorage.getItem('tc-ntfy') || ''; topicUI($('#ntfyTopic').value);
$('#ntfyTopic').oninput = (e) => topicUI(e.target.value.trim());
const KNOWN = ['email', 'whatsapp', 'chat', 'agenda', 'alarme'];
$('#ntfyBtn').onclick = () => {
  if (ntfy) { ntfy.close(); ntfy = null; $('#ntfyBtn').textContent = 'Conectar'; $('#ntfyStatus').textContent = 'Desconectado.'; return; }
  const t = $('#ntfyTopic').value.trim().replace(/[^\w-]/g, '');
  if (t.length < 6) { $('#ntfyStatus').textContent = 'Use um nome com pelo menos 6 letras ou números.'; return; }
  localStorage.setItem('tc-ntfy', t);
  ntfy = new EventSource(`https://ntfy.sh/${t}/sse`);
  ntfy.onopen = () => { $('#ntfyStatus').textContent = `Conectado a ntfy.sh/${t}. Mande um aviso pelo app do ntfy, pelo curl ou por e-mail.`; };
  ntfy.onerror = () => { $('#ntfyStatus').textContent = 'Sem conexão com o ntfy.sh. Tentando de novo...'; };
  ntfy.onmessage = (ev) => {
    const m = JSON.parse(ev.data); if (m.event !== 'message') return;
    const tags = m.tags || [], src = tags.find((x) => KNOWN.includes(x)) || (m.title?.startsWith('Fwd') ? 'email' : 'aviso');
    goClock(); ag.notify({ src, title: m.title || m.message, msg: m.title ? m.message : '', prio: m.priority || 3 });
  };
  $('#ntfyBtn').textContent = 'Desconectar';
};

// ─── Peças (por dentro) ────────────────────────────────────────────────────
$('#partList').innerHTML = Object.entries(PARTS).map(([k, p]) => `<div class="part" data-k="${k}"><b>${p.nome}</b><p>${p.info}</p></div>`).join('');
const labelsEl = $('#labels');
labelsEl.innerHTML = Object.entries(PARTS).map(([k, p]) => `<span class="lbl" data-k="${k}">${p.nome.split(' (')[0]}</span>`).join('');
function highlight(k) {
  $$('.part').forEach((el) => el.classList.toggle('hl', el.dataset.k === k));
  $$('.lbl').forEach((el) => el.classList.toggle('hl', el.dataset.k === k));
  if (stage) stage.hover = k;
}
stage?.on('hover', (k) => { if (stage.explode > 0.3) highlight(k); });
$$('.part').forEach((el) => { el.onmouseenter = () => highlight(el.dataset.k); el.onmouseleave = () => highlight(null); el.onclick = () => highlight(el.dataset.k); });

// ─── Mostradores e temas ───────────────────────────────────────────────────
const faceNames = ['Construtor', ...FACES.map((f) => f.name)];
$('#faceGrid').innerHTML = faceNames.map((n, i) => `<button data-f="${i}"><i class="${i >= 8 ? 'new' : ''}">${i >= 8 ? 'novo' : String(i + 1).padStart(2, '0')}</i>${n}</button>`).join('');
$$('#faceGrid button').forEach((el) => el.onclick = () => { if (os.page !== 0) os.goPage(0); os.setFace(+el.dataset.f); audio.sfx('tap'); });
os.on('face', (f) => { $$('#faceGrid button').forEach((el) => el.classList.toggle('on', +el.dataset.f === f)); toast(os.faceName()); });
$('#themeRow').innerHTML = THEMES.map((t) => `<button><i style="background:linear-gradient(135deg, ${t.pri} 50%, ${t.acc} 50%)"></i>${t.name}</button>`).join('');
$$('#themeRow button').forEach((el, i) => el.onclick = () => os.setTheme(i));

// ─── Céu ───────────────────────────────────────────────────────────────────
function updateSkyInfo() {
  const s = os.sun;
  $('#skRise').textContent = fmtH(s.rise); $('#skSet').textContent = fmtH(s.set);
  const len = s.set - s.rise; $('#skLen').textContent = `${Math.floor(len)}h ${pad2(Math.round((len % 1) * 60))}m`;
  $('#skMoon').textContent = `${moonLit(s.phase)}% · ${moonName(s.phase)}`;
}
updateSkyInfo();
const daySlider = $('#daySlider');
const nowMin = () => { const n = new Date(); return n.getHours() * 60 + n.getMinutes(); };
daySlider.value = nowMin();
let dayOverride = null;
daySlider.oninput = () => {
  showClock();
  const v = +daySlider.value; dayOverride = v;
  $('#dayVal').textContent = `${pad2(Math.floor(v / 60))}:${pad2(v % 60)}`;
};
$('#geoBtn').onclick = () => {
  if (!navigator.geolocation) return toast('sem geolocalização');
  navigator.geolocation.getCurrentPosition((p) => {
    os.lat = p.coords.latitude; os.lon = p.coords.longitude; os.city = 'sua localização';
    os.updateSun(); updateSkyInfo(); toast('📍 sol e lua da sua cidade');
    os.fetchWeather().then(() => toast(`clima: ${os.weather.now}°`)).catch(() => {});
  }, () => toast('localização negada'));
};

// ─── Recado ────────────────────────────────────────────────────────────────
$('#msgInput').oninput = (e) => { os.message = e.target.value.trim(); showClock(); };

// ─── Lista de peças (salva no navegador) ───────────────────────────────────
const BOM = [
  ['1×', 'Placa ES3C28P (ESP32-S3, tela IPS 2,8" touch)', 'N16R8: 16 MB flash, 8 MB PSRAM. Já tem codec de áudio, microfone, LED RGB e carregador.'],
  ['1×', 'Alto-falante 8 Ω, 1 a 2 W, com conector 1,25 mm 2 pinos', 'liga direto no conector "speaker" da placa'],
  ['1×', 'Bateria Li-Po 3,7 V (1000 a 2000 mAh) com conector 1,25 mm', 'confira a polaridade antes de ligar'],
  ['1×', 'Cabo USB-C de dados', 'para gravar o firmware e carregar'],
  ['1×', 'LED WS2812 (opcional, para o farol no mastro)', 'o da placa já funciona; este fica mais visível'],
  ['~1 m', 'Vareta de latão 2 mm', 'para a gaiola'],
  ['—', 'Ferro de solda, estanho, fita dupla face', 'a gaiola é soldada nos cantos'],
];
const saved = JSON.parse(localStorage.getItem('tc-bom') || '[]');
$('#bom').innerHTML = BOM.map(([q, n, d], i) => `<li><label><input type="checkbox" ${saved[i] ? 'checked' : ''} data-i="${i}" /><em>${q}</em><span><b>${n}</b><small>${d}</small></span></label></li>`).join('');
function bomProgress() {
  const cbs = $$('#bom input'), done = cbs.filter((c) => c.checked).length;
  $('#bomBar').style.width = (done / cbs.length) * 100 + '%';
  $('#bomTxt').textContent = done === cbs.length ? 'tudo pronto! hora de montar 🎉' : `${done} de ${cbs.length} peças`;
  localStorage.setItem('tc-bom', JSON.stringify(cbs.map((c) => c.checked)));
  return done === cbs.length;
}
$$('#bom input').forEach((c) => c.onchange = () => { if (bomProgress()) { b.confetti(160, 60, 80); audio.sfx('yay'); } else audio.sfx('click'); });
bomProgress();

// ─── Rolagem: qual seção está ativa, câmera e estado do relógio ────────────
const scenes = $$('.scene');
let active = null;
function onScroll() {
  const vh = innerHeight, mid = vh * 0.5;
  let best = scenes[0];
  for (const s of scenes) { const r = s.getBoundingClientRect(); if (r.top < mid) best = s; }
  if (best !== active) enter(best);
  const doc = document.documentElement;
  $('.progress span').style.width = (scrollY / (doc.scrollHeight - vh)) * 100 + '%';
  // Despertar: a rolagem controla a hora (06:57 → 07:00) e o brilho
  if (active?.dataset.time === 'alarm') {
    const r = active.getBoundingClientRect();
    alarmK = clamp((vh * 0.6 - r.top) / (r.height * 0.8), 0, 1);
  }
}
let alarmK = 0, alarmHold = 0, alarmRang = false;
function enter(s) {
  if (os.alarm?.fromScroll) { os.alarm = null; os.emit('alarm', false); }
  active = s;
  const v = JSON.parse(s.dataset.view || '{}');
  if (innerWidth <= 900) { v.dist = (v.dist || 12) * 1.25; v.y = (v.y || 0) + 0.3; }
  stage?.setView(v);
  if (stage) stage.explodeT = s.dataset.explode ? 1 : 0;
  $$('.lbl').forEach((el) => el.classList.toggle('show', !!s.dataset.explode));
  if (!s.dataset.explode) highlight(null);
  os.statsOn = !!s.dataset.stats;
  os.timeOverride = null; os.brightness = 1;
  if (s.id !== 'ceu' && s.id !== 'rotina' && s.id !== 'avisos') { dayOverride = null; daySlider.value = nowMin(); $('#dayVal').textContent = 'agora'; }
  if (s.id === 'jogos' && os.page !== 7) os.goPage(7);
  if (s.id !== 'rotina') { os.tempOverride = null; $$('#tempSeg button').forEach((x, i) => x.classList.toggle('on', i === 0)); }
  if (s.id === 'construtor' || s.id === 'rotina' || s.id === 'avisos' || s.id === 'inicio' || s.id === 'ceu' || s.id === 'painel') showClock();
  if (s.id === 'paginas' && os.page === 0) os.goPage(1);
  if (s.id === 'faces' && os.page !== 0) os.goPage(0);
  $$('.nav-links a').forEach((a) => a.classList.toggle('on', a.getAttribute('href') === '#' + s.id));
}
addEventListener('scroll', onScroll, { passive: true });
addEventListener('resize', onScroll);

// ─── Laço de animação ──────────────────────────────────────────────────────
const heat = $('#heatCanvas').getContext('2d');
let last = performance.now();
function frame(t) {
  const dt = Math.min(0.05, (t - last) / 1000); last = t;
  // Hora controlada pela rolagem ou pelo controle do dia
  if (active?.dataset.time === 'alarm') {
    const base = new Date(); base.setHours(6, 57, 0, 0);
    os.timeOverride = () => new Date(base.getTime() + alarmK * 180000);
    os.brightness = 0.12 + alarmK * 0.88;
    if (stage) stage.ledBoost = alarmK;
    // Só toca se a pessoa parou no fim da seção (não ao passar rápido rolando)
    alarmHold = alarmK > 0.98 ? alarmHold + dt : 0;
    if (alarmHold > 0.7 && !alarmRang && !os.alarm) { os.ring(); os.alarm.fromScroll = true; alarmRang = true; }
    if (alarmK < 0.9) alarmRang = false;
  } else if (dayOverride !== null) {
    const d = new Date(); d.setHours(Math.floor(dayOverride / 60), dayOverride % 60, 0, 0);
    os.timeOverride = () => d;
  } else if (stage) stage.ledBoost = os.alarm ? 0.5 + Math.sin(t / 150) * 0.5 : Math.max(0, stage.ledBoost - dt);
  os.update(dt);
  if (stage) { stage.micLevel = audio.level; stage.update(dt, t / 1000); }
  // Etiquetas das peças
  if (stage && active?.dataset.explode) {
    const pos = stage.labelPositions();
    $$('.lbl').forEach((el) => { const p = pos[el.dataset.k]; el.style.left = p.x + 'px'; el.style.top = p.y + 'px'; });
  }
  // Relógio da navegação
  const n = os.now();
  $('#navClock').textContent = `${pad2(os.h24 ? n.getHours() : n.getHours() % 12 || 12)}:${pad2(n.getMinutes())}`;
  // Medidor do microfone
  if (audio.micOn) { const w = Math.round(audio.level * 100) + '%'; $('#micMeter span').style.width = w; $('#meterBar').style.width = w; }
  // Estatísticas e mapa de calor
  if (os.statsOn) {
    $('#stRows').textContent = os.stats.rows; $('#stBytes').textContent = os.stats.bytes.toLocaleString('pt-BR'); $('#stFps').textContent = os.stats.fps;
    heat.drawImage(os.canvas, 0, 0, 320, 240);
    heat.fillStyle = 'rgba(0,0,0,.45)'; heat.fillRect(0, 0, 320, 240);
    for (let y = 0; y < 240; y++) { const h = os.rowHeat[y]; if (h > 0.05) { heat.fillStyle = `rgba(255,60,60,${h * 0.8})`; heat.fillRect(0, y, 320, 1); } }
  }
  requestAnimationFrame(frame);
}

// ─── Começo ────────────────────────────────────────────────────────────────
const savedTheme = +localStorage.getItem('tc-theme');
os.setTheme(Number.isFinite(savedTheme) ? savedTheme : 0);
$$('#faceGrid button')[0].classList.add('on');
$('#ringBtn').onclick = () => { os.goPage(0); os.ring(); };
onScroll();
requestAnimationFrame(frame);
os.fetchWeather().catch(() => {}); // clima real de São Paulo (ou demonstração se estiver offline)
