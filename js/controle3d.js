// controle3d.js — o controle sem fio em 3D, desenhado a partir das fotos do que foi montado (docs/fotos/controle-*).
// 1 unidade = 1 cm. As medidas das peças são as nominais; as posições foram tiradas das fotos, então são aproximadas.
// Frente do controle em +z. As peças coladas ficam atrás: "atras(bx, y, z)" usa a direita de quem olha por trás.
import * as THREE from './vendor/three.module.min.js';
import { Stage } from './stage3d.js';

export const PECAS = {
  controle: { nome: 'Controle USB', curto: 'Controle', info: 'Um controle comum de cabo, no formato Super Nintendo. Não foi aberto: só o cabo foi cortado.' },
  cabo: { nome: 'Cabo do controle', curto: 'Cabo USB', info: 'Os 4 fios dele vão para o ESP32-C3: alimentação, GND e os dois de dados.' },
  c3: { nome: 'ESP32-C3 Super Mini', curto: 'ESP32-C3', info: 'Lê os botões pelo fio USB e manda para o relógio pelo ar, por ESP-NOW.' },
  carregador: { nome: 'Módulo de carga TP4056', curto: 'Carregador', info: 'Plaquinha com USB-C que carrega a bateria. A das fotos é a HW-373 V1.2.1.' },
  chave: { nome: 'Chave de alavanca', curto: 'Chave', info: 'Liga e desliga o controle.' },
  bateria: { nome: 'Bateria de lítio', curto: 'Bateria', info: 'Uma célula de 3,7 V e 1.200 mAh. Veja os cuidados nesta página antes de copiar.' },
};

export class Controle extends Stage {
  constructor(container) { super(container, null); }

  build() {
    const M = (c, o) => this.mat(c, o);
    const cinza = M(0x9d9c9c, { rough: 0.72 }), escuro = M(0x4b4a49, { rough: 0.75 }), preto = M(0x1d1f22, { rough: 0.5 });
    const metal = M(0xcfd3d8, { metal: 1, rough: 0.28 }), azul = M(0x0a3a8c, { rough: 0.5 }), solda = M(0xc4c7cb, { metal: 1, rough: 0.42 }), ouro = M(0xc99a3a, { metal: 1, rough: 0.4 });
    for (const m of [cinza, escuro, preto]) m.envMapIntensity = 0.55;
    const mesh = (g, geo, mat, pos, rot) => { const m = new THREE.Mesh(geo, mat); if (pos) m.position.set(...pos); if (rot) m.rotation.set(...rot); g.add(m); return m; };
    const box = (g, w, h, d, mat, pos, rot) => mesh(g, new THREE.BoxGeometry(w, h, d), mat, pos, rot);
    const atras = (bx, y, z) => new THREE.Vector3(-bx, y, z);
    const fio = (g, pts, cor, r = 0.05, n = 48) => mesh(g, new THREE.TubeGeometry(new THREE.CatmullRomCurve3(pts.map((p) => atras(...p))), n, r, 10), typeof cor === 'number' ? M(cor, { rough: 0.55 }) : cor);
    const texto = (g, linhas, w, h, pos, rot, { cor = '#fff', fundo = null, px = 46, peso = 'bold' } = {}) => {
      const c = document.createElement('canvas'); c.width = Math.round(w * 160); c.height = Math.round(h * 160);
      const x = c.getContext('2d'); if (fundo) { x.fillStyle = fundo; x.fillRect(0, 0, c.width, c.height); }
      x.fillStyle = cor; x.font = `${peso} ${px}px Arial, sans-serif`; x.textAlign = 'center'; x.textBaseline = 'middle';
      linhas.forEach((l, i) => x.fillText(l, c.width / 2, c.height * (i + 0.5) / linhas.length));
      const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 4;
      return mesh(g, new THREE.PlaneGeometry(w, h), new THREE.MeshBasicMaterial({ map: t, transparent: !fundo, toneMapped: false }), pos, rot);
    };
    const VIRA = [0, Math.PI, 0];                      // de frente para quem olha por trás

    // ── Corpo: dois círculos ligados por uma faixa, mais estreita embaixo ──
    const con = this.part('controle', [0, 0, 1.6]);
    const contorno = (r, topo, base) => {
      const s = new THREE.Shape(), C = 4.05, g = THREE.MathUtils.degToRad;
      s.moveTo(-C, topo); s.lineTo(C, topo); s.absarc(C, 0, r, g(90), g(-128), true);
      s.quadraticCurveTo(1.35, base, 0.6, base); s.lineTo(-0.6, base); s.quadraticCurveTo(-1.35, base, -C + r * Math.cos(g(-52)), r * Math.sin(g(-52)));
      s.absarc(-C, 0, r, g(-52), g(-270), true); return s;
    };
    const casca = (z, d) => mesh(con, new THREE.ExtrudeGeometry(contorno(2.8, 2.8, -1.75), { depth: d, bevelEnabled: true, bevelSize: 0.35, bevelThickness: 0.4, bevelSegments: 6, curveSegments: 48 }), cinza, [0, 0, z]);
    casca(-0.02, 0.62); casca(-0.72, 0.62);            // frente e fundo, com a emenda no meio
    const F = 1.0, T = -1.12;                          // face da frente e face de trás
    // L e R: acompanham a curva do ombro
    const omb = new THREE.Shape(); omb.moveTo(2.3, 3.0); omb.lineTo(2.3, 3.36); omb.lineTo(4.05, 3.36); omb.absarc(4.05, 0, 3.36, Math.PI / 2, 0.95, true); omb.absarc(4.05, 0, 3.0, 0.95, Math.PI / 2, false);
    for (const k of [1, -1]) { const g = new THREE.Group(); mesh(g, new THREE.ExtrudeGeometry(omb, { depth: 0.75, bevelEnabled: true, bevelSize: 0.06, bevelThickness: 0.1, bevelSegments: 3, curveSegments: 32 }), cinza, [0, 0, -0.45]); if (k < 0) { g.rotation.y = Math.PI; g.position.z = -0.12; } con.add(g); }
    // direcional
    mesh(con, new THREE.TorusGeometry(1.62, 0.03, 8, 64), M(0x7f7e7e, { rough: 0.8 }), [-4.05, 0, F]);
    this.botoes = [];
    const botao = (nome, pos, monta) => { const g = new THREE.Group(); g.position.set(...pos); g.userData = { botao: nome, z: pos[2], k: 0 }; monta(g); con.add(g); this.botoes.push(g); return g; };
    botao('Direcional', [-4.05, 0, F + 0.12], (g) => {
      const s = new THREE.Shape([[-0.42, -1.2], [0.42, -1.2], [0.42, -0.42], [1.2, -0.42], [1.2, 0.42], [0.42, 0.42], [0.42, 1.2], [-0.42, 1.2], [-0.42, 0.42], [-1.2, 0.42], [-1.2, -0.42], [-0.42, -0.42]].map((p) => new THREE.Vector2(...p)));
      mesh(g, new THREE.ExtrudeGeometry(s, { depth: 0.28, bevelEnabled: true, bevelSize: 0.05, bevelThickness: 0.06, bevelSegments: 3 }), preto, [0, 0, -0.14]);
      for (let i = 0; i < 4; i++) { const a = i * Math.PI / 2; mesh(g, new THREE.CircleGeometry(0.22, 3), M(0x2e3136, { rough: 0.8 }), [Math.cos(a) * 0.8, Math.sin(a) * 0.8, 0.205], [0, 0, a]); }
    });
    // disco escuro com as duas faixas claras e os quatro botões
    mesh(con, new THREE.CylinderGeometry(2.62, 2.62, 0.05, 72), escuro, [4.05, 0, F + 0.01], [Math.PI / 2, 0, 0]);
    const INC = Math.PI / 4;
    for (const k of [-1, 1]) { const m = mesh(con, new THREE.CapsuleGeometry(0.62, 1.5, 6, 24), cinza, [4.05 + k * 0.52, -k * 0.52, F + 0.02], [0, 0, -INC]); m.scale.z = 0.1; }
    [['A', 1.05, 0.02, 0xd01822], ['B', 0, -1.05, 0xf2b800], ['X', 0, 1.05, 0x1838b8], ['Y', -1.05, 0.02, 0x128a3c]].forEach(([n, x, y, c]) => {
      botao(`Botão ${n}`, [4.05 + x, y, F + 0.16], (g) => { mesh(g, new THREE.CylinderGeometry(0.46, 0.48, 0.34, 40), M(c, { rough: 0.32 }), null, [Math.PI / 2, 0, 0]); const d = mesh(g, new THREE.SphereGeometry(0.46, 32, 10, 0, Math.PI * 2, 0, Math.PI / 2), M(c, { rough: 0.32 }), [0, 0, 0.17], [Math.PI / 2, 0, 0]); d.scale.y = 0.16; });
    });
    [['X', 0.72, 1.72], ['A', 1.95, 0.72], ['Y', -1.95, -0.72], ['B', -0.72, -1.95]].forEach(([l, x, y]) => texto(con, [l], 0.5, 0.5, [4.05 + x, y, F + 0.045], null, { px: 66 }));
    ['Select', 'Start'].forEach((n, i) => {
      botao(n, [-1.1 + i * 1.5, -0.35, F + 0.08], (g) => { const m = mesh(g, new THREE.CapsuleGeometry(0.2, 0.62, 6, 20), preto, null, [0, 0, -INC]); m.scale.z = 0.8; });
      texto(con, [n.toUpperCase()], 1.1, 0.28, [-1.1 + i * 1.5, -1.13, F + 0.012], null, { cor: '#6f6e6e', px: 34 });
    });
    for (const [x, y] of [[-2.9, 1.9], [2.9, 1.9], [-5.6, 0.4], [5.6, 0.4], [-4.4, -1.9], [4.4, -1.9]]) mesh(con, new THREE.CircleGeometry(0.22, 28), M(0x18191b, { rough: 0.9 }), [x, y, T - 0.003], VIRA);

    // ── Cabo: sai por cima, dá a volta e entra no C3 ──
    const cabo = this.part('cabo', [-3.6, 0.5, -1.2]), borracha = M(0x101113, { rough: 0.42 });
    fio(cabo, [[0.5, 2.7, -0.4], [0.75, 3.7, -0.65], [1.9, 4.9, -1.1], [3.5, 4.8, -1.5], [4.6, 3.4, -1.7], [4.6, 1.7, -1.75], [3.5, 0.45, -1.7], [2.2, -0.05, -1.55], [1.75, -0.08, -1.5]], borracha, 0.25, 120);
    [[0xc3202a, 0.09, -0.1, 1.75], [0x15161a, 0.03, -0.43, 1.49], [0xf2f2f2, -0.03, -0.93, 1.49], [0xe8bd22, -0.09, -1.19, 1.49]].forEach(([c, k, bx, y]) => fio(cabo, [[1.8, -0.08 + k, -1.5 + k], [1.1, 0.12 + k * 2, -1.62], [(bx + 1.1) / 2, 0.65 + k * 3, -1.72], [bx, y, -1.62]], c, 0.05));

    // ── ESP32-C3 Super Mini, com o lado de baixo para fora ──
    const c3 = this.part('c3', [0.5, 0.0, -3.0]), P = atras(-1.0, 0.72, -1.52), pp = (bx, y, z) => [P.x - bx, P.y + y, P.z - z];
    box(c3, 2.25, 1.8, 0.12, preto, pp(0, 0, 0));
    for (let i = 0; i < 8; i++) for (const y of [-0.77, 0.77]) { const s = y > 0 && [3, 4, 6].includes(i); mesh(c3, s ? new THREE.SphereGeometry(0.1, 12, 8) : new THREE.CylinderGeometry(0.075, 0.075, 0.14, 14), s ? solda : ouro, pp(-0.95 + i * 0.254, y, s ? 0.07 : 0), s ? null : [Math.PI / 2, 0, 0]); }
    ['0', '1', '2', '3', '4', '3.3', 'G', '5V'].forEach((t, i) => texto(c3, [t], 0.25, 0.2, pp(-0.95 + i * 0.254, 0.56, 0.066), VIRA, { px: 22 }));
    texto(c3, ['ESP32-C3', 'Super Mini'], 1.3, 0.62, pp(-0.38, -0.1, 0.066), VIRA, { cor: '#111', fundo: '#e9ebee', px: 38 });
    box(c3, 0.72, 0.9, 0.32, metal, pp(0.92, 0, -0.2)); box(c3, 0.02, 0.62, 0.16, preto, pp(1.285, 0, -0.2));

    // ── Módulo de carga TP4056 com USB-C ──
    const car = this.part('carregador', [3.3, 1.6, -2.4]), Q = atras(-0.9, 2.42, -1.9), qq = (bx, y, z) => [Q.x - bx, Q.y + y, Q.z - z];
    box(car, 2.8, 1.7, 0.14, azul, qq(0, 0, 0));
    box(car, 0.78, 0.92, 0.33, metal, qq(-1.12, 0.02, 0.22)); box(car, 0.02, 0.64, 0.17, preto, qq(-1.515, 0.02, 0.22));
    box(car, 0.5, 0.4, 0.14, preto, qq(-0.18, -0.02, 0.13)); box(car, 0.3, 0.3, 0.1, preto, qq(0.62, 0.32, 0.11)); box(car, 0.28, 0.55, 0.12, preto, qq(0.62, -0.32, 0.12));
    for (let i = 0; i < 4; i++) for (const y of [-0.27, 0.23]) box(car, 0.05, 0.12, 0.05, solda, qq(-0.36 + i * 0.12, y, 0.09));
    box(car, 0.36, 0.13, 0.08, M(0xf6f3e6, { rough: 0.4 }), qq(-0.5, 0.68, 0.1)); box(car, 0.36, 0.13, 0.08, M(0xf6f3e6, { rough: 0.4 }), qq(-0.02, 0.68, 0.1));
    box(car, 0.14, 0.18, 0.1, M(0xb08a55, { rough: 0.6 }), qq(0.24, 0.12, 0.11));
    for (const y of [0.66, 0.3, -0.3, -0.66]) mesh(car, new THREE.SphereGeometry(0.13, 14, 10), solda, qq(1.2, y, 0.08)).scale.z = 0.5;
    texto(car, ['HW-373 V1.2.1'], 1.2, 0.2, qq(-0.2, -0.73, 0.074), VIRA, { px: 24 });
    texto(car, ['OUT+'], 0.42, 0.18, qq(0.82, 0.66, 0.074), VIRA, { px: 24 }); texto(car, ['OUT-'], 0.42, 0.18, qq(0.82, -0.72, 0.074), VIRA, { px: 24 });

    // ── Chave de alavanca ──
    const cha = this.part('chave', [0.5, 2.3, -2.6]), K = atras(1.45, 1.55, -1.85), kk = (bx, y, z) => [K.x - bx, K.y + y, K.z - z];
    box(cha, 1.3, 0.95, 0.95, M(0x1c49a8, { rough: 0.5 }), kk(0, 0, 0)); box(cha, 1.02, 0.36, 1.02, metal, kk(0, 0.36, 0));
    mesh(cha, new THREE.CylinderGeometry(0.28, 0.28, 0.9, 24), metal, kk(0, 0.98, 0));
    for (let i = 0; i < 9; i++) mesh(cha, new THREE.TorusGeometry(0.285, 0.028, 6, 24), metal, kk(0, 0.62 + i * 0.095, 0), [Math.PI / 2, 0, 0]);
    this.alavanca = new THREE.Group(); this.alavanca.position.set(...kk(0, 1.4, 0)); this.alavanca.rotation.z = 0.14; cha.add(this.alavanca);
    mesh(this.alavanca, new THREE.CylinderGeometry(0.16, 0.1, 1.15, 20), metal, [0, 0.57, 0]); mesh(this.alavanca, new THREE.SphereGeometry(0.16, 20, 12), metal, [0, 1.14, 0]);
    for (const x of [-0.42, 0, 0.42]) box(cha, 0.1, 0.42, 0.04, solda, kk(x, -0.66, 0));
    fio(cha, [[0.3, 3.06, -2.02], [0.55, 3.35, -2.3], [0.78, 2.4, -2.55], [0.85, 1.3, -2.4], [1.0, 0.65, -2.15], [1.3, 0.55, -1.95], [1.45, 0.75, -1.85]], 0xd21f2c, 0.06);

    // ── Bateria: uma célula com capa roxa, deitada ──
    const bat = this.part('bateria', [0, -2.7, -2.4]), B = atras(-0.05, -1.05, -2.06);
    const perfil = [[0, -3.25], [0.82, -3.25], [0.9, -3.17], [0.9, 2.62], [0.85, 2.7], [0.85, 2.8], [0.9, 2.88], [0.9, 3.17], [0.82, 3.25], [0.6, 3.25]].map((p) => new THREE.Vector2(...p));
    mesh(bat, new THREE.LatheGeometry(perfil, 56), M(0x9a3fbe, { rough: 0.3 }), B.toArray(), [0, 0, -Math.PI / 2]);
    mesh(bat, new THREE.CylinderGeometry(0.6, 0.6, 0.02, 32), M(0xe8e6de, { rough: 0.8 }), [B.x + 3.25, B.y, B.z], [0, 0, Math.PI / 2]);
    mesh(bat, new THREE.CylinderGeometry(0.3, 0.32, 0.12, 24), metal, [B.x + 3.31, B.y, B.z], [0, 0, Math.PI / 2]);
    fio(bat, [[-3.4, -1.05, -2.06], [-3.45, -0.5, -2.1], [-2.9, 0.35, -1.95], [-2.35, 1.2, -1.8], [-1.9, 1.75, -1.75]], 0x7a3a22, 0.06);
    fio(bat, [[3.2, -1.05, -2.06], [3.4, -0.7, -1.9], [2.9, 0.2, -1.6], [2.3, 0.7, -1.4], [0.6, 1.7, -1.6]], 0x17181b, 0.06);

    // ── Cola quente: some quando as peças se separam ──
    this.colaMat = new THREE.MeshStandardMaterial({ color: 0xe6e3dc, roughness: 0.15, transparent: true, opacity: 0.42, depthWrite: false });
    this.cola = new THREE.Group(); this.root.add(this.cola);
    [[0.75, 2.3, -1.45, 0.55, 0.8, 0.35], [1.5, 0.75, -1.4, 0.9, 0.55, 0.4], [-2.2, 1.5, -1.5, 0.4, 0.45, 0.4], [-3.1, -0.6, -1.7, 0.45, 0.7, 0.6], [3.05, -0.55, -1.6, 0.6, 0.6, 0.55], [-0.9, -0.2, -1.55, 1.3, 0.25, 0.4], [0.3, 3.0, -1.5, 0.9, 0.3, 0.4]].forEach(([x, y, z, a, b, c]) => { const m = mesh(this.cola, new THREE.IcosahedronGeometry(1, 3), this.colaMat, atras(x, y, z).toArray()); m.scale.set(a, b, c); });
    this.root.position.y = 0.2;
    // luz também por trás, porque é lá que estão as peças
    const tras = new THREE.DirectionalLight(0xfff4e6, 1.9); tras.position.set(-6, 9, -12); this.scene.add(tras);
  }

  // Toque curto: mostra a peça; nos botões da frente, também aperta
  bindPointer() {
    const el = this.renderer.domElement; let ini = null;
    const mira = (e) => {
      const r = el.getBoundingClientRect(); this.ndc.set(((e.clientX - r.left) / r.width) * 2 - 1, -((e.clientY - r.top) / r.height) * 2 + 1); this.ray.setFromCamera(this.ndc, this.camera);
      let o = this.ray.intersectObjects(Object.values(this.parts), true)[0]?.object, b = null;
      while (o && !o.userData.key) { if (o.userData.botao) b = o; o = o.parent; }
      return { peca: o?.userData.key ?? null, botao: b };
    };
    const solta = () => { this.apertado = null; };
    el.addEventListener('pointerdown', (e) => { ini = { x: e.clientX, y: e.clientY }; this.apertado = mira(e).botao; });
    el.addEventListener('pointermove', (e) => {
      if (ini && Math.hypot(e.clientX - ini.x, e.clientY - ini.y) > 8) { ini = null; solta(); }
      if (e.buttons) return;
      const m = mira(e); el.style.cursor = m.botao ? 'pointer' : 'grab';
      if (m.peca !== this.hover) { this.hover = m.peca; this.emit('hover', m.peca); }
    });
    el.addEventListener('pointerup', (e) => { if (ini) { const m = mira(e); if (m.peca) this.emit('peca', m.peca, m.botao?.userData.botao); const b = m.botao; if (b) { this.apertado = b; setTimeout(solta, 160); } } else solta(); ini = null; });
    el.addEventListener('pointercancel', () => { ini = null; solta(); });
    el.addEventListener('pointerleave', () => { ini = null; solta(); if (this.hover) { this.hover = null; this.emit('hover', null); } });
  }

  animar(dt) {
    for (const b of this.botoes) { b.userData.k += ((this.apertado === b ? 1 : 0) - b.userData.k) * (1 - Math.exp(-25 * dt)); b.position.z = b.userData.z - 0.13 * b.userData.k; }
    this.colaMat.opacity = 0.42 * Math.max(0, 1 - this.explode * 4); this.cola.visible = this.colaMat.opacity > 0.01;
  }
}

// Põe o controle inteiro, pousado na mesa, dentro da cena do relógio (página inicial). Vira mais uma peça dela.
// arruma(largo): lado a lado em tela larga; em tela estreita, o controle fica deitado na frente do relógio.
export function controleNaMesa(st) {
  const c = Object.create(Controle.prototype);
  Object.assign(c, { root: new THREE.Group(), parts: {}, scene: { add() {} }, explode: 0, apertado: null });
  c.build();
  for (const p of Object.values(c.parts)) delete p.userData.key;          // aqui ele conta como uma peça só
  const g = st.part('joystick', [0, 0, 0]), apoio = new THREE.Group();
  apoio.rotation.order = 'YXZ'; c.root.position.set(0, 0, 0); apoio.add(c.root); g.add(apoio);
  const s = st.shadow.clone(); s.position.y = -3.47; g.add(s);
  const centro = new THREE.Vector3();
  c.arruma = (largo) => {
    const [x, z, deita, gira] = largo ? [12.3, 1.5, 0.3, -0.45] : [0.3, 13.6, 1.25, -0.12];
    apoio.position.set(x, -0.25, z); apoio.rotation.set(-deita, gira, 0); s.position.x = x; s.position.z = z;
    centro.set(largo ? -6.4 : 0, 0, largo ? 0 : -5.5);
  };
  // ao desmontar o relógio, o controle sai de cena e o relógio volta para o meio
  c.quadro = (dt) => { const k = Math.max(0, 1 - st.explode * 1.7); c.animar(dt); apoio.scale.setScalar(Math.max(k, 0.001)); s.scale.set(1.25 * k + 0.001, 0.85 * k + 0.001, 1); g.visible = k > 0.01; st.root.position.copy(centro).multiplyScalar(1 - st.explode); };
  const el = st.renderer.domElement, ndc = new THREE.Vector2(), ray = new THREE.Raycaster(); let ini = null;
  el.addEventListener('pointerdown', (e) => { ini = { x: e.clientX, y: e.clientY }; });
  el.addEventListener('pointerup', (e) => {
    if (!ini || Math.hypot(e.clientX - ini.x, e.clientY - ini.y) > 8) return;
    const r = el.getBoundingClientRect(); ndc.set(((e.clientX - r.left) / r.width) * 2 - 1, -((e.clientY - r.top) / r.height) * 2 + 1); ray.setFromCamera(ndc, st.camera);
    let o = ray.intersectObjects(Object.values(st.parts), true).find((h) => !h.object.isSprite)?.object, b = null, dele = false;
    while (o) { if (o.userData.botao) b = o; if (o === g) dele = true; o = o.parent; }
    if (dele && g.visible) { if (b) { c.apertado = b; setTimeout(() => (c.apertado = null), 160); } st.emit('joystick', b?.userData.botao); }
  });
  c.grupo = g; return c;
}
