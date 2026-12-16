// audio.js — o "alto-falante" e o "microfone" do relógio, no navegador.
// Na placa ES3C28P o som sai pelo codec ES8311 + amplificador FM8002E (I2S),
// e o microfone MEMS entra pelo mesmo codec. Aqui usamos a Web Audio API para imitar os dois.

import { Emitter, clamp } from './util.js';

class Audio extends Emitter {
  constructor() {
    super();
    this.ctx = null;
    this.enabled = false;
    this.master = null;
    // Microfone
    this.micOn = false;
    this.level = 0;        // 0..1, volume suavizado
    this.peak = 0;
    this.low = 0;          // energia nas frequências graves (sopro)
    this._blowT = 0;
    this._lastClap = 0;
    this._claps = [];
  }

  _ensure() {
    if (this.ctx) return;
    this.ctx = new (window.AudioContext || window.webkitAudioContext)();
    this.master = this.ctx.createGain();
    this.master.gain.value = 0.35;
    this.master.connect(this.ctx.destination);
  }

  setEnabled(on) {
    this._ensure();
    this.enabled = on;
    if (on && this.ctx.state === 'suspended') this.ctx.resume();
    this.emit('sound', on);
  }

  // Um bipe simples com envelope ADSR.
  tone(freq, dur = 0.12, { type = 'square', vol = 0.25, slide = 0, delay = 0 } = {}) {
    if (!this.enabled || !this.ctx) return;
    const t = this.ctx.currentTime + delay;
    const o = this.ctx.createOscillator();
    const g = this.ctx.createGain();
    o.type = type;
    o.frequency.setValueAtTime(freq, t);
    if (slide) o.frequency.exponentialRampToValueAtTime(Math.max(30, freq + slide), t + dur);
    g.gain.setValueAtTime(0, t);
    g.gain.linearRampToValueAtTime(vol, t + 0.008);
    g.gain.exponentialRampToValueAtTime(0.0001, t + dur);
    o.connect(g).connect(this.master);
    o.start(t);
    o.stop(t + dur + 0.02);
  }

  noise(dur = 0.2, { vol = 0.2, filter = 1200, delay = 0, q = 0.8 } = {}) {
    if (!this.enabled || !this.ctx) return;
    const t = this.ctx.currentTime + delay;
    const len = Math.floor(this.ctx.sampleRate * dur);
    const buf = this.ctx.createBuffer(1, len, this.ctx.sampleRate);
    const d = buf.getChannelData(0);
    for (let i = 0; i < len; i++) d[i] = (Math.random() * 2 - 1) * (1 - i / len);
    const src = this.ctx.createBufferSource();
    src.buffer = buf;
    const f = this.ctx.createBiquadFilter();
    f.type = 'bandpass'; f.frequency.value = filter; f.Q.value = q;
    const g = this.ctx.createGain(); g.gain.value = vol;
    src.connect(f).connect(g).connect(this.master);
    src.start(t);
  }

  // Efeitos nomeados — o firmware tem o mesmo cardápio em sons de buzzer.
  sfx(name) {
    switch (name) {
      case 'click': this.tone(1800, 0.03, { type: 'triangle', vol: 0.12 }); break;
      case 'tap': this.tone(880, 0.05, { type: 'triangle', vol: 0.15 }); break;
      case 'swipe': this.noise(0.12, { vol: 0.12, filter: 2500 }); break;
      case 'pick': this.tone(520, 0.06, { type: 'triangle', vol: 0.15, slide: 300 }); break;
      case 'place': this.tone(1200, 0.05, { type: 'square', vol: 0.12 }); this.tone(1800, 0.08, { type: 'triangle', vol: 0.1, delay: 0.04 }); break;
      case 'clunk': this.noise(0.08, { vol: 0.25, filter: 500 }); this.tone(140, 0.08, { type: 'sine', vol: 0.3 }); break;
      case 'step': this.noise(0.03, { vol: 0.05, filter: 900 }); break;
      case 'jump': this.tone(300, 0.15, { type: 'square', vol: 0.1, slide: 500 }); break;
      case 'land': this.noise(0.1, { vol: 0.18, filter: 400 }); break;
      case 'wave': [660, 880, 990].forEach((f, i) => this.tone(f, 0.1, { type: 'triangle', vol: 0.12, delay: i * 0.08 })); break;
      case 'yay': [523, 659, 784, 1046].forEach((f, i) => this.tone(f, 0.12, { type: 'triangle', vol: 0.12, delay: i * 0.07 })); break;
      case 'oops': this.tone(400, 0.25, { type: 'sawtooth', vol: 0.08, slide: -250 }); break;
      case 'launch': this.noise(0.5, { vol: 0.15, filter: 3000, q: 0.3 }); break;
      case 'boom': this.noise(0.6, { vol: 0.35, filter: 300, q: 0.4 }); this.noise(0.4, { vol: 0.12, filter: 4000, delay: 0.05 }); break;
      case 'thunder': this.noise(1.6, { vol: 0.4, filter: 120, q: 0.3 }); break;
      case 'chirp': this.tone(3200, 0.05, { type: 'sine', vol: 0.08, slide: 900 }); this.tone(3600, 0.05, { type: 'sine', vol: 0.08, slide: 600, delay: 0.08 }); break;
      case 'chime': [1318, 988].forEach((f, i) => this.tone(f, 0.9, { type: 'sine', vol: 0.18, delay: i * 0.35 })); break;
      case 'page': this.tone(1400, 0.04, { type: 'triangle', vol: 0.1 }); break;
      case 'flap': this.tone(600, 0.08, { type: 'square', vol: 0.08, slide: 400 }); break;
      case 'score': this.tone(1320, 0.08, { type: 'square', vol: 0.1 }); this.tone(1760, 0.1, { type: 'square', vol: 0.1, delay: 0.06 }); break;
      case 'die': this.tone(500, 0.4, { type: 'sawtooth', vol: 0.12, slide: -420 }); break;
      case 'done': [784, 988, 1175, 1568].forEach((f, i) => this.tone(f, 0.18, { type: 'triangle', vol: 0.15, delay: i * 0.12 })); break;
      case 'snore': this.noise(0.6, { vol: 0.05, filter: 250, q: 2 }); break;
    }
  }

  // Alarme que começa baixinho e vai subindo (nível 0..1).
  alarmBeep(level) {
    const v = 0.04 + level * 0.3;
    [0, 0.14, 0.28].forEach((d) => this.tone(1046 + level * 400, 0.09, { type: 'square', vol: v, delay: d }));
  }

  // ─── Microfone ──────────────────────────────────────────────────────────
  async startMic() {
    this._ensure();
    if (this.ctx.state === 'suspended') await this.ctx.resume();
    const stream = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: true, noiseSuppression: false, autoGainControl: false } });
    this.stream = stream;
    const src = this.ctx.createMediaStreamSource(stream);
    this.analyser = this.ctx.createAnalyser();
    this.analyser.fftSize = 1024;
    this.analyser.smoothingTimeConstant = 0.2;
    src.connect(this.analyser); // não liga no destino: o microfone não volta pelo alto-falante
    this.timeBuf = new Float32Array(this.analyser.fftSize);
    this.freqBuf = new Uint8Array(this.analyser.frequencyBinCount);
    this.micOn = true;
    this.emit('mic', true);
  }

  stopMic() {
    if (this.stream) this.stream.getTracks().forEach((t) => t.stop());
    this.micOn = false;
    this.level = 0;
    this.emit('mic', false);
  }

  // Chamado a cada quadro. Detecta palmas (pico curto e alto) e sopro (grave contínuo).
  updateMic(dt) {
    if (!this.micOn) { this.level *= 0.9; return; }
    this.analyser.getFloatTimeDomainData(this.timeBuf);
    let sum = 0, pk = 0;
    for (const s of this.timeBuf) { sum += s * s; pk = Math.max(pk, Math.abs(s)); }
    const rms = Math.sqrt(sum / this.timeBuf.length);
    const lvl = clamp(rms * 6, 0, 1);
    this.level = lvl > this.level ? lvl : this.level * 0.88 + lvl * 0.12;
    this.peak = pk;

    this.analyser.getByteFrequencyData(this.freqBuf);
    // Sopro: muita energia abaixo de ~500 Hz e ruído espalhado.
    let lo = 0, hi = 0;
    const binHz = this.ctx.sampleRate / this.analyser.fftSize;
    for (let i = 1; i < this.freqBuf.length; i++) {
      const hz = i * binHz;
      if (hz < 500) lo += this.freqBuf[i]; else if (hz < 4000) hi += this.freqBuf[i];
    }
    this.low = clamp(lo / (500 / binHz) / 255, 0, 1);
    const blowing = this.low > 0.55 && rms > 0.08;
    this._blowT = blowing ? this._blowT + dt : Math.max(0, this._blowT - dt * 2);
    if (this._blowT > 0.25) this.emit('blow', clamp(this._blowT, 0, 1.5));

    // Palma: pico forte, transiente rápido.
    const now = performance.now();
    if (pk > 0.6 && rms > 0.12 && now - this._lastClap > 180) {
      this._lastClap = now;
      this._claps = this._claps.filter((t) => now - t < 700);
      this._claps.push(now);
      this.emit('clap', this._claps.length);
    }
    if (this.level > 0.8) this.emit('loud', this.level);
  }
}

export const audio = new Audio();
