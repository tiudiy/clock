// stage3d.js — o relógio em 3D, montado só com código (sem arquivo de modelo).
// Placa ES3C28P (tela 2,8" touch) presa numa gaiola de latão, com alto-falante, bateria e um farol RGB.
// A tela do modelo mostra AO VIVO o canvas do sistema (os.canvas) — e dá para tocar nela.

import * as THREE from 'three';
import { OrbitControls } from './vendor/OrbitControls.js';
import { RoomEnvironment } from './vendor/RoomEnvironment.js';
import { Emitter, clamp, damp } from './util.js';
import { SW, SH } from './os.js';

export const PARTS = {
  tela: { nome: 'Tela IPS 2,8" 240×320', info: 'Driver ILI9341V em SPI (IO10 CS, IO46 DC, IO12 SCK, IO11 MOSI). Toque capacitivo FT6336G via I2C (IO16 SDA, IO15 SCL).' },
  placa: { nome: 'ESP32-S3 (N16R8)', info: 'Dois núcleos a 240 MHz, 16 MB de flash, 8 MB de PSRAM, Wi-Fi e Bluetooth 5. É o cérebro: desenha a tela, lê o toque e o microfone.' },
  mic: { nome: 'Microfone MEMS', info: 'Entra pelo codec de áudio ES8311 (I2S). Detecta palmas, sopro e volume: o operário reage ao som.' },
  falante: { nome: 'Alto-falante 8 Ω', info: 'Sai pelo amplificador FM8002E (IO1 liga o amplificador). Toca o alarme que vai subindo, o sino da hora e os efeitos.' },
  bateria: { nome: 'Bateria Li-Po 3,7 V', info: 'Conector de 1,25 mm na própria placa. O carregador TP4054 já vem nela; a tensão é lida no IO9.' },
  farol: { nome: 'Farol RGB (WS2812)', info: 'LED endereçável no IO42. Acende junto com o despertar e muda de cor com o tema.' },
  gaiola: { nome: 'Gaiola de latão', info: 'Varetas de latão de 2 mm soldadas nos cantos. Segura tudo sem caixa e sem parafuso.' },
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
    r.toneMapping = THREE.ACESFilmicToneMapping;
    r.toneMappingExposure = 1.05;
    this.container.appendChild(r.domElement);
    r.domElement.classList.add('stage-canvas');

    const scene = (this.scene = new THREE.Scene());
    const pmrem = new THREE.PMREMGenerator(r);
    scene.environment = pmrem.fromScene(new RoomEnvironment(), 0.04).texture;

    this.camera = new THREE.PerspectiveCamera(32, 1, 0.1, 100);
    this.camera.position.set(0, 1.5, 15);

    const controls = (this.controls = new OrbitControls(this.camera, r.domElement));
    controls.enableDamping = true; controls.dampingFactor = 0.08;
    controls.enablePan = false; controls.enableZoom = true; controls.minDistance = 10; controls.maxDistance = 40;
    controls.rotateSpeed = 0.7;
    controls.minPolarAngle = 0.35; controls.maxPolarAngle = 1.75;
    controls.addEventListener('start', () => { this.userOrbit = true; clearTimeout(this._orbitT); });
    controls.addEventListener('end', () => { this._orbitT = setTimeout(() => (this.userOrbit = false), 2500); });

    scene.add(new THREE.HemisphereLight(0xbfd4ff, 0x2a1a10, 0.6));
    const key = new THREE.DirectionalLight(0xfff1dd, 2.2); key.position.set(5, 8, 7); scene.add(key);
    const rim = new THREE.DirectionalLight(0x88aaff, 1.2); rim.position.set(-6, 3, -6); scene.add(rim);

    this.root = new THREE.Group(); scene.add(this.root);
    this.parts = {};
    this.build();

    // Sombra suave no "chão"
    const sc = document.createElement('canvas'); sc.width = sc.height = 128;
    const g = sc.getContext('2d'), gr = g.createRadialGradient(64, 64, 4, 64, 64, 64);
    gr.addColorStop(0, 'rgba(0,0,0,.55)'); gr.addColorStop(1, 'rgba(0,0,0,0)'); g.fillStyle = gr; g.fillRect(0, 0, 128, 128);
    const sh = new THREE.Mesh(new THREE.PlaneGeometry(14, 8), new THREE.MeshBasicMaterial({ map: new THREE.CanvasTexture(sc), transparent: true, depthWrite: false }));
    sh.rotation.x = -Math.PI / 2; sh.position.y = -3.62; this.root.add(sh); this.shadow = sh;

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
    const brass = this.mat(0xc9a14a, { metal: 1, rough: 0.28 });
    const pcb = this.mat(0x101418, { rough: 0.5 });
    const silver = this.mat(0xcfd3d8, { metal: 1, rough: 0.3 });
    const black = this.mat(0x0b0b0e, { rough: 0.35 });

    // ── Tela (com a textura viva) ──
    const tela = this.part('tela', [0, 0, 2.6]);
    const bez = new THREE.Mesh(new THREE.BoxGeometry(7.0, 5.4, 0.25), black); bez.position.z = 0.55; tela.add(bez);
    this.tex = new THREE.CanvasTexture(this.os.canvas);
    this.tex.colorSpace = THREE.SRGBColorSpace; this.tex.anisotropy = 4; this.tex.minFilter = THREE.LinearFilter;
    this.screenMat = new THREE.MeshBasicMaterial({ map: this.tex, toneMapped: false });
    const scr = (this.screen = new THREE.Mesh(new THREE.PlaneGeometry(5.76, 4.32), this.screenMat));
    scr.position.z = 0.69; tela.add(scr);
    const glass = new THREE.Mesh(new THREE.PlaneGeometry(6.9, 5.3), new THREE.MeshPhysicalMaterial({ color: 0xffffff, transparent: true, opacity: 0.08, roughness: 0.05, metalness: 0, clearcoat: 1 }));
    glass.position.z = 0.7; tela.add(glass);

    // ── Placa: PCB, módulo ESP32-S3, USB-C, conectores ──
    const placa = this.part('placa', [0, 0, 0.6]);
    const board = new THREE.Mesh(new THREE.BoxGeometry(8.6, 5.0, 0.16), pcb); board.position.z = 0.3; placa.add(board);
    const mod = new THREE.Mesh(new THREE.BoxGeometry(1.8, 2.5, 0.3), silver); mod.position.set(-1.6, 0.4, 0.06); placa.add(mod);
    const ant = new THREE.Mesh(new THREE.BoxGeometry(1.8, 0.6, 0.1), this.mat(0x1d2a20)); ant.position.set(-1.6, 1.95, 0.16); placa.add(ant);
    const usb = new THREE.Mesh(new THREE.BoxGeometry(0.9, 0.35, 0.7), silver); usb.position.set(4.05, -1.4, 0.15); usb.rotation.y = Math.PI / 2; placa.add(usb);
    for (let i = 0; i < 4; i++) { const cn = new THREE.Mesh(new THREE.BoxGeometry(0.7, 0.45, 0.4), this.mat(0xf2f2ee, { rough: 0.7 })); cn.position.set(0.6 + i * 0.95, -2.0, 0.05); placa.add(cn); }
    for (let i = 0; i < 14; i++) { const ch = new THREE.Mesh(new THREE.BoxGeometry(0.25, 0.15, 0.08), black); ch.position.set(1 + (i % 7) * 0.4, 1.2 - Math.floor(i / 7) * 0.5, 0.18); placa.add(ch); }
    const codec = new THREE.Mesh(new THREE.BoxGeometry(0.5, 0.5, 0.1), black); codec.position.set(1.2, 0.2, 0.16); placa.add(codec);
    // botões BOOT/RESET
    [[3.4, 1.6], [3.4, 0.9]].forEach(([x, y]) => { const b = new THREE.Mesh(new THREE.CylinderGeometry(0.16, 0.16, 0.18, 12), black); b.rotation.x = Math.PI / 2; b.position.set(x, y, 0.15); placa.add(b); });
    this.boardLed = new THREE.Mesh(new THREE.BoxGeometry(0.22, 0.22, 0.1), this.mat(0xffffff, { emissive: 0x19aaff, emissiveIntensity: 2 })); this.boardLed.position.set(3.4, 0.2, 0.18); placa.add(this.boardLed);

    // ── Microfone (pequeno, na placa) ──
    const mic = this.part('mic', [-1.4, -1.8, 1.4]);
    const micM = new THREE.Mesh(new THREE.BoxGeometry(0.4, 0.3, 0.14), silver); micM.position.set(2.6, -1.0, 0.16); mic.add(micM);
    const micHole = new THREE.Mesh(new THREE.CylinderGeometry(0.06, 0.06, 0.02, 10), black); micHole.rotation.x = Math.PI / 2; micHole.position.set(2.6, -1.0, 0.24); mic.add(micHole);
    this.micRing = new THREE.Mesh(new THREE.TorusGeometry(0.35, 0.03, 8, 32), new THREE.MeshBasicMaterial({ color: 0x28f0aa, transparent: true, opacity: 0 }));
    this.micRing.position.set(2.6, -1.0, 0.3); mic.add(this.micRing);

    // ── Alto-falante ──
    const fal = this.part('falante', [2.8, 0, -2.4]);
    const fz = -0.6;
    const can = new THREE.Mesh(new THREE.CylinderGeometry(1.25, 1.25, 0.45, 40), black); can.rotation.x = Math.PI / 2; can.position.set(2.0, 0, fz); fal.add(can);
    const cone = new THREE.Mesh(new THREE.CylinderGeometry(1.0, 0.4, 0.2, 40, 1, true), this.mat(0x22252b, { rough: 0.9 })); cone.rotation.x = -Math.PI / 2; cone.position.set(2.0, 0, fz - 0.3); fal.add(cone);
    this.cone = cone;
    const magnet = new THREE.Mesh(new THREE.CylinderGeometry(0.6, 0.6, 0.35, 32), silver); magnet.rotation.x = Math.PI / 2; magnet.position.set(2.0, 0, fz + 0.38); fal.add(magnet);

    // ── Bateria ──
    const bat = this.part('bateria', [-2.8, 0, -2.6]);
    const pouch = new THREE.Mesh(new THREE.BoxGeometry(3.0, 3.8, 0.55), this.mat(0xb8bcc4, { metal: 0.8, rough: 0.35 })); pouch.position.set(-2.0, 0, -0.7); bat.add(pouch);
    const lbl = new THREE.Mesh(new THREE.PlaneGeometry(2.4, 1.2), this.mat(0x2a6cff, { rough: 0.6 })); lbl.position.set(-2.0, 0.6, -0.97); lbl.rotation.y = Math.PI; bat.add(lbl);
    // fios
    const wire = (pts, col) => { const c = new THREE.CatmullRomCurve3(pts.map((p) => new THREE.Vector3(...p))); return new THREE.Mesh(new THREE.TubeGeometry(c, 20, 0.04, 6), this.mat(col, { rough: 0.6 })); };
    bat.add(wire([[-1, 1.8, -0.7], [-0.4, 2.3, -0.3], [0.2, 2.2, 0.2]], 0xd83030));
    bat.add(wire([[-1.2, 1.8, -0.7], [-0.6, 2.4, -0.3], [0.0, 2.2, 0.2]], 0x111111));
    fal.add(wire([[2.6, -1.0, fz], [3.2, -1.8, -0.2], [2.9, -2.1, 0.2]], 0xd83030));

    // ── Gaiola de latão ──
    const cage = this.part('gaiola', [0, 0, 0]);
    const X = 4.9, Y = 3.4, Z0 = -1.6, Z1 = 1.25, R = 0.06;
    const rod = (a, b) => {
      const va = new THREE.Vector3(...a), vb = new THREE.Vector3(...b), len = va.distanceTo(vb);
      const m = new THREE.Mesh(new THREE.CylinderGeometry(R, R, len, 10), brass);
      m.position.copy(va).add(vb).multiplyScalar(0.5);
      m.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), vb.clone().sub(va).normalize());
      cage.add(m);
    };
    const corners = [];
    for (const x of [-X, X]) for (const y of [-Y, Y]) for (const z of [Z0, Z1]) corners.push([x, y, z]);
    for (let i = 0; i < 8; i++) for (let j = i + 1; j < 8; j++) { let diff = 0; for (let k = 0; k < 3; k++) if (corners[i][k] !== corners[j][k]) diff++; if (diff === 1) rod(corners[i], corners[j]); }
    corners.forEach((c) => { const s = new THREE.Mesh(new THREE.SphereGeometry(R * 2.4, 12, 10), brass); s.position.set(...c); cage.add(s); });
    // presilhas que seguram a placa
    for (const x of [-4.3, 4.3]) for (const y of [-2.5, 2.5]) { rod([x, y, 0.3], [Math.sign(x) * X, Math.sign(y) * Y, 0.3]); }
    // pés
    for (const x of [-X, X]) for (const z of [Z0, Z1]) { const f = new THREE.Mesh(new THREE.CylinderGeometry(0.14, 0.2, 0.2, 16), brass); f.position.set(x, -Y - 0.12, z); cage.add(f); }

    // ── Farol num mastro ──
    const farol = this.part('farol', [0, 1.6, 0]);
    const mx = X, mz = Z0;
    const mast = new THREE.Mesh(new THREE.CylinderGeometry(R, R, 2.4, 10), brass); mast.position.set(mx, Y + 1.2, mz); farol.add(mast);
    this.ledMat = new THREE.MeshStandardMaterial({ color: 0xffffff, emissive: 0x19aaff, emissiveIntensity: 2, roughness: 0.2, transparent: true, opacity: 0.95 });
    this.led = new THREE.Mesh(new THREE.SphereGeometry(0.28, 24, 16), this.ledMat); this.led.position.set(mx, Y + 2.55, mz); farol.add(this.led);
    this.ledLight = new THREE.PointLight(0x19aaff, 4, 9, 1.5); this.ledLight.position.copy(this.led.position); farol.add(this.ledLight);
    const haloC = document.createElement('canvas'); haloC.width = haloC.height = 64;
    const hg = haloC.getContext('2d'), hgr = hg.createRadialGradient(32, 32, 0, 32, 32, 32); hgr.addColorStop(0, 'rgba(255,255,255,1)'); hgr.addColorStop(1, 'rgba(255,255,255,0)'); hg.fillStyle = hgr; hg.fillRect(0, 0, 64, 64);
    this.halo = new THREE.Sprite(new THREE.SpriteMaterial({ map: new THREE.CanvasTexture(haloC), color: 0x19aaff, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false }));
    this.halo.scale.set(2.2, 2.2, 1); this.halo.position.copy(this.led.position); farol.add(this.halo);

    this.root.position.y = 0.2;
  }

  setLedColor(hex) { const c = new THREE.Color(hex); this.ledMat.emissive.copy(c); this.ledLight.color.copy(c); this.halo.material.color.copy(c); this.boardLed.material.emissive.copy(c); }

  setView(v) { Object.assign(this.viewT, v); }

  // ─── Ponteiro: tocar na tela 3D e passar o mouse nas peças ───
  bindPointer() {
    const el = this.renderer.domElement;
    const toNdc = (e) => { const r = el.getBoundingClientRect(); this.ndc.set(((e.clientX - r.left) / r.width) * 2 - 1, -((e.clientY - r.top) / r.height) * 2 + 1); };
    const hitScreen = () => { this.ray.setFromCamera(this.ndc, this.camera); const h = this.ray.intersectObject(this.screen)[0]; return h ? { x: h.uv.x * SW, y: (1 - h.uv.y) * SH } : null; };
    el.addEventListener('pointerdown', (e) => {
      toNdc(e);
      const p = hitScreen();
      if (p && this.explode < 0.3) { this.screenDown = true; this.controls.enabled = false; el.setPointerCapture(e.pointerId); this.os.pointer('down', p.x, p.y); this.emit('screen-touch'); }
    });
    el.addEventListener('pointermove', (e) => {
      toNdc(e);
      if (this.screenDown) { const p = hitScreen(); if (p) this.os.pointer('move', p.x, p.y); return; }
      this.ray.setFromCamera(this.ndc, this.camera);
      const hits = this.ray.intersectObjects(Object.values(this.parts), true);
      let key = null;
      if (hits.length) { let o = hits[0].object; while (o && !o.userData.key) o = o.parent; key = o?.userData.key ?? null; }
      const overScreen = hitScreen() && this.explode < 0.3;
      el.style.cursor = overScreen ? 'pointer' : 'grab';
      if (key !== this.hover) { this.hover = key; this.emit('hover', key); }
    });
    const up = (e) => {
      if (!this.screenDown) return;
      toNdc(e); const p = hitScreen() || { x: SW / 2, y: SH / 2 };
      this.os.pointer('up', p.x, p.y); this.screenDown = false; this.controls.enabled = true;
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
    this.tex.needsUpdate = true;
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
    // Farol pulsando; alto-falante vibrando com o som; anel do microfone com o volume
    const pulse = 1.6 + Math.sin(t * 2) * 0.4 + this.ledBoost * 6;
    this.ledMat.emissiveIntensity = pulse; this.ledLight.intensity = 2 + pulse * 1.5; this.halo.scale.setScalar(1.6 + pulse * 0.35);
    this.cone.position.z = -0.9 + Math.sin(t * 60) * 0.03 * this.ledBoost;
    this.micLevel = this.micLevel ?? 0;
    this.micRing.material.opacity = clamp(this.micLevel * 2, 0, 0.9);
    this.micRing.scale.setScalar(1 + this.micLevel * 1.5);
    this.renderer.render(this.scene, this.camera);
  }
}
