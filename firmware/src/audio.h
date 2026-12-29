// audio.h — codec ES8311 (alto-falante e microfone) por I2S, sons sintetizados e detecção de palma.
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <driver/i2s.h>
#include "config.h"

namespace audio {

static const int RATE = 16000;
static bool ok = false;
static volatile float level = 0;     // nível do microfone 0..1
static volatile float peak = 0;
static volatile uint32_t clapAt = 0; // millis da última palma
static volatile int clapCount = 0;
static uint8_t volume = 70;          // 0..100
static bool enabled = true;

struct Note { float f; float dur; float vol; uint8_t wave; uint32_t startMs; };
static Note notes[16];
static volatile int nNotes = 0;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// Som dos jogos: fila de amostras (mono, 16 kHz) que a tarefa de áudio mistura com os sons do relógio
static const uint32_t GN = 2048;
static int16_t gBuf[GN];
static volatile uint32_t gHead = 0, gTail = 0, gameGaps = 0;   // total escrito, total lido e quantas vezes faltou som
static volatile bool gameOn = false;
static void gameStart() { gTail = gHead; gameGaps = 0; gameOn = true; }
static void gameStop() { gameOn = false; }
// Espera haver espaço: é isso que mantém o jogo na velocidade certa
static void gameWrite(const int16_t* s, int n) {
  uint32_t t0 = millis();
  while (gHead - gTail > 420 && millis() - t0 < 60) vTaskDelay(1);
  uint32_t h = gHead;
  for (int i = 0; i < n; i++) gBuf[(h + i) % GN] = s[i];
  __sync_synchronize(); gHead = h + n;
}

static bool wr(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ES8311_ADDR); Wire.write(reg); Wire.write(val);
  return Wire.endTransmission() == 0;
}

// Sequência de inicialização do ES8311: escravo, MCLK = 256 x fs, I2S 16 bits, DAC e ADC ligados.
static bool codecInit() {
  Wire.beginTransmission(ES8311_ADDR);
  if (Wire.endTransmission() != 0) return false;
  wr(0x00, 0x1F); delay(10); wr(0x00, 0x00);   // reset
  wr(0x45, 0x00);
  wr(0x01, 0x30);                                // relógio vem do pino MCLK
  wr(0x02, 0x00);                                // pré-divisor 1, multiplicador 1
  wr(0x03, 0x10); wr(0x04, 0x10); wr(0x05, 0x00); // OSR do ADC/DAC, divisores 1
  wr(0x06, 0x03); wr(0x07, 0x00); wr(0x08, 0xFF);
  wr(0x0B, 0x00); wr(0x0C, 0x00);
  wr(0x10, 0x1F); wr(0x11, 0x7F);
  wr(0x00, 0x80);                                // modo escravo, liga
  wr(0x01, 0x3F);                                // todos os relógios ligados
  wr(0x09, 0x0C); wr(0x0A, 0x0C);                // I2S, 16 bits (DAC e ADC)
  wr(0x13, 0x10); wr(0x1B, 0x0A); wr(0x1C, 0x6A);
  wr(0x0D, 0x01); wr(0x0E, 0x02);                // liga a parte analógica e o PGA
  wr(0x12, 0x00);                                // liga o DAC
  wr(0x14, 0x1A);                                // microfone analógico, ganho do PGA
  wr(0x16, 0x04);                                // ganho digital do microfone
  wr(0x17, 0xBF);                                // volume do ADC
  wr(0x37, 0x08);                                // sem equalizador
  wr(0x32, 0xBF);                                // volume do DAC
  wr(0x31, 0x00);                                // DAC sem mudo
  return true;
}

static void setVolume(uint8_t v) { volume = v; if (ok) wr(0x32, (uint8_t)(0x60 + v * 0x5F / 100)); }

static void tone(float f, float dur, float vol = 0.5f, uint8_t wave = 1, uint32_t delayMs = 0) {
  if (!enabled || !ok) return;
  portENTER_CRITICAL(&mux);
  if (nNotes < 16) notes[nNotes++] = { f, dur, vol, wave, millis() + delayMs };
  portEXIT_CRITICAL(&mux);
}

static void sfx(const char* n) {
  if (!strcmp(n, "tap")) tone(880, 0.05f, 0.4f);
  else if (!strcmp(n, "click")) tone(1800, 0.03f, 0.3f);
  else if (!strcmp(n, "place")) { tone(520, 0.05f, 0.5f); tone(780, 0.06f, 0.4f, 1, 50); }
  else if (!strcmp(n, "pick")) tone(660, 0.05f, 0.4f);
  else if (!strcmp(n, "jump")) tone(440, 0.08f, 0.35f, 2);
  else if (!strcmp(n, "chime")) { tone(784, 0.25f, 0.5f); tone(988, 0.25f, 0.5f, 1, 180); tone(1175, 0.4f, 0.5f, 1, 360); }
  else if (!strcmp(n, "email")) { tone(988, 0.08f, 0.5f); tone(1319, 0.12f, 0.5f, 1, 90); }
  else if (!strcmp(n, "whatsapp")) { tone(740, 0.05f, 0.5f, 0); tone(1109, 0.08f, 0.5f, 0, 70); }
  else if (!strcmp(n, "agenda")) { tone(523, 0.18f, 0.5f); tone(659, 0.18f, 0.5f, 1, 140); tone(784, 0.25f, 0.5f, 1, 280); }
  else if (!strcmp(n, "chat")) { tone(660, 0.06f, 0.5f); tone(660, 0.06f, 0.5f, 1, 110); }
  else if (!strcmp(n, "teams")) { tone(587, 0.07f, 0.45f); tone(784, 0.07f, 0.45f, 1, 90); tone(988, 0.12f, 0.45f, 1, 180); }
  else if (!strcmp(n, "aviso")) { tone(880, 0.1f, 0.5f); tone(1175, 0.16f, 0.5f, 1, 120); }
  else if (!strcmp(n, "yay")) { tone(523, 0.12f, 0.4f); tone(659, 0.12f, 0.4f, 1, 70); tone(784, 0.12f, 0.4f, 1, 140); tone(1046, 0.2f, 0.4f, 1, 210); }
  else if (!strcmp(n, "oops")) { tone(300, 0.12f, 0.4f, 2); tone(220, 0.16f, 0.4f, 2, 110); }
}

static void alarmBeep(float lv) { tone(1046, 0.12f, 0.2f + lv * 0.6f, 2); tone(1046, 0.12f, 0.2f + lv * 0.6f, 2, 180); }

static void task(void*) {
  static int16_t out[256 * 2];
  static int16_t in[256 * 2];
  float phase[16] = {0};
  float env = 0, last = 0;
  for (;;) {
    // Síntese
    uint32_t now = millis();
    bool game = gameOn; int gGot = 0; uint32_t gT = gTail;
    if (game) {
      for (int w = 0; w < 12 && gHead - gT < 256 && gameOn; w++) vTaskDelay(1);
      gGot = min((uint32_t)256, gHead - gT); if (gGot < 256 && gameOn) gameGaps = gameGaps + 1;
    }
    for (int i = 0; i < 256; i++) {
      float s = 0;
      portENTER_CRITICAL(&mux);
      for (int k = 0; k < nNotes; k++) {
        Note& n = notes[k];
        if (now < n.startMs) continue;
        float t = (now - n.startMs) / 1000.0f + i / (float)RATE;
        if (t > n.dur) continue;
        float a = n.vol * (t < 0.005f ? t / 0.005f : 1) * (1 - t / n.dur);
        phase[k] += n.f / RATE; if (phase[k] > 1) phase[k] -= 1;
        float p = phase[k];
        float w = n.wave == 0 ? sinf(p * 6.2832f) : n.wave == 1 ? (p < 0.5f ? 4 * p - 1 : 3 - 4 * p) : (p < 0.5f ? 1 : -1) * 0.5f;
        s += w * a;
      }
      portEXIT_CRITICAL(&mux);
      int16_t v = (int16_t)(constrain(s, -1.0f, 1.0f) * 9000);
      if (i < gGot) v = constrain((int)v + gBuf[(gT + i) % GN], -32768, 32767);
      out[i * 2] = v; out[i * 2 + 1] = v;
    }
    if (game) gTail = gT + gGot;
    // Remove notas que acabaram
    portENTER_CRITICAL(&mux);
    int j = 0;
    for (int k = 0; k < nNotes; k++) { if (now < notes[k].startMs || (now - notes[k].startMs) / 1000.0f < notes[k].dur + 0.05f) { notes[j] = notes[k]; phase[j] = phase[k]; j++; } }
    nNotes = j;
    portEXIT_CRITICAL(&mux);
    size_t bw = 0;
    i2s_write(I2S_NUM_0, out, sizeof(out), &bw, portMAX_DELAY);
    // Microfone
    size_t br = 0;
    if (i2s_read(I2S_NUM_0, in, sizeof(in), &br, 0) == ESP_OK && br > 0) {
      int n = br / 4; double acc = 0; int pk = 0;
      for (int i = 0; i < n; i++) { int v = in[i * 2]; acc += (double)v * v; if (abs(v) > pk) pk = abs(v); }
      float rms = sqrt(acc / max(1, n)) / 6000.0f;
      float lv = constrain(rms, 0.0f, 1.0f);
      level = level * 0.7f + lv * 0.3f;
      float p = pk / 32768.0f; peak = p;
      // Palma: pico forte e curto, bem acima do nível médio
      env = env * 0.95f + lv * 0.05f;
      if (game) level = 0;   // o som do jogo não vira palma nem sopro
      else if (p > 0.55f && lv > env * 3 && millis() - clapAt > 180 && nNotes == 0) {
        if (millis() - clapAt < 600) clapCount++; else clapCount = 1;
        clapAt = millis();
      }
      last = lv;
    }
  }
}

static void begin() {
  pinMode(PIN_AMP_EN, OUTPUT); digitalWrite(PIN_AMP_EN, HIGH);
  ok = codecInit();
  Serial.printf("[audio] ES8311 %s\n", ok ? "ok" : "nao encontrado");
  if (!ok) return;
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX);
  cfg.sample_rate = RATE;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.intr_alloc_flags = 0;
  cfg.dma_buf_count = 4;
  cfg.dma_buf_len = 256;
  cfg.use_apll = false;
  cfg.tx_desc_auto_clear = true;
  cfg.fixed_mclk = RATE * 256;
  if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) != ESP_OK) { ok = false; return; }
  i2s_pin_config_t pins = {};
  pins.mck_io_num = PIN_I2S_MCLK;
  pins.bck_io_num = PIN_I2S_BCLK;
  pins.ws_io_num = PIN_I2S_LRCK;
  pins.data_out_num = PIN_I2S_DOUT;
  pins.data_in_num = PIN_I2S_DIN;
  i2s_set_pin(I2S_NUM_0, &pins);
  setVolume(volume);
  digitalWrite(PIN_AMP_EN, LOW);   // liga o amplificador
  xTaskCreatePinnedToCore(task, "audio", 6144, nullptr, 3, nullptr, 0);
}

// Devolve o número de palmas quando uma sequência termina (0 se nenhuma)
static int takeClaps() {
  if (clapCount && millis() - clapAt > 450) { int n = clapCount; clapCount = 0; return n; }
  return 0;
}

}  // namespace audio
