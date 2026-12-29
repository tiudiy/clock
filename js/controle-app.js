// Topo da página do controle: o modelo 3D, os nomes das peças e os botões.
import { Controle, PECAS } from './controle3d.js';

const $ = (s) => document.querySelector(s);
const contados = new Set();
const contar = (nome) => { if (contados.has(nome) || !window.goatcounter?.count) return; contados.add(nome); window.goatcounter.count({ path: nome, title: nome, event: true }); };
const calmo = matchMedia('(prefers-reduced-motion:reduce)').matches;
const palco = $('#palco'), dica = $('#dica'), padrao = dica.textContent;
const st = new Controle(palco);
if (!st.ok) { palco.innerHTML = '<img src="docs/fotos/controle-atras.jpg" alt="O controle visto por trás, com as peças">'; dica.textContent = 'Seu navegador não abriu o 3D. Esta é a foto da montagem por trás.'; $('.botoes').hidden = true; $('.botoes').style.display = 'none'; }
else {
  $('#espera')?.remove();
  const desm = $('#desmontar'), lado = $('#lado'), FRENTE = -0.45, TRAS = Math.PI - 0.45;
  let base = FRENTE, desde = 0;
  const aberto = () => st.explodeT > 0;
  const vista = () => { const a = palco.clientWidth / palco.clientHeight; st.setView({ rotX: aberto() ? 0.28 : 0.24, dist: aberto() ? 33 * Math.max(1, 1.25 / a) : 25 * Math.max(1, 1.5 / a), y: aberto() ? 0.1 : 0.5, x: 0 }); };
  const texto = () => (aberto() ? 'Toque em uma peça ou no nome dela para saber o que faz.' : padrao);
  const atras = () => Math.cos(base) < 0;
  const rotulo = () => { lado.textContent = atras() ? 'Ver de frente' : 'Ver por trás'; };
  const mostrar = () => setTimeout(() => { if (palco.getBoundingClientRect().top < 40) palco.scrollIntoView({ block: 'start' }); }, 120);
  const vai = (b) => { const v = st.view.rotY, volta = Math.PI * 2; base = b + Math.round((v - b) / volta) * volta; desde = performance.now(); clearTimeout(st._orbitT); st.userOrbit = false; rotulo(); };
  st.setView({ rotY: base }); vista(); Object.assign(st.view, st.viewT); new ResizeObserver(vista).observe(palco);

  // nomes das peças, à vista quando o controle está desmontado
  const nomes = {}, caixa = Object.assign(document.createElement('div'), { className: 'nomes' });
  const falar = (k, extra = '') => { dica.textContent = `${extra}${PECAS[k].nome}: ${PECAS[k].info}`; };
  for (const k in PECAS) { const b = Object.assign(document.createElement('button'), { type: 'button', textContent: PECAS[k].curto }); b.onclick = () => { contar('controle-3d-peca'); falar(k); st.hover = k; }; nomes[k] = b; caixa.append(b); }
  palco.append(caixa);
  const etiquetas = () => {
    const on = aberto() && st.explode > 0.75; caixa.classList.toggle('on', on); caixa.inert = !on;
    if (!on) return;
    const pos = st.labelPositions(), W = palco.clientWidth, H = palco.clientHeight, postas = [];
    for (const [k, p] of Object.entries(pos).sort((a, b) => a[1].y - b[1].y)) {
      const w = nomes[k].offsetWidth, h = nomes[k].offsetHeight; let x = Math.min(W - w - 4, Math.max(4, p.x - w / 2)), y = p.y + (k === 'controle' ? -h / 2 : p.y < H * 0.45 ? -h - H * 0.09 : H * 0.07);
      if (k === 'controle') x = Math.min(W - w - 4, Math.max(4, p.x + (p.x < pos.c3.x ? -1 : 1) * W * 0.13 - w / 2));
      for (let i = 0; i < 6; i++) { const c = postas.find((q) => x < q.x + q.w + 4 && q.x < x + w + 4 && y < q.y + h + 4 && q.y < y + h + 4); if (!c) break; y = c.y + h + 5; }
      y = Math.min(H - h - 4, Math.max(4, y)); postas.push({ x, y, w }); nomes[k].style.transform = `translate(${x.toFixed(1)}px,${y.toFixed(1)}px)`;
    }
  };

  desm.onclick = () => { contar('controle-3d-desmontar'); st.explodeT = aberto() ? 0 : 1; st.hover = null; desm.setAttribute('aria-pressed', aberto()); desm.textContent = aberto() ? 'Montar de volta' : 'Desmontar'; dica.textContent = texto(); if (aberto()) vai(TRAS); vista(); mostrar(); };
  lado.onclick = () => { contar('controle-3d-virar'); vai(atras() ? FRENTE : TRAS); mostrar(); };
  st.on('peca', (k, botao) => { contar('controle-3d-peca'); if (botao) dica.textContent = `${botao}. Cada aperto vai pelo ar até o relógio.`; else falar(k); });
  st.on('hover', (k) => { if (!matchMedia('(hover:hover)').matches) return; if (k) falar(k); else dica.textContent = texto(); });
  // depois de girar com o dedo, o controle fica no lado em que a pessoa deixou
  st.controls.addEventListener('end', () => { const c = st.camera.position; let a = Math.atan2(c.x, c.z); a += Math.round((st.view.rotY - a) / (Math.PI * 2)) * Math.PI * 2; base = st.view.rotY = st.viewT.rotY = a; contar('controle-3d-girar'); rotulo(); clearTimeout(st._orbitT); st._orbitT = setTimeout(() => { st.userOrbit = false; desde = performance.now(); }, 2500); });

  let visivel = true, antes = 0;
  new IntersectionObserver(([e]) => (visivel = e.isIntersecting)).observe(palco);
  const quadro = (t) => {
    requestAnimationFrame(quadro);
    if (!visivel) return;
    st.viewT.rotY = base + (calmo || st.userOrbit ? 0 : Math.sin(Math.max(0, t - desde) / 3800) * (aberto() ? 0.12 : 0.4));
    st.update(Math.min(0.05, (t - antes) / 1000), calmo ? 0 : t / 1000); antes = t; etiquetas();
  };
  rotulo(); requestAnimationFrame(quadro);
  window.palco3d = st;
}
