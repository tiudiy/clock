// Página do Relógio Construtor: o modelo 3D, as cenas da tela e os botões.
import { Stage, PARTS } from './stage3d.js';
import { controleNaMesa } from './controle3d.js';

const $ = (s) => document.querySelector(s);
// Conta cada interação com o 3D uma vez por visita (só se a página tiver contador)
const contados = new Set();
const contar = (nome) => { if (contados.has(nome) || !window.goatcounter?.count) return; contados.add(nome); window.goatcounter.count({ path: nome, title: nome, event: true }); };
// Quadros gravados do próprio firmware: [quadros, colunas da folha, quadros por segundo]
const CENAS = {
  hora: ['Hora', 98, 10, 5], abertura: ['Abertura', 50, 10, 10], chuva: ['Chuva', 35, 10, 10], neve: ['Neve', 35, 10, 10], violao: ['Violão à noite', 34, 10, 10],
  jogo: ['Jogo', 1, 1, 1], 'tela-jogos': ['Lista de jogos', 1, 1, 1], 'tela-controle': ['Botões do controle', 1, 1, 1],
  'spotify-gaveta': ['Spotify', 53, 10, 10], 'derrubar-barra': ['Barra caída', 50, 10, 10], 'tela-tempo': ['Tempo', 1, 1, 1],
  'tela-agenda': ['Agenda', 1, 1, 1], 'tela-foco': ['Foco', 1, 1, 1], 'aviso-whatsapp': ['Aviso do WhatsApp', 1, 1, 1],
};
const calmo = matchMedia('(prefers-reduced-motion:reduce)').matches;
const canvas = Object.assign(document.createElement('canvas'), { width: 640, height: 480 });
const cx = canvas.getContext('2d'); cx.imageSmoothingEnabled = false; cx.fillRect(0, 0, 640, 480);
const os = { canvas, novo: true };
const folhas = {};
let cena = 'hora', inicio = 0, ultimo = -1, pedido = 0;

async function escolher(nome) {
  const meu = ++pedido;
  try { folhas[nome] ??= await carregar(nome); } catch { return; }
  if (meu !== pedido) return;
  cena = nome; inicio = performance.now(); ultimo = -1;
  document.querySelectorAll('.cenas button').forEach((b) => b.setAttribute('aria-pressed', b.dataset.c === nome));
}
async function carregar(nome) { const i = new Image(); i.src = `cenas/${nome}.webp`; await i.decode(); return i; }

const caixa = $('.cenas');
for (const [k, [nome]] of Object.entries(CENAS)) {
  const b = Object.assign(document.createElement('button'), { type: 'button', textContent: nome });
  b.dataset.c = k; b.onclick = () => { contar('3d-trocar-cena'); escolher(k); if (palco.getBoundingClientRect().top < 40) palco.scrollIntoView({ block: 'start' }); }; caixa.append(b);
}

const palco = $('#palco'), dica = $('#dica'), padrao = dica.textContent;
const st = new Stage(palco, os);
if (!st.ok) { palco.innerHTML = '<img src="fotos/frente.jpg" alt="O relógio visto de frente">'; dica.textContent = 'Seu navegador não abriu o 3D. Esta é a foto do relógio pronto.'; document.querySelectorAll('.botoes,.cenas').forEach((e) => (e.hidden = true, e.style.display = 'none')); }
else {
  $('#espera')?.remove();
  const joy = controleNaMesa(st), largo = () => palco.clientWidth / palco.clientHeight > 1.45;
  const desm = $('#desmontar'), luz = $('#luz');
  const vista = () => { const a = palco.clientWidth / palco.clientHeight; joy.arruma(largo()); st.setView(st.explodeT > 0 ? { rotX: 0.2, dist: 27 * Math.max(1, 1.3 / a), y: 0.6, x: 0 } : largo() ? { rotX: 0.2, dist: 26 * Math.max(1, 1.95 / a), y: -0.5, x: 0 } : { rotX: 0.56, dist: 39 * Math.max(1, 1.15 / a), y: -0.7, x: 0 }); };
  st.setView({ rotY: -0.5 }); vista(); Object.assign(st.view, st.viewT); new ResizeObserver(vista).observe(palco);
  const mostrar = () => { if (palco.getBoundingClientRect().top < 40) palco.scrollIntoView({ block: 'start' }); };   // no celular, o modelo pode estar fora da vista
  desm.onclick = () => { contar('3d-desmontar'); st.explodeT = st.explodeT ? 0 : 1; desm.setAttribute('aria-pressed', !!st.explodeT); desm.textContent = st.explodeT ? 'Montar de volta' : 'Desmontar'; vista(); mostrar(); };
  luz.onclick = () => { contar('3d-acender-luz'); st.luz = !st.luz; luz.setAttribute('aria-pressed', st.luz); luz.textContent = st.luz ? 'Apagar a luz' : 'Acender a luz'; mostrar(); };
  st.on('joystick', () => { contar('3d-controle'); if (cena !== 'jogo') escolher('jogo'); dica.innerHTML = 'O controle sem fio joga na tela do relógio. <a href="controle.html">Desmonte o controle em 3D</a>.'; });
  st.on('hover', (k) => { if (k === 'joystick') return; if (k) dica.textContent = `${PARTS[k].nome}: ${PARTS[k].info}`; else if (matchMedia('(hover:hover)').matches && !dica.querySelector('a')) dica.textContent = padrao; });
  st.controls.addEventListener('change', () => { if (st.userOrbit) contar('3d-girar'); });
  st.on('screen-tap', () => { contar('3d-trocar-cena'); const n = Object.keys(CENAS); escolher(n[(n.indexOf(cena) + 1) % n.length]); });
  let visivel = true, antes = 0;
  new IntersectionObserver(([e]) => (visivel = e.isIntersecting)).observe(palco);
  const quadro = (t) => {
    requestAnimationFrame(quadro);
    if (!visivel) return;
    const f = folhas[cena], [, n, col, fps] = CENAS[cena];
    if (f) {
      const i = calmo ? 0 : Math.floor(Math.max(0, t - inicio) / 1000 * fps) % n;
      if (i !== ultimo) { ultimo = i; cx.drawImage(f, (i % col) * 320, Math.floor(i / col) * 240, 320, 240, 0, 0, 640, 480); os.novo = true; }
    }
    if (!calmo && !st.explodeT) st.viewT.rotY = -0.12 + Math.sin(t / 3800) * (largo() ? 0.32 : 0.26);
    if (st.explodeT) st.viewT.rotY = -0.45;
    joy.quadro(Math.min(0.05, (t - antes) / 1000)); st.update(Math.min(0.05, (t - antes) / 1000), t / 1000); antes = t;
  };
  escolher('hora'); requestAnimationFrame(quadro);
  window.palco3d = st;
}

document.querySelectorAll('.setas button').forEach((b) => (b.onclick = () => { const r = b.closest('section').querySelector('.rolo'); r.scrollBy({ left: +b.dataset.d * r.firstElementChild.offsetWidth * 1.1, behavior: 'smooth' }); }));
$('#copiar').onclick = async (e) => {
  const u = location.origin + location.pathname;
  try { await navigator.clipboard.writeText(u); e.target.textContent = 'Endereço copiado'; } catch { $('#endereco').textContent = u; }
};
