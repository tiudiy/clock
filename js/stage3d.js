// stage3d.js — o relógio em 3D, montado só com código (sem arquivo de modelo).
// Segue as fotos do relógio que foi construído de verdade (docs/fotos): placa ES3C28P inclinada numa estrutura de
// fio de cobre soldado, três células atrás, carregador TP4056, alto-falante, chave, botão amarelo e filamento de LED.
// 1 unidade = 1 cm. As medidas das peças são as nominais; as posições foram tiradas das fotos, então são aproximadas.
// A tela do modelo mostra AO VIVO o canvas do sistema (os.canvas) — e dá para tocar nela e no botão amarelo.

import * as THREE from './vendor/three.module.min.js';
import { OrbitControls } from './vendor/OrbitControls.js';
import { RoomEnvironment } from './vendor/RoomEnvironment.js';

const SW = 320, SH = 240;
const clamp = (v, a, b) => Math.min(b, Math.max(a, v));
const damp = (a, b, k, dt) => a + (b - a) * (1 - Math.exp(-k * dt));
class Emitter {
  constructor() { this.h = {}; }
  on(n, f) { (this.h[n] ??= []).push(f); return this; }
  emit(n, ...a) { (this.h[n] || []).forEach((f) => f(...a)); }
}

export const PARTS = {
  tela: { nome: 'Tela IPS 2,8" 240×320', info: 'Driver ILI9341V em SPI (IO10 CS, IO46 DC, IO12 SCK, IO11 MOSI). Toque capacitivo FT6336G via I2C (IO16 SDA, IO15 SCL).' },
  placa: { nome: 'ESP32-S3 (N16R8)', info: 'Dois núcleos a 240 MHz, 16 MB de flash, 8 MB de PSRAM, Wi-Fi e Bluetooth 5. É o cérebro: desenha a tela, lê o toque e o microfone.' },
  mic: { nome: 'Microfone MEMS', info: 'Entra pelo codec de áudio ES8311 (I2S). Detecta palmas, sopro e volume: o operário reage ao som.' },
  falante: { nome: 'Alto-falante 8 Ω', info: 'Preso na lateral, atrás da placa. Toca o alarme que vai subindo, o sino da hora e os efeitos.' },
  bateria: { nome: 'Três células de 3,7 V', info: '1600 mAh cada, em paralelo: os polos positivos são unidos em cima por fio de cobre. Veja os cuidados na montagem antes de copiar.' },
  carregador: { nome: 'Carregador TP4056', info: 'Plaquinha com USB-C atrás das células. Carrega o conjunto sem usar o USB da tela.' },
  chave: { nome: 'Chave de alavanca', info: 'Desliga só a placa. A luz e o carregador continuam na bateria.' },
  luz: { nome: 'Botão e filamento de LED', info: 'Luz de efeito, ligada direto na bateria.' },
  estrutura: { nome: 'Estrutura de cobre', info: 'Fio grosso de cobre dobrado e soldado. Segura tudo, inclina a tela e serve de pé.' },
};

export class Stage extends Emitter {
  constructor(container, os) {
    super();
    this.os = os;
    this.container = container;
    this.explode = 0; this.explodeT = 0;
    this.view = { rotY: -0.5, rotX: 0.12, dist: 15, y: 0, x: 0 };
    this.viewT = { ...this.view };
    this.ledBoost = 0;
    this.hover = null;
    this.ok = false;
    try { this.init(); this.ok = true; } catch (e) { console.warn('WebGL indisponível', e); }
  }

  init() {
    const r = (this.renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true, powerPreference: 'high-performance' }));
    r.setPixelRatio(Math.min(window.devicePixelRatio, 2));
    r.outputColorSpace = THREE.SRGBColorSpace;
    r.toneMapping = THREE.NeutralToneMapping;
    r.toneMappingExposure = 1.0;
    this.container.appendChild(r.domElement);
    r.domElement.classList.add('stage-canvas');

    const scene = (this.scene = new THREE.Scene());
    const pmrem = new THREE.PMREMGenerator(r);
    scene.environment = pmrem.fromScene(new RoomEnvironment(), 0.04).texture;

    scene.environmentIntensity = 0.62;

    this.camera = new THREE.PerspectiveCamera(32, 1, 0.1, 100);
    this.camera.position.set(0, 1.5, 15);

    const controls = (this.controls = new OrbitControls(this.camera, r.domElement));
    controls.enableDamping = true; controls.dampingFactor = 0.08;
    controls.enablePan = false; controls.enableZoom = false; controls.minDistance = 10; controls.maxDistance = 40;
    controls.rotateSpeed = 0.7;
    controls.minPolarAngle = 0.35; controls.maxPolarAngle = 1.75;
    r.domElement.style.touchAction = 'pan-y';     // no celular, o dedo na vertical rola a página
    controls.addEventListener('start', () => { this.userOrbit = true; clearTimeout(this._orbitT); });
    controls.addEventListener('end', () => { this._orbitT = setTimeout(() => (this.userOrbit = false), 6000); });

    scene.add(new THREE.HemisphereLight(0xbfd4ff, 0x2a1a10, 0.25));
    const key = new THREE.DirectionalLight(0xfff1dd, 1.1); key.position.set(5, 8, 7); scene.add(key);
    const rim = new THREE.DirectionalLight(0x88aaff, 0.8); rim.position.set(-6, 3, -6); scene.add(rim);

    this.root = new THREE.Group(); scene.add(this.root);
    this.parts = {};
    this.build();

    // Sombra suave no "chão"
    const sc = document.createElement('canvas'); sc.width = sc.height = 128;
    const g = sc.getContext('2d'), gr = g.createRadialGradient(64, 64, 4, 64, 64, 64);
    gr.addColorStop(0, 'rgba(0,0,0,.55)'); gr.addColorStop(1, 'rgba(0,0,0,0)'); g.fillStyle = gr; g.fillRect(0, 0, 128, 128);
    const sh = new THREE.Mesh(new THREE.PlaneGeometry(16, 11), new THREE.MeshBasicMaterial({ map: new THREE.CanvasTexture(sc), transparent: true, depthWrite: false }));
    sh.rotation.x = -Math.PI / 2; sh.position.y = -3.5; this.root.add(sh); this.shadow = sh;

    this.ray = new THREE.Raycaster(); this.ndc = new THREE.Vector2();
    this.bindPointer();
    this.resize();
    new ResizeObserver(() => this.resize()).observe(this.container);
  }

  mat(color, { metal = 0, rough = 0.6, emissive, emissiveIntensity = 1 } = {}) {
    return new THREE.MeshStandardMaterial({ color, metalness: metal, roughness: rough, emissive: emissive ?? 0x000000, emissiveIntensity });
  }

  part(key, offset) {
    const g = new THREE.Group(); g.userData = { key, offset: new THREE.Vector3(...offset), base: new THREE.Vector3() };
    this.root.add(g); this.parts[key] = g; return g;
  }

  build() {
    const CHAO = -3.45;                               // altura da mesa
    const INCL = THREE.MathUtils.degToRad(28);        // a tela fica inclinada para trás
    const copper = this.mat(0xb8683a, { metal: 1, rough: 0.32 });
    const solder = this.mat(0xc4c7cb, { metal: 1, rough: 0.42 });
    const steel = this.mat(0xa9aba2, { metal: 1, rough: 0.16 });
    const silver = this.mat(0xcfd3d8, { metal: 1, rough: 0.3 });
    const pcb = this.mat(0x07090c, { rough: 0.6 });
    const blue = this.mat(0x06245a, { rough: 0.5 });
    const black = this.mat(0x050507, { rough: 0.45 });
    const cream = this.mat(0xe9e4d4, { rough: 0.7 });
    const yellow = this.mat(0xf0ac00, { rough: 0.45 });

    const vidro = new THREE.MeshBasicMaterial({ color: 0x08090c, toneMapped: false });   // vidro preto, sem brilho estourado
    black.envMapIntensity = pcb.envMapIntensity = 0.3;
    const V = (p) => new THREE.Vector3(p[0], p[1] + CHAO, p[2]);
    const mesh = (g, geo, mat, pos, rot) => { const m = new THREE.Mesh(geo, mat); if (pos) m.position.set(...pos); if (rot) m.rotation.set(...rot); g.add(m); return m; };
    const box = (g, w, h, d, mat, pos, rot) => mesh(g, new THREE.BoxGeometry(w, h, d), mat, pos, rot);
    // Fio dobrado: segmentos retos com cantos arredondados, como feito no alicate
    const bent = (g, pts, r, mat, bend = 0.35) => {
      const v = pts.map(V), path = new THREE.CurvePath(); let from = v[0];
      for (let i = 1; i < v.length - 1; i++) {
        const k = Math.min(bend, v[i].distanceTo(v[i - 1]) / 2, v[i].distanceTo(v[i + 1]) / 2);
        const a = v[i].clone().lerp(v[i - 1], k / v[i].distanceTo(v[i - 1])), b = v[i].clone().lerp(v[i + 1], k / v[i].distanceTo(v[i + 1]));
        path.add(new THREE.LineCurve3(from, a)); path.add(new THREE.QuadraticBezierCurve3(a, v[i], b)); from = b;
      }
      path.add(new THREE.LineCurve3(from, v[v.length - 1]));
      mesh(g, new THREE.TubeGeometry(path, v.length * 28, r, 10), mat);
      for (const e of [v[0], v[v.length - 1]]) mesh(g, new THREE.SphereGeometry(r, 10, 8), mat, e.toArray());
    };
    const blob = (g, p, sx = 0.2, sy = 0.16, sz = 0.18) => { const m = mesh(g, new THREE.IcosahedronGeometry(1, 2), solder, V(p).toArray()); m.scale.set(sx, sy, sz); };
    const wire = (g, pts, col, r = 0.045) => mesh(g, new THREE.TubeGeometry(new THREE.CatmullRomCurve3(pts.map(V)), 40, r, 8), this.mat(col, { rough: 0.6 }));
    // Peças coladas na placa usam as coordenadas dela: x para o lado, y para cima, z para fora da tela
    const tilted = (g) => { const t = new THREE.Group(); t.position.copy(V([0, 3.1, 1.5])); t.rotation.x = -INCL; g.add(t); return t; };
    const onBoard = (x, y, z = 0) => [x, 3.1 + y * Math.cos(INCL) + z * Math.sin(INCL), 1.5 - y * Math.sin(INCL) + z * Math.cos(INCL)];

    // ── Tela (com a textura viva) ──
    const tela = tilted(this.part('tela', [0, 1.4, 3.4]));
    box(tela, 6.75, 4.9, 0.25, cream, [0.15, 0, 0.21]);
    box(tela, 6.95, 5.02, 0.1, vidro, [0.15, 0, 0.385]);
    this.tex = new THREE.CanvasTexture(this.os.canvas);
    this.tex.colorSpace = THREE.SRGBColorSpace; this.tex.anisotropy = 4; this.tex.minFilter = THREE.LinearFilter;
    this.screenMat = new THREE.MeshBasicMaterial({ map: this.tex, toneMapped: false });
    this.screen = mesh(tela, new THREE.PlaneGeometry(5.76, 4.32), this.screenMat, [0.5, 0.08, 0.442]);
    box(tela, 0.16, 3.4, 0.05, this.mat(0x9a4a04, { rough: 0.8 }), [-3.42, -0.6, 0.12]);      // flat da tela

    // ── Placa: PCB com os furos, módulo ESP32-S3, conectores e botões ──
    const placa = tilted(this.part('placa', [0, 0.5, 1.5]));
    box(placa, 8.6, 5.0, 0.16, pcb);
    for (const x of [-3.92, 3.92]) for (const y of [-2.1, 2.1]) {
      mesh(placa, new THREE.CircleGeometry(0.17, 24), this.mat(0x35506a, { rough: 0.9 }), [x, y, 0.084]);
      mesh(placa, new THREE.RingGeometry(0.17, 0.23, 24), silver, [x, y, 0.085]);
      mesh(placa, new THREE.RingGeometry(0.31, 0.33, 32), this.mat(0xffffff, { rough: 0.8 }), [x, y, 0.085]);
    }
    box(placa, 1.8, 2.5, 0.3, silver, [0.6, 0.2, -0.22]);
    for (let i = 0; i < 14; i++) box(placa, 0.25, 0.15, 0.08, black, [-1.6 + (i % 7) * 0.32, 1.7 - Math.floor(i / 7) * 0.4, -0.12]);
    box(placa, 0.5, 0.5, 0.1, black, [-1.5, 0.5, -0.13]);
    for (const x of [-2.3, -1.2]) box(placa, 0.75, 0.45, 0.45, cream, [x, 1.95, -0.3]);        // conectores
    for (const y of [2.0, 0.9]) { box(placa, 0.42, 0.42, 0.22, cream, [-3.7, y, -0.19]); mesh(placa, new THREE.CylinderGeometry(0.1, 0.1, 0.12, 12), cream, [-3.7, y, -0.34], [Math.PI / 2, 0, 0]); }   // BOOT e RESET
    this.boardLed = box(placa, 0.22, 0.22, 0.1, this.mat(0xffffff, { emissive: 0x19aaff, emissiveIntensity: 2 }), [-2.9, -1.5, -0.13]);
    this.ledLight = new THREE.PointLight(0x19aaff, 1, 7, 1.6); this.ledLight.position.set(-2.4, -1.5, -0.9); placa.add(this.ledLight);

    // ── Microfone (furinho na frente, embaixo à direita) ──
    const mic = tilted(this.part('mic', [1.8, -0.4, 2.6]));
    const mc = document.createElement('canvas'); mc.width = 64; mc.height = 128;
    const mg = mc.getContext('2d'); mg.fillStyle = '#fff'; mg.font = 'bold 34px sans-serif'; mg.translate(32, 64); mg.rotate(Math.PI / 2); mg.textAlign = 'center'; mg.textBaseline = 'middle'; mg.fillText('MIC', 0, 0);
    mesh(mic, new THREE.PlaneGeometry(0.32, 0.64), new THREE.MeshBasicMaterial({ map: new THREE.CanvasTexture(mc), transparent: true }), [4.08, -1.15, 0.09]);
    mesh(mic, new THREE.CylinderGeometry(0.09, 0.09, 0.03, 16), silver, [3.92, -1.55, 0.09], [Math.PI / 2, 0, 0]);
    mesh(mic, new THREE.CylinderGeometry(0.05, 0.05, 0.04, 12), black, [3.92, -1.55, 0.095], [Math.PI / 2, 0, 0]);
    this.micRing = mesh(mic, new THREE.TorusGeometry(0.3, 0.03, 8, 32), new THREE.MeshBasicMaterial({ color: 0x28f0aa, transparent: true, opacity: 0 }), [3.92, -1.55, 0.14]);

    // ── Alto-falante: caixinha preta chanfrada, virada para a esquerda ──
    const fal = this.part('falante', [-3.0, 0, 0]);
    const FX = -4.0, FY = 2.35 + CHAO, FZ = -0.35, cut = 0.45, w = 1.45, h = 1.7;
    const shp = new THREE.Shape([[-w + cut, -h], [w - cut, -h], [w, -h + cut], [w, h - cut], [w - cut, h], [-w + cut, h], [-w, h - cut], [-w, -h + cut]].map((q) => new THREE.Vector2(...q)));
    const caixa = new THREE.Group(); caixa.position.set(FX, FY, FZ); caixa.rotation.y = -Math.PI / 2; fal.add(caixa);
    mesh(caixa, new THREE.ExtrudeGeometry(shp, { depth: 1.2, bevelEnabled: true, bevelSize: 0.05, bevelThickness: 0.05, bevelSegments: 2 }), black, [0, 0, -0.6]);
    mesh(caixa, new THREE.TorusGeometry(1.12, 0.12, 12, 48), this.mat(0x25272b, { rough: 0.85 }), [0, 0, 0.66]);
    this.cone = mesh(caixa, new THREE.SphereGeometry(1.0, 32, 12, 0, Math.PI * 2, 0, 0.75), this.mat(0x8a8210, { metal: 0.35, rough: 0.12 }), [0, 0, 0.28], [Math.PI / 2, 0, 0]);
    this.cone.scale.set(1, 0.5, 1);
    wire(fal, [[-3.35, 1.4, -0.3], [-2.8, 1.0, 0.4], [-2.2, 1.3, 1.2], [-1.7, 2.0, 1.75]], 0xc02828);
    wire(fal, [[-3.35, 1.25, -0.2], [-2.7, 1.2, 0.5], [-2.3, 1.1, 1.3], [-1.6, 2.0, 1.75]], 0x15151a);

    // ── Células: três cilindros de aço em pé, unidos em cima ──
    const bat = this.part('bateria', [0, 3.6, -0.4]);
    const CX = [2.4, 0.55, -1.3], CZ = -1.0;
    const perfil = [[0, 0], [0.8, 0], [0.9, 0.1], [0.9, 5.72], [0.83, 5.8], [0.83, 5.88], [0.9, 5.96], [0.9, 6.4], [0.85, 6.48], [0.74, 6.46], [0.7, 6.34], [0.52, 6.36], [0.4, 6.56], [0.3, 6.6], [0, 6.6]].map((q) => new THREE.Vector2(...q));
    const cel = new THREE.LatheGeometry(perfil, 48);
    // Faixas claras e escuras ao redor, como o reflexo do aço polido nas fotos
    const fx = document.createElement('canvas'); fx.width = 256; fx.height = 1;
    const fg = fx.getContext('2d'), fr = fg.createLinearGradient(0, 0, 256, 0);
    [1, 0.5, 0.9, 0.6, 1, 0.75, 0.45, 0.95, 0.55, 1].forEach((v, i) => fr.addColorStop(i / 9, `rgb(${v * 245 | 0},${v * 247 | 0},${v * 236 | 0})`));
    fg.fillStyle = fr; fg.fillRect(0, 0, 256, 1);
    steel.map = new THREE.CanvasTexture(fx); steel.map.colorSpace = THREE.SRGBColorSpace; steel.color.set(0xffffff);
    for (const x of CX) {
      mesh(bat, cel, steel, V([x, 0, CZ]).toArray());
      mesh(bat, new THREE.TorusGeometry(0.72, 0.045, 8, 40), this.mat(0x55524a, { rough: 0.8 }), V([x, 6.43, CZ]).toArray(), [Math.PI / 2, 0, 0]);
      for (let k = 0; k < 4; k++) { const a = k * Math.PI / 2 + 0.6; box(bat, 0.18, 0.05, 0.12, black, V([x + Math.cos(a) * 0.47, 6.46, CZ + Math.sin(a) * 0.47]).toArray(), [0, -a + Math.PI / 2, 0]); }
      blob(bat, [x, 6.66, CZ], 0.2, 0.13, 0.17);
    }
    for (let i = 0; i < 2; i++) bent(bat, [[CX[i] - 0.1, 6.65, CZ], [CX[i] - 0.1, 7.2, CZ], [CX[i + 1] + 0.1, 7.2, CZ], [CX[i + 1] + 0.1, 6.65, CZ]], 0.06, copper, 0.25);

    // ── Carregador TP4056 com USB-C, atrás das células ──
    const car = this.part('carregador', [-3.0, 2.6, -3.0]);
    const PX = 1.6, PY = 3.95, PZ = -2.72;
    box(car, 2.8, 1.7, 0.12, blue, V([PX, PY, PZ]).toArray());
    box(car, 0.75, 0.9, 0.33, silver, V([PX - 1.08, PY, PZ - 0.2]).toArray());
    box(car, 0.02, 0.62, 0.16, black, V([PX - 1.46, PY, PZ - 0.2]).toArray());
    box(car, 0.5, 0.42, 0.14, black, V([PX + 0.1, PY + 0.05, PZ - 0.12]).toArray());
    box(car, 0.32, 0.45, 0.12, black, V([PX + 0.75, PY + 0.3, PZ - 0.11]).toArray());
    box(car, 0.3, 0.22, 0.12, black, V([PX + 0.75, PY - 0.22, PZ - 0.11]).toArray());
    [[0.2, 0x7dff8a], [-0.3, 0xff6a5a]].forEach(([x, c]) => box(car, 0.18, 0.11, 0.06, this.mat(c, { rough: 0.4 }), V([PX + x, PY - 0.65, PZ - 0.08]).toArray()));
    for (const [x, y] of [[1.2, 0.62], [1.2, 0.2], [1.2, -0.25], [1.2, -0.65]]) box(car, 0.22, 0.2, 0.02, solder, V([PX + x, PY + y, PZ - 0.07]).toArray());
    blob(car, [PX + 1.2, PY - 0.55, PZ - 0.12], 0.2, 0.24, 0.1);
    bent(car, [[2.5, 6.65, CZ], [2.5, 7.25, CZ], [3.3, 7.25, CZ], [3.3, 7.05, -3.05], [3.3, 3.25, -3.05], [2.85, 3.3, -2.85]], 0.06, copper, 0.25);
    bent(car, [[3.5, 5.55, 0.0], [3.6, 7.25, -0.2], [4.1, 7.1, -3.0], [4.1, 3.1, -3.0], [2.85, 3.15, -2.85]], 0.06, copper, 0.25);

    // ── Chave de alavanca ──
    const cha = this.part('chave', [2.8, -0.2, 0.4]);
    box(cha, 1.25, 0.95, 1.2, blue, V([3.92, 4.85, -0.15]).toArray(), [-INCL, 0, 0]);
    const rosca = V([4.98, 4.85, -0.1]).toArray();
    mesh(cha, new THREE.CylinderGeometry(0.27, 0.27, 0.9, 24), silver, rosca, [0, 0, Math.PI / 2]);
    for (let i = 0; i < 9; i++) mesh(cha, new THREE.TorusGeometry(0.28, 0.03, 6, 24), silver, [rosca[0] - 0.38 + i * 0.095, rosca[1], rosca[2]], [0, Math.PI / 2, 0]);
    const alav = new THREE.Group(); alav.position.set(rosca[0] + 0.42, rosca[1], rosca[2]); alav.rotation.z = -0.12; cha.add(alav);
    mesh(alav, new THREE.CylinderGeometry(0.15, 0.1, 1.2, 20), silver, [0.6, 0, 0], [0, 0, -Math.PI / 2]);
    mesh(alav, new THREE.SphereGeometry(0.15, 20, 12), silver, [1.2, 0, 0]);

    // ── Botão amarelo e o filamento de LED que ele acende ──
    const luz = this.part('luz', [1.6, 2.0, -0.4]);
    this.botao = new THREE.Group(); this.botao.position.copy(V([4.1, 5.6, -0.6])); this.botao.rotation.x = -INCL * 0.9; luz.add(this.botao);
    box(this.botao, 1.2, 0.36, 1.2, black);
    this.tampa = new THREE.Group(); this.botao.add(this.tampa);
    mesh(this.tampa, new THREE.CylinderGeometry(0.2, 0.2, 0.4, 16), yellow, [0, 0.32, 0]);
    mesh(this.tampa, new THREE.CylinderGeometry(0.66, 0.66, 0.2, 40), yellow, [0, 0.52, 0]);
    mesh(this.tampa, new THREE.CylinderGeometry(0.56, 0.6, 0.24, 40), yellow, [0, 0.73, 0]);
    this.ledMat = new THREE.MeshStandardMaterial({ color: 0xdcff1a, emissive: 0xc8ff14, emissiveIntensity: 0.25, roughness: 0.4 });
    const l0 = V([4.62, 4.4, -0.55]), l1 = V([4.56, 1.95, 0.95]);
    this.led = mesh(luz, new THREE.CapsuleGeometry(0.075, l0.distanceTo(l1) - 0.15, 6, 12), this.ledMat, l0.clone().lerp(l1, 0.5).toArray());
    this.led.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), l0.clone().sub(l1).normalize());
    this.filLight = new THREE.PointLight(0x9dff1e, 0, 18, 1.3); this.filLight.position.copy(this.led.position).add(new THREE.Vector3(0.25, 0, 0)); luz.add(this.filLight);
    const haloC = document.createElement('canvas'); haloC.width = haloC.height = 64;
    const hg = haloC.getContext('2d'), hgr = hg.createRadialGradient(32, 32, 0, 32, 32, 32); hgr.addColorStop(0, 'rgba(255,255,255,1)'); hgr.addColorStop(1, 'rgba(255,255,255,0)'); hg.fillStyle = hgr; hg.fillRect(0, 0, 64, 64);
    this.halo = new THREE.Sprite(new THREE.SpriteMaterial({ map: new THREE.CanvasTexture(haloC), color: 0x9dff1e, transparent: true, opacity: 0, blending: THREE.AdditiveBlending, depthWrite: false }));
    this.halo.scale.set(5, 5, 1); this.halo.position.copy(this.led.position); luz.add(this.halo);
    // clarão na mesa
    this.clarao = mesh(luz, new THREE.PlaneGeometry(20, 20), new THREE.MeshBasicMaterial({ map: this.halo.material.map, color: 0x5fe01a, transparent: true, opacity: 0, blending: THREE.AdditiveBlending, depthWrite: false }), [5, CHAO - 0.03, 0.4], [-Math.PI / 2, 0, 0]);
    this.filK = 0;

    // ── Estrutura de cobre ──
    const est = this.part('estrutura', [0, 0, 0]);
    const R = 0.125, J = [-4.5, 0.75, 3.15], TR = -2.07;
    // por baixo da placa, sobe pela direita, contorna o botão e vira o trilho de cima, atrás das células
    bent(est, [J, onBoard(-4.2, -2.68), onBoard(4.45, -2.68), onBoard(4.45, 2.35), [5.0, 5.75, -0.4], [5.0, 5.3, TR], [-1.7, 5.3, TR]], R, copper);
    // pé da frente
    bent(est, [J, [-4.5, 0.13, 3.75], [4.6, 0.13, 3.75], onBoard(4.68, -2.4), onBoard(4.68, 1.3)], R, copper);
    // lateral esquerda, trilho de baixo e lateral direita
    bent(est, [J, [-4.4, 0.52, TR], [4.55, 0.52, TR], onBoard(4.68, -0.9)], R, copper);
    bent(est, [[3.6, 5.3, TR], [3.6, 0.52, TR]], R * 0.9, copper);
    bent(est, [[0.35, 5.3, TR], [0.35, 4.6, -2.62]], R * 0.8, copper); bent(est, [[2.7, 5.3, TR], [2.7, 4.65, -2.62]], R * 0.8, copper);
    blob(est, J, 0.2, 0.24, 0.2); blob(est, onBoard(4.6, -0.9), 0.17, 0.4, 0.2); blob(est, onBoard(4.56, 1.5), 0.15, 0.5, 0.2);
    blob(est, [3.6, 5.3, TR], 0.22, 0.17, 0.17); blob(est, [3.6, 0.52, TR], 0.24, 0.18, 0.18); blob(est, [4.56, 1.9, 1.0], 0.16, 0.17, 0.2);
    for (const x of CX) { blob(est, [x, 5.3, TR + 0.06], 0.42, 0.17, 0.16); blob(est, [x, 0.52, TR + 0.06], 0.36, 0.17, 0.16); }
    wire(est, [[-1.65, 5.3, TR], [-2.6, 5.35, -1.7], [-3.1, 5.0, -0.6], [-2.8, 4.7, 0.4], [-2.0, 4.6, 0.5]], 0x15151a, 0.05);

    this.root.position.y = 0;
  }

  // Cor do LED RGB que já vem na placa
  setLedColor(hex) { const c = new THREE.Color(hex); this.ledLight.color.copy(c); this.boardLed.material.emissive.copy(c); }

  setView(v) { Object.assign(this.viewT, v); }

  // ─── Ponteiro: tocar na tela 3D e passar o mouse nas peças ───
  bindPointer() {
    const el = this.renderer.domElement;
    const toNdc = (e) => { const r = el.getBoundingClientRect(); this.ndc.set(((e.clientX - r.left) / r.width) * 2 - 1, -((e.clientY - r.top) / r.height) * 2 + 1); };
    const hitScreen = () => { this.ray.setFromCamera(this.ndc, this.camera); const h = this.ray.intersectObjects(Object.values(this.parts), true).find((x) => !x.object.isSprite); return h?.object === this.screen ? { x: h.uv.x * SW, y: (1 - h.uv.y) * SH } : null; };
    const hitButton = () => {   // o que está na frente, sob o ponteiro, é a tampa amarela?
      this.ray.setFromCamera(this.ndc, this.camera);
      let o = this.ray.intersectObjects(Object.values(this.parts), true).find((h) => !h.object.isSprite)?.object;
      while (o && o !== this.tampa) o = o.parent;
      return !!o;
    };
    el.addEventListener('pointerdown', (e) => {
      toNdc(e);
      if (hitButton()) { this.pressed = true; this.controls.enabled = false; el.setPointerCapture(e.pointerId); return; }
      this.tap = hitScreen() && this.explode < 0.3 ? { x: e.clientX, y: e.clientY } : null;
    });
    el.addEventListener('pointermove', (e) => {
      toNdc(e);
      if (this.tap && Math.hypot(e.clientX - this.tap.x, e.clientY - this.tap.y) > 8) this.tap = null;
      this.ray.setFromCamera(this.ndc, this.camera);
      const hits = this.ray.intersectObjects(Object.values(this.parts), true);
      let key = null;
      if (hits.length) { let o = hits[0].object; while (o && !o.userData.key) o = o.parent; key = o?.userData.key ?? null; }
      const overScreen = hitScreen() && this.explode < 0.3;
      el.style.cursor = overScreen || hitButton() ? 'pointer' : 'grab';
      if (key !== this.hover) { this.hover = key; this.emit('hover', key); }
    });
    const up = (e) => {
      if (this.pressed) { this.pressed = false; this.controls.enabled = true; return; }
      if (this.tap && e.type === 'pointerup') this.emit('screen-tap');
      this.tap = null;
    };
    el.addEventListener('pointerup', up); el.addEventListener('pointercancel', up);
    el.addEventListener('pointerleave', () => { if (this.hover) { this.hover = null; this.emit('hover', null); } });
  }

  resize() {
    if (!this.renderer) return;
    const w = this.container.clientWidth, h = this.container.clientHeight;
    this.renderer.setSize(w, h, false);
    this.camera.aspect = w / h; this.camera.updateProjectionMatrix();
  }

  // Posição na tela (px do container) de cada peça — usada pelas etiquetas HTML.
  labelPositions() {
    const out = {}, w = this.container.clientWidth, h = this.container.clientHeight, v = new THREE.Vector3();
    for (const [k, g] of Object.entries(this.parts)) {
      new THREE.Box3().setFromObject(g).getCenter(v);
      v.project(this.camera);
      out[k] = { x: (v.x * 0.5 + 0.5) * w, y: (-v.y * 0.5 + 0.5) * h, vis: v.z < 1 };
    }
    return out;
  }

  update(dt, t) {
    if (!this.ok) return;
    if (this.os?.novo) { this.tex.needsUpdate = true; this.os.novo = false; }
    // Explosão suave
    this.explode = damp(this.explode, this.explodeT, 5, dt);
    for (const g of Object.values(this.parts)) {
      const e = this.explode;
      g.position.copy(g.userData.offset).multiplyScalar(e);
      const hl = this.hover === g.userData.key && e > 0.3;
      g.scale.setScalar(damp(g.scale.x, hl ? 1.06 : 1, 10, dt));
    }
    // Câmera: segue a "vista" da seção atual, a menos que a pessoa esteja girando
    for (const k of Object.keys(this.view)) this.view[k] = damp(this.view[k], this.viewT[k], 3, dt);
    if (!this.userOrbit) {
      const v = this.view, sway = Math.sin(t * 0.4) * 0.06;
      const ry = v.rotY + sway, rx = v.rotX;
      const pos = new THREE.Vector3(Math.sin(ry) * Math.cos(rx) * v.dist, Math.sin(rx) * v.dist + v.y, Math.cos(ry) * Math.cos(rx) * v.dist);
      this.camera.position.lerp(pos, 1 - Math.exp(-3 * dt));
      this.controls.target.lerp(new THREE.Vector3(v.x, v.y, 0), 1 - Math.exp(-3 * dt));
    }
    this.controls.update();
    this.animar(dt, t);
    this.renderer.render(this.scene, this.camera);
  }

  animar(dt, t) {
    // LED da placa pulsando; filamento aceso enquanto o botão está apertado; cone vibrando com o som
    const pulse = 1.6 + Math.sin(t * 2) * 0.4 + this.ledBoost * 6;
    this.boardLed.material.emissiveIntensity = pulse; this.ledLight.intensity = pulse * 1.6;
    this.filK = damp(this.filK, this.pressed || this.luz ? 1 : 0, 18, dt);
    this.ledMat.emissiveIntensity = 0.25 + this.filK * 9; this.filLight.intensity = this.filK * 60; this.halo.material.opacity = this.filK * 0.6; this.clarao.material.opacity = this.filK * 0.6;
    this.tampa.position.y = -0.12 * this.filK;
    this.cone.position.z = 0.28 + Math.sin(t * 60) * 0.03 * this.ledBoost;
    this.micLevel = this.micLevel ?? 0;
    this.micRing.material.opacity = clamp(this.micLevel * 2, 0, 0.9);
    this.micRing.scale.setScalar(1 + this.micLevel * 1.5);
  }
}
