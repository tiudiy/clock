// games.h — jogos de NES dentro do relógio, com o emulador Nofrendo (lib/nofrendo, GPL v2).
// Os jogos ficam na memória interna (LittleFS, 3,4 MB), sem cartão, e chegam pelo painel web. O controle é o sem fio (pad_rx.h).
// Enquanto um jogo roda, o loop() chama só frame(): a emulação fica no núcleo 1 e o envio da imagem, no núcleo 0.
// Incluído no main.cpp depois de pages.h.
#pragma once
#include <LittleFS.h>
#include "pad_rx.h"
extern "C" {
#include <nofrendo.h>
#include <nes/state.h>
bool mmc_supported(int number);
}
#undef MIN
#undef MAX

namespace games {

static const char* DIR = "/jogos";
static const size_t MAX_ROM = 1024 * 1024 + 16;
struct File1 { String name; size_t size; bool sav; };
static std::vector<File1> files;
static bool fsOk = false, padOk = false, loaded = false;
static volatile bool running = false;
static String cur, msg; static uint32_t msgAt = 0;
static int sel = 0, top = 0;
static uint32_t lastUse = 0;       // último botão ou toque na tela Jogos
static String wantPlay;            // pedido do painel para abrir um jogo

static void say(const String& m) { msg = m; msgAt = millis(); Serial.printf("[jogos] %s\n", m.c_str()); }
static String path(const String& n) { return String(DIR) + "/" + n; }
static String savePath(const String& n) { return path(n.substring(0, n.length() - 4) + ".sav"); }

static void scan() {
  files.clear(); if (!fsOk) return;
  File d = LittleFS.open(DIR); if (!d) return; std::vector<String> sv;
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    String n = f.name(); int k = n.lastIndexOf('/'); if (k >= 0) n = n.substring(k + 1);
    if (n.endsWith(".nes")) files.push_back({ n, f.size(), false }); else if (n.endsWith(".sav")) sv.push_back(n.substring(0, n.length() - 4) + ".nes");
  }
  for (auto& f : files) f.sav = std::find(sv.begin(), sv.end(), f.name) != sv.end();
  std::sort(files.begin(), files.end(), [](const File1& a, const File1& b) { return a.name < b.name; });
  sel = constrain(sel, 0, max(0, (int)files.size() - 1));
}
static bool hasSave(const String& n) { for (auto& f : files) if (f.name == n) return f.sav; return false; }
static bool has(const String& n) { for (auto& f : files) if (f.name == n) return true; return false; }
static void begin() {
  fsOk = LittleFS.begin(true, "/littlefs", 5);   // na primeira vez, prepara a área de arquivos
  if (fsOk && !LittleFS.exists(DIR)) LittleFS.mkdir(DIR);
  if (fsOk) for (const char* t : { "/_env.tmp", "/_sav.tmp" }) if (LittleFS.exists(String(DIR) + t)) LittleFS.remove(String(DIR) + t);   // sobra de uma queda de energia
  scan();
  Serial.printf("[jogos] memoria %s, %d jogos, %u KB livres\n", fsOk ? "ok" : "FALHOU", (int)files.size(), fsOk ? (LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024 : 0);
}
// O receptor do controle só liga quando a tela Jogos é usada: ele desliga a economia de energia do Wi-Fi.
static void padUse(bool on) {
  static bool started = false, now = false;
  if (on == now) return;
  if (on && !started) { started = padOk = pad::begin(); if (!started) { Serial.println("[jogos] o receptor do controle nao iniciou"); return; } }
  now = on; esp_wifi_set_ps(on ? WIFI_PS_NONE : WIFI_PS_MIN_MODEM);
}
static uint16_t testMask = 0; static uint32_t testUntil = 0;   // botões apertados pelo painel, para testar sem o controle
static uint16_t padSeen = 0;   // botões do controle que já chegaram desde que ligou
static uint32_t ledRgb = 0, ledHits = 0; static bool ledTest = true;   // LED de trás no modo jogo (main.cpp, gameLed)
static uint16_t keys() { uint16_t p = padOk ? pad::buttons() : 0; padSeen |= p; return p | ((int32_t)(testUntil - millis()) > 0 ? testMask : 0); }

// ─── Imagem: 256 x 224, no centro da tela ────────────────────────────────
static const int GW = 256, GH = 224, GX = (SW - GW) / 2, GY = (SH - GH) / 2, BAND = 8;
static uint8_t* vid[2] = { nullptr, nullptr }; static int vi = 0;
static uint16_t pal[256]; static uint16_t* band[2] = { nullptr, nullptr };
static volatile const uint8_t* toShow = nullptr;      // quadro na fila; nullptr = tela parada
static TaskHandle_t showTask = nullptr;
static uint32_t statT = 0, statF = 0, statD = 0, statUs = 0, statMax = 0;
static int fps = 0, dfps = 0, emuUs = 0, emuMaxUs = 0;

static void show(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    const uint8_t* v = (const uint8_t*)toShow; if (!v) continue;
    lcd.startWrite();
    for (int y = 0, b = 0; y < GH; y += BAND, b ^= 1) {
      uint16_t* o = band[b];
      for (int l = 0; l < BAND; l++) { const uint8_t* s = NES_SCREEN_GETPTR(v, 0, y + l + 8); for (int x = 0; x < GW; x++) *o++ = pal[s[x]]; }
      lcd.pushImageDMA(GX, GY + y, GW, BAND, (lgfx::swap565_t*)band[b]);   // espera a faixa anterior terminar
    }
    lcd.waitDMA(); lcd.endWrite();
    toShow = nullptr;
  }
}
static bool alloc() {
  for (int i = 0; i < 2; i++) {
    if (!vid[i]) vid[i] = (uint8_t*)heap_caps_calloc(1, NES_SCREEN_PITCH * NES_SCREEN_HEIGHT, MALLOC_CAP_SPIRAM);
    if (!band[i]) band[i] = (uint16_t*)heap_caps_malloc(GW * BAND * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!vid[i] || !band[i]) return false;
  }
  if (!showTask) xTaskCreatePinnedToCore(show, "jogo", 3072, nullptr, 2, &showTask, 0);
  return showTask != nullptr;
}

// ─── Abrir, pausar e sair ────────────────────────────────────────────────
static bool saveState() {      // grava ao lado e troca no fim: uma queda de energia não estraga o que já estava salvo
  String p = savePath(cur), t = path("_sav.tmp");
  if (state_save(("/littlefs" + t).c_str()) != 0) { LittleFS.remove(t); say("SEM ESPACO PARA SALVAR"); return false; }
  bool ok = LittleFS.rename(t, p); scan(); return ok;
}
static void pause() {
  if (!running) return;
  running = false; audio::gameStop();
  while (toShow) delay(1);
  if (prevFrame) memset(prevFrame, 0xA5, SW * SH * 2);   // a tela inteira volta a ser do relógio
  sel = 0; saveState();
}
static void resume() {
  if (!loaded || running || agenda::alarmOn) return;
  lcd.fillScreen(0x0000);
  lastUse = millis();
  statT = millis(); statF = statD = statUs = statMax = 0;
  audio::gameStart(); running = true;
}
static void close() {
  pause(); if (!loaded) return;
  nes_shutdown(); loaded = false; cur = ""; sel = 0;
  for (int i = 0; i < 2; i++) { free(vid[i]); vid[i] = nullptr; free(band[i]); band[i] = nullptr; }
}
// Confere o cabeçalho: devolve o erro, ou "" se dá para jogar
static String check(const uint8_t* h, size_t size) {
  if (size < 16 || memcmp(h, "NES\x1A", 4)) return "nao e um jogo de NES (.nes)";
  size_t need = 16 + ((h[6] & 4) ? 512 : 0) + h[4] * 16384u + h[5] * 8192u;
  if (!h[4] || size < need) return "arquivo incompleto";
  bool junk = h[12] || h[13] || h[14] || h[15];
  int m = (h[6] >> 4) | (junk ? 0 : (h[7] & 0xF0));
  if (!mmc_supported(m)) return "tipo de cartucho " + String(m) + " nao aceito";
  return "";
}
static bool open(const String& n) {
  close();
  File f = LittleFS.open(path(n)); size_t size = f ? f.size() : 0;
  uint8_t* rom = size >= 16 && size <= MAX_ROM ? (uint8_t*)ps_malloc(size) : nullptr;
  bool rd = rom && f.read(rom, size) == size; if (f) f.close();
  if (!rd) { free(rom); say("NAO DEU PARA LER O JOGO"); return false; }
  String e = check(rom, size); if (e.length()) { free(rom); e.toUpperCase(); say(e); return false; }
  if (!alloc() || !nes_init(SYS_DETECT, audio::RATE, false, nullptr)) { free(rom); say("FALTOU MEMORIA"); return false; }
  rom_t* c = rom_loadmem(rom, size);
  if (!c) { free(rom); nes_shutdown(); say("O JOGO NAO ABRIU"); return false; }
  c->free_data_ptr = true;
  if (nes_insertcart(c) < 0) { say("O JOGO NAO ABRIU"); return false; }   // já desfaz tudo
  uint16_t* p = (uint16_t*)nofrendo_buildpalette(NES_PALETTE_PVM, 16);
  if (p) { for (int i = 0; i < 256; i++) pal[i] = __builtin_bswap16(p[i]); free(p); }
  cur = n; loaded = true;
  nes_emulate(false); nes_emulate(false);       // o Nofrendo precisa disso antes de carregar um jogo salvo
  if (hasSave(n)) state_load(("/littlefs" + savePath(n)).c_str());
  Serial.printf("[jogos] %s aberto, heap %u, maior bloco %u, psram %u\n", n.c_str(), ESP.getFreeHeap(), heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), ESP.getFreePsram());
  resume(); return true;
}

// ─── Um quadro do jogo (1/60 s) ──────────────────────────────────────────
static const uint16_t K_L = 1 << 8, K_R = 1 << 9;
static int nesKeys(uint16_t k) {   // X e Y do controle também servem, como A e B
  int b = 0;
  if (k & 1) b |= NES_PAD_UP; if (k & 2) b |= NES_PAD_DOWN; if (k & 4) b |= NES_PAD_LEFT; if (k & 8) b |= NES_PAD_RIGHT;
  if (k & (1 << 4 | 1 << 6)) b |= NES_PAD_A; if (k & (1 << 5 | 1 << 7)) b |= NES_PAD_B;
  if (k & (1 << 10)) b |= NES_PAD_SELECT; if (k & (1 << 11)) b |= NES_PAD_START;
  return b;
}
static void frame() {
  static uint32_t n = 0; n++;
  uint16_t k = keys();
  if ((k & K_L) && (k & K_R)) { pause(); return; }
  bool draw = n & 1;                           // a tela aguenta 30 imagens por segundo; o jogo segue a 60
  input_update(0, nesKeys(k));
  if (draw) nes_setvidbuf(vid[vi]);
  uint32_t t0 = micros(); nes_emulate(draw); uint32_t us = micros() - t0;
  statF++; statUs += us; if (us > statMax) statMax = us;
  if (draw && !toShow) { toShow = vid[vi]; vi ^= 1; statD++; xTaskNotifyGive(showTask); }
  nes_t* c = nes_getptr();
  if (audio::ok) audio::gameWrite(c->apu->buffer, c->apu->samples_per_frame);
  else { static uint32_t next = 0; if ((int32_t)(next - millis()) > 0) delay(next - millis()); next = millis() + 16; }
  uint32_t ms = millis() - statT;
  if (ms >= 1000) { fps = lroundf(statF * 1000.0f / ms); dfps = lroundf(statD * 1000.0f / ms); emuUs = statUs / statF; emuMaxUs = statMax; statT = millis(); statF = statD = statUs = statMax = 0; }
}

// ─── Tela Jogos ──────────────────────────────────────────────────────────
struct Item { String label; std::function<void()> fn; };
static String only;   // para tirar foto da lista: mostra só este jogo, sem mexer nos arquivos ({"so":nome}; {"so":""} volta)
static std::vector<Item> items() {
  std::vector<Item> v;
  if (loaded) {
    v.push_back({ "continuar", []() { resume(); } });
    v.push_back({ "voltar ao inicio do jogo", []() { nes_reset(false); resume(); } });
    v.push_back({ "salvar e sair", []() { close(); } });
  } else for (auto& f : files) { if (only.length() && f.name != only) continue; String n = f.name; v.push_back({ n.substring(0, n.length() - 4), [n]() { open(n); } }); }
  return v;
}
static void draw(LGFX_Sprite& s, int Y) {
  if (simOn) {                                  // amostra: lista de exemplo
    px::uiBg(s, Y, "", "NES");
    static const char* EX[] = { "Aventura no Castelo", "Corrida Espacial", "Labirinto", "Pula Pula" };
    for (int i = 0; i < 4; i++) btn(10, Y + 30 + i * 32, 300, 28, EX[i], []() {}, i == (millis() / 500) % 4);
    px::ptxt(s, "CONTROLE SEM FIO LIGADO", 160, Y + 192, px::acc(), 1, top_center); return;
  }
  auto v = items(); int n = v.size(); sel = constrain(sel, 0, max(0, n - 1));
  px::uiBg(s, Y, "", loaded ? "PAUSADO" : "NES");
  if (loaded) { s.setFont(&fonts::Font0); px::ptxt(s, agenda::fit(s, cur.substring(0, cur.length() - 4), 300), 160, Y + 26, px::uiTxt(), 1, top_center); }
  if (!n) {
    px::box(s, 10, Y + 30, 300, 120, px::uiPanel(), px::uiLine());
    px::ptxt(s, fsOk ? "NENHUM JOGO AINDA" : "MEMORIA COM ERRO", 160, Y + 44, px::acc(), 2, top_center);
    px::ptxt(s, "1. Abra o painel no celular ou PC:", 24, Y + 74, px::uiTxt(), 1);
    px::ptxt(s, "http://" + net::ip, 36, Y + 88, px::acc(), 2);
    px::ptxt(s, "2. Jogos > Enviar jogo (.nes)", 24, Y + 116, px::uiTxt(), 1);
  }
  const int ROWS = 5; if (sel < top) top = sel; if (sel >= top + ROWS) top = sel - ROWS + 1; top = constrain(top, 0, max(0, n - ROWS));
  for (int i = top; i < n && i < top + ROWS; i++) btn(10, Y + (loaded ? 44 : 26) + (i - top) * 30, 300, 26, v[i].label, v[i].fn, i == sel);
  if (n > ROWS) { btn(10, Y + 178, 146, 20, "<", []() { sel = max(0, sel - 5); }); btn(164, Y + 178, 146, 20, ">", []() { sel += 5; }); }
  String l = msg.length() && millis() - msgAt < 6000 ? msg : loaded ? String("L+R OU TOQUE NA TELA PAUSA") : String("ENVIE JOGOS EM ") + net::ip;
  bool on = padOk && pad::connected();
  px::ptxt(s, on ? "CONTROLE LIGADO" : "LIGUE O CONTROLE", 8, Y + 204, on ? px::acc() : px::uiDim(), 1);
  px::ptxt(s, l, 312, Y + 204, msg.length() && millis() - msgAt < 6000 ? C(0xffa81e) : px::uiSub(), 1, top_right);
}
// Modo jogo: ligado enquanto a tela Jogos está em uso. Sem uso por um tempo, salva, pausa e volta para a tela da hora:
// assim um jogo esquecido não cala o despertador. O jogo fica pausado, para continuar depois.
static const uint32_t IDLE_MS = 10 * 60000UL, NOPAD_MS = 60000UL;   // com o controle ligado; sem sinal dele
static void focus(bool here, bool used) {
  static bool was = false;
  uint32_t now = millis();
  if (used || (here && !was)) lastUse = now;
  bool idle = false;
  if (here && !simOn) {
    bool con = padOk && pad::connected();
    if (con) idle = (int32_t)(now - lastUse) >= (int32_t)IDLE_MS;
    else idle = (int32_t)(now - lastUse) >= (int32_t)NOPAD_MS && (!pad::seen || (int32_t)(now - pad::lastMs) >= (int32_t)NOPAD_MS);
  }
  if (idle) { Serial.printf("[jogos] sem uso, voltando para a hora (controle %s)\n", padOk && pad::connected() ? "ligado" : "sem sinal"); pause(); page = 0; here = false; }
  was = here;
  bool on = here && !simOn;
  if (!on && running) pause();
  if (on != gameFocus) { gameFocus = on; if (on) { agenda::showing = false; ledUntil = 0; } Serial.printf("[jogos] modo jogo %s\n", on ? "ligado" : "desligado"); }
}
// Fora do jogo: o controle anda pela lista
static void update(bool here) {
  if (simOn) return;
  padUse(here);
  static uint16_t was = 0; uint16_t k = here ? keys() : 0, e = k & ~was; was = k;
  if (wantPlay.length()) { String n = wantPlay; wantPlay = ""; if (has(n)) { padUse(true); open(n); } return; }
  if (!here || !e || agenda::alarmOn) return;
  auto v = items(); int n = v.size(); if (!n) return;
  if (e & 1) { sel = (sel + n - 1) % n; audio::sfx("tap"); }
  if (e & 2) { sel = (sel + 1) % n; audio::sfx("tap"); }
  if (e & (1 << 4 | 1 << 11)) { audio::sfx("tap"); v[constrain(sel, 0, n - 1)].fn(); }
}

// ─── Atalho na tela da hora: um controle, logo abaixo da bolinha do Spotify ─
static const int IC_X = gaveta::DOT_X, IC_Y = gaveta::DOT_Y + 26;
static bool iconOn() { return page == 0 && timeOk && !gaveta::open && gaveta::k <= 0; }
static bool iconHot(int x, int y) { return iconOn() && x >= IC_X - 24 && y >= IC_Y - 13 && y < IC_Y + 24; }
static void icon(LGFX_Sprite& s) {
  if (!iconOn()) return;
  uint16_t c = C(0x9a86ff), o = C(0x0a1424); int x = IC_X, y = IC_Y;
  auto disc = [&](int r, uint16_t k) { s.fillRect(x - r + 4, y - r, 2 * r - 8, 2 * r, k); s.fillRect(x - r, y - r + 4, 2 * r, 2 * r - 8, k); s.fillRect(x - r + 2, y - r + 2, 2 * r - 4, 2 * r - 4, k); };
  disc(12, o); disc(10, c);
  s.fillRect(x - 6, y - 4, 12, 8, o); s.fillRect(x - 8, y - 2, 16, 6, o); s.fillRect(x - 8, y + 4, 4, 2, o); s.fillRect(x + 4, y + 4, 4, 2, o);   // corpo e pegadas
  s.fillRect(x - 6, y, 6, 2, c); s.fillRect(x - 4, y - 2, 2, 6, c);                    // direcional
  s.fillRect(x + 2, y, 2, 2, c); s.fillRect(x + 4, y - 2, 2, 2, c);                     // botões
}

// ─── Painel: enviar, listar, apagar ──────────────────────────────────────
static File up; static String upName, upErr; static size_t upSize = 0; static uint8_t upHead[16];
static String clean(String n) {   // nome simples: só letras, números e poucos sinais, até 40 caracteres
  n = ascii(n); int k = max(n.lastIndexOf('/'), n.lastIndexOf('\\')); if (k >= 0) n = n.substring(k + 1);
  String l = n; l.toLowerCase(); if (l.endsWith(".nes")) n = n.substring(0, n.length() - 4);
  String o; for (char c : n) o += isalnum((uint8_t)c) || strchr(" -!,()", c) ? c : ' ';
  o.trim(); while (o.indexOf("  ") >= 0) o.replace("  ", " ");
  o = o.substring(0, 40); o.trim(); return o.length() ? o + ".nes" : String("jogo.nes");
}
static void onUpload() {
  HTTPUpload& u = net::server.upload(); String tmp = path("_env.tmp");
  lastUse = millis();                          // enviar jogos também conta como uso
  if (u.status == UPLOAD_FILE_START) {
    pause(); upErr = fsOk ? "" : "memoria com erro"; upSize = 0; upName = clean(u.filename);
    if (cur == upName) close();
    if (up) up.close(); if (fsOk) { up = LittleFS.open(tmp, "w"); if (!up) upErr = "nao deu para gravar"; }
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (upErr.length()) return;
    for (size_t i = 0; i < u.currentSize && upSize + i < 16; i++) upHead[upSize + i] = u.buf[i];
    upSize += u.currentSize;
    if (upSize > MAX_ROM) upErr = "arquivo grande demais (maximo 1 MB)";
    else if (LittleFS.totalBytes() - LittleFS.usedBytes() < u.currentSize + 65536) upErr = "memoria cheia: apague um jogo";
    else if (up.write(u.buf, u.currentSize) != u.currentSize) upErr = "nao deu para gravar";
  } else if (u.status == UPLOAD_FILE_END) {
    if (up) up.close();
    if (!upErr.length()) upErr = check(upHead, upSize);
    if (!upErr.length() && !LittleFS.rename(tmp, path(upName))) upErr = "nao deu para gravar";
    if (upErr.length()) LittleFS.remove(tmp);
    scan(); say(upErr.length() ? "ENVIO RECUSADO" : "JOGO RECEBIDO");
  } else { if (up) up.close(); LittleFS.remove(tmp); upErr = "envio interrompido"; }
}
static void routes() {
  auto& sv = net::server;
  sv.on("/api/games", HTTP_GET, []() {
    JsonDocument d; JsonArray a = d["files"].to<JsonArray>();
    for (auto& f : files) { JsonObject o = a.add<JsonObject>(); o["n"] = f.name; o["s"] = f.size; o["sav"] = f.sav; }
    d["ok"] = fsOk; d["free"] = fsOk ? LittleFS.totalBytes() - LittleFS.usedBytes() : 0; d["cur"] = cur; d["running"] = (bool)running; d["focus"] = (bool)gameFocus; d["page"] = page; d["pad"] = padOk && pad::connected(); d["keys"] = keys(); d["seen"] = padSeen; d["packets"] = (uint32_t)pad::packets; d["missed"] = (uint32_t)pad::missed;
    d["fps"] = fps; d["draw"] = dfps; d["emuUs"] = emuUs; d["emuMaxUs"] = emuMaxUs; d["gaps"] = (uint32_t)audio::gameGaps;
    d["led"] = ledRgb; d["ledHits"] = ledHits; d["heap"] = ESP.getFreeHeap(); d["minHeap"] = ESP.getMinFreeHeap(); d["block"] = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    String o; serializeJson(d, o); net::server.send(200, "application/json", o);
  });
  sv.on("/api/games", HTTP_POST, []() {
    JsonDocument d; d["ok"] = upErr.length() == 0; d["err"] = upErr; d["n"] = upName; String o; serializeJson(d, o); net::server.send(200, "application/json", o);
  }, onUpload);
  // {play:nome} abre o jogo; {del:nome} apaga o jogo e o que estava salvo; {pause:true}; {keys:n,ms:t} aperta botões
  sv.on("/api/games/cmd", HTTP_POST, []() {
    JsonDocument d; if (deserializeJson(d, net::server.arg("plain"))) { net::server.send(400, "text/plain", "json"); return; }
    String p = d["play"] | "", x = d["del"] | ""; bool ok = true;
    if (p.length()) { ok = has(p); if (ok) { simStop(); pause(); wantPlay = p; page = 11; } }
    if (x.length()) { ok = has(x); if (ok) { if (cur == x) close(); bool sv = hasSave(x); LittleFS.remove(path(x)); if (sv) LittleFS.remove(savePath(x)); scan(); } }
    if (d["pause"] | false) pause();
    if (d["led"].is<bool>()) ledTest = d["led"];
    if (d["so"].is<const char*>()) only = d["so"].as<String>();
    if (d["sim"].is<bool>()) { if (d["sim"].as<bool>()) { pause(); simStart(); } else simStop(); }
    if (d["tap"].is<JsonArray>()) { pause(); int tx = d["tap"][0] | 0, ty = d["tap"][1] | 0; onPointer(0, tx, ty); onPointer(2, tx, ty); }   // toque de teste
    if (d["keys"].is<int>()) { testMask = d["keys"]; testUntil = millis() + constrain(d["ms"] | 150, 0, 5000); }
    net::server.send(200, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });
  // A imagem do jogo agora (256 x 224, RGB565); com ?tela=1, a tela do relógio (320 x 240)
  sv.on("/api/games/shot", HTTP_GET, []() {
    if (net::server.hasArg("tela")) {
      const uint8_t* b = (const uint8_t*)fb.getBuffer(); static uint8_t row[SW * 2];
      net::server.setContentLength(SW * SH * 2); net::server.send(200, "application/octet-stream", "");
      for (int y = 0; y < SH; y++) { memcpy(row, b + y * SW * 2, sizeof row); net::server.sendContent((const char*)row, sizeof row); }
      return;
    }
    if (!loaded) { net::server.send(404, "text/plain", "nenhum jogo aberto"); return; }
    net::server.setContentLength(GW * GH * 2); net::server.send(200, "application/octet-stream", "");
    static uint16_t line[GW]; const uint8_t* v = vid[vi ^ 1];
    for (int y = 0; y < GH; y++) { const uint8_t* s = NES_SCREEN_GETPTR(v, 0, y + 8); for (int x = 0; x < GW; x++) line[x] = pal[s[x]]; net::server.sendContent((const char*)line, sizeof line); }
  });
}

}  // namespace games
