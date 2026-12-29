// sim.h — modo simulação, para deixar o relógio de amostra: passa sozinho por todos os cenários,
// brincadeiras, roupas, mostradores, telas e avisos, e recomeça. Liga em Ajustes; sai segurando o dedo na tela.
// Hora, clima, agenda, avisos e música são de exemplo. Nada disso é salvo por cima dos ajustes da pessoa.
// Incluído no main.cpp depois de pages.h.
#pragma once



namespace sim {

using namespace bld;
enum Fx { F_NONE, F_BUILD, F_BIRDS, F_STAR, F_AVISOS, F_ALARME, F_TEMAS, F_MUSICA, F_BARRA, F_SUSTO, F_SOPRO, F_CARINHO, F_GAVETA };
// Uma cena: volta em que aparece (0 = todas), tela, mostrador, hora, tempo, temperatura, vento, roupa (-1 = automática),
// cor das telas, brincadeira, duração em décimos de segundo e efeito.
// É para vitrine: cada volta dura cerca de 1 minuto e passa por todos os climas e horários na tela da hora, e no fim por
// algumas telas internas. As brincadeiras e as telas internas se revezam em 3 voltas.
struct Scene { uint8_t lap, page, face, hh, mm; const char* wx; int8_t temp; uint8_t wind; int8_t outfit; uint8_t ui; int8_t act; uint8_t ds; uint8_t fx; };
enum { P_RELOGIO, P_TEMPO, P_DETALHES, P_FOCO, P_TIMER, P_CRONO, P_AGENDA, P_MUNDO, P_CALEND, P_RESPIRAR, P_MUSICA, P_JOGOS, P_SISTEMA };
static const int LAPS = 3;
static const Scene SCENES[] = {
  // amanhecer
  { 1, P_RELOGIO,  0,  6, 12, "clear", 17,  6,  0, 0, I_COFFEE,   32, F_NONE },
  { 2, P_RELOGIO,  0,  6, 12, "clear", 17,  6,  0, 0, I_PAPER,    32, F_NONE },
  { 3, P_RELOGIO,  0,  6, 12, "clear", 17,  6,  0, 0, I_WAVE,     32, F_CARINHO },   // acena e solta corações
  // sol da manhã
  { 1, P_RELOGIO,  0,  9, 30, "clear", 24, 16,  0, 0, I_KITE,     40, F_NONE },      // pipa
  { 2, P_RELOGIO,  0, 10, 20, "clear", 26,  8,  0, 0, I_PERCH,    40, F_BIRDS },     // em cima do número, com pássaros
  { 3, P_RELOGIO,  0, 11, 40, "clear", 26,  8,  0, 0, I_THROW,    45, F_NONE },      // pedra na tela
  // chuva e tempestade de dia
  { 0, P_RELOGIO,  0, 17,  5, "rain",  21, 14,  1, 0, I_UMBRELLA, 35, F_NONE },
  { 0, P_RELOGIO,  0, 14, 45, "storm", 20, 30,  1, 0, I_WANDER,   35, F_NONE },
  // monta a hora nova, com fogos
  { 0, P_RELOGIO,  0,  8, 59, "clear", 25, 10,  0, 0, I_LOOK,     80, F_BUILD },
  // neve de dia
  { 0, P_RELOGIO,  0, 10,  5, "snow",   3, 10,  3, 0, I_WARM,     35, F_NONE },
  // sol forte, roupa de verão
  { 1, P_RELOGIO,  0, 15, 20, "clear", 33,  6,  4, 0, I_ICECREAM, 32, F_NONE },
  { 2, P_RELOGIO,  0, 15, 20, "clear", 33,  6,  4, 0, I_BALL,     32, F_NONE },
  { 3, P_RELOGIO,  0, 15, 20, "clear", 33,  6,  4, 0, I_KICK,     32, F_NONE },
  // sol e nuvens
  { 1, P_RELOGIO,  0, 12, 15, "clear", 27,  8,  0, 0, I_LUNCH,    30, F_NONE },
  { 2, P_RELOGIO,  0, 13, 10, "clear", 26,  8,  0, 0, I_LOOK,     50, F_BARRA },     // uma barra cai e ele conserta
  { 3, P_RELOGIO,  0, 14, 30, "clear", 25,  8,  0, 0, I_LOOK,     38, F_SUSTO },     // pego no ar, cai e fica tonto
  // nublado
  { 1, P_RELOGIO,  0, 16, 20, "cloud", 24, 14,  0, 0, I_LOOK,     44, F_AVISOS },
  { 2, P_RELOGIO,  0, 16, 20, "cloud", 24, 24,  0, 0, I_WANDER,   36, F_SOPRO },     // rajada de vento
  { 3, P_RELOGIO,  0, 16, 20, "cloud", 24, 14,  0, 0, I_LOOK,     44, F_AVISOS },
  // neblina
  { 0, P_RELOGIO,  0,  7, 20, "fog",   14,  4,  3, 0, I_WANDER,   26, F_NONE },
  // pôr do sol
  { 1, P_RELOGIO,  0, 18,  5, "clear", 24,  8,  0, 0, I_WATER,    32, F_NONE },
  { 2, P_RELOGIO,  0, 18,  5, "clear", 24,  8,  0, 0, I_SWEEP,    32, F_NONE },
  { 3, P_RELOGIO,  0, 18,  5, "clear", 24,  8,  0, 0, I_PERCH,    32, F_BIRDS },
  // noite limpa
  { 1, P_RELOGIO,  0, 20, 25, "clear", 21,  6,  0, 0, I_STARS,    34, F_STAR },
  { 2, P_RELOGIO,  0, 19, 50, "clear", 22,  6,  0, 0, I_GUITAR,   34, F_NONE },
  { 3, P_RELOGIO,  0, 21,  5, "clear", 21,  6,  4, 0, I_WANDER,   46, F_GAVETA },    // fone, notinhas e a gaveta do Spotify
  // chuva, tempestade e neve à noite, e ele dormindo
  { 0, P_RELOGIO,  0, 19, 35, "rain",  19, 12,  1, 0, I_UMBRELLA, 28, F_NONE },
  { 0, P_RELOGIO,  0, 20, 40, "storm", 19, 28,  1, 0, I_UMBRELLA, 32, F_NONE },
  { 0, P_RELOGIO,  0, 21, 10, "snow",   1,  8,  5, 0, I_WANDER,   32, F_NONE },
  { 0, P_RELOGIO,  0, 23, 10, "clear", 18,  4, -1, 0, -1,         26, F_NONE },
  // outros mostradores e telas internas, 6 ou 7 por volta
  { 1, P_RELOGIO,  1, 11, 25, "cloud", 27, 28, -1, 0, -1,         16, F_NONE },      // Grande
  { 1, P_TEMPO,    0, 10,  5, "clear", 25,  9, -1, 0, -1,         16, F_NONE },
  { 1, P_AGENDA,   0, 12, 40, "clear", 27,  8, -1, 0, -1,         16, F_NONE },
  { 1, P_RELOGIO,  3, 18, 25, "clear", 23,  8, -1, 0, -1,         16, F_NONE },      // Analógico
  { 1, P_MUSICA,   0, 16, 40, "clear", 27,  8, -1, 0, -1,         16, F_MUSICA },
  { 1, P_FOCO,     0,  9, 15, "clear", 22,  8, -1, 0, -1,         16, F_NONE },
  { 1, P_JOGOS,    0, 19, 30, "clear", 22,  8, -1, 0, -1,         16, F_NONE },
  { 2, P_RELOGIO,  2, 21, 15, "clear", 21,  6, -1, 0, -1,         21, F_TEMAS },     // Neon em todas as cores
  { 2, P_DETALHES, 0, 17, 10, "rain",  21, 14, -1, 1, -1,         16, F_NONE },
  { 2, P_CALEND,   0, 18, 30, "clear", 23,  8, -1, 2, -1,         16, F_NONE },
  { 2, P_RELOGIO,  4, 10, 30, "cloud", 24,  8, -1, 0, -1,         16, F_NONE },      // Retrô
  { 2, P_MUNDO,    0, 15, 30, "clear", 24,  8, -1, 3, -1,         16, F_NONE },
  { 2, P_CRONO,    0, 11, 50, "clear", 26,  8, -1, 4, -1,         16, F_NONE },
  { 3, P_RELOGIO,  5, 15,  5, "rain",  20, 14, -1, 0, -1,         16, F_NONE },      // Palavras
  { 3, P_TIMER,    0, 16,  0, "clear", 25,  8, -1, 5, -1,         16, F_NONE },
  { 3, P_RELOGIO,  0, 18,  0, "clear", 24,  8,  0, 0, I_LOOK,     18, F_ALARME },
  { 3, P_RESPIRAR, 0, 21, 20, "clear", 21,  6, -1, 6, -1,         16, F_NONE },
  { 3, P_SISTEMA,  0, 22,  0, "clear", 20,  6, -1, 0, -1,         16, F_NONE },
};
static const int NS = sizeof(SCENES) / sizeof(SCENES[0]);

static std::vector<agenda::Notif> history;   // avisos de exemplo da tela Agenda
static int cur = 0, lap = 1, nAviso = 0; static uint32_t at = 0; static int step = 0; static uint32_t builtAt = 0;
// O que volta como estava quando a simulação acaba
static Weather keepW; static String keepWx; static int keepPage = 0;
static struct { bool fRun, fBreak; float fLeft; int fDone; float tSet, tLeft; bool tRun, sRun; float sT; float laps[4]; int nLaps, cal; } keepT;

static bool saved() { Preferences p; p.begin("relogio", true); bool v = p.getBool("sim", false); p.end(); return v; }
static void save(bool on) { Preferences p; p.begin("relogio", false); p.putBool("sim", on); p.end(); }

static void setTime(int hh, int mm, int ss) {
  time_t t = time(nullptr); struct tm d; localtime_r(&t, &d);
  if (d.tm_year <= 120) { d = {}; d.tm_year = 127; d.tm_mon = 0; d.tm_mday = 15; }   // sem Wi-Fi não há data: usa uma qualquer
  d.tm_hour = hh; d.tm_min = mm; d.tm_sec = ss; d.tm_isdst = -1;
  simBase = mktime(&d); simBaseMs = millis(); updateNow();
}
static void setWeather(const Scene& c) {
  String k = c.wx; W.valid = true; W.kind = k; W.fog = k == "fog"; W.temp = W.feels = c.temp; W.wind = c.wind; W.gust = c.wind * 3 / 2; W.wdir = 270; W.src = "exemplo";
  W.cloud = k == "clear" ? 15 : k == "cloud" ? 70 : k == "fog" ? 60 : 95; bool wet = k == "rain" || k == "storm"; W.hum = wet ? 88 : 55; W.rainMM = wet ? 2 : 0;
  W.pop = wet ? 90 : 10; W.rainDay = wet ? 12.4f : 0; W.uv = wet ? 2 : 7; W.rise = 5.9f; W.set = 18.6f;
  static const char* DK[4][4] = { { "clear", "cloud", "rain", "clear" }, { "cloud", "clear", "clear", "rain" }, { "rain", "storm", "cloud", "clear" }, { "snow", "snow", "cloud", "clear" } };
  const char* const* dk = DK[k == "snow" ? 3 : wet ? 2 : k == "clear" ? 0 : 1];
  for (int i = 0; i < 4; i++) { W.dk[i] = dk[i]; W.hiT[i] = c.temp + 3 - i; W.loT[i] = c.temp - 7 - i % 2; }
  for (int i = 0; i < 6; i++) { W.hH[i] = (c.hh + 1 + i) % 24; W.hT[i] = c.temp - i / 2; W.hK[i] = i < 3 ? k : String(dk[1]); W.hP[i] = W.hK[i] == "rain" || W.hK[i] == "storm" ? 80 - i * 8 : 5; }
}
static void aviso(int i) {   // um cartão de exemplo por vez, com o bonequinho mostrando a carta
  static const struct { const char *src, *title, *msg, *from; uint8_t prio; } EX[] = {
    { "whatsapp", "Chego em 10 minutos", "ja estou no caminho", "Ana", 3 }, { "email", "Pedido enviado", "chega na terca-feira", "Loja", 3 },
    { "agenda", "Reuniao", "em 10 min - 16:30", "", 4 }, { "teams", "Viu o relatorio?", "quando der, sem pressa", "Bruno", 3 },
    { "chat", "Vamos almocar?", "no lugar de sempre", "Carla", 3 }, { "spotify", "Tarde de Sol", "Banda Exemplo", "", 2 }, { "aviso", "Portao aberto", "aviso urgente pisca a borda", "Casa", 5 } };
  auto& e = EX[i % 7];
  agenda::cur = { e.src, e.title, e.msg, e.from, e.prio, (uint32_t)nowT(), false };
  agenda::showing = true; agenda::curT = 0; agenda::curLife = 2.0f; agenda::repT = 99;
  int si = agenda::srcIndex(e.src); String snd = e.src;
  audio::sfx(snd == "spotify" ? "tap" : e.src); ledColor = agenda::SRC_COL[si]; ledUntil = millis() + 4000; B.letter(si);
}

static void enter(int i);
static void next() {
  int i = cur; do { if (++i >= NS) { i = 0; lap = lap % LAPS + 1; } } while (SCENES[i].lap && SCENES[i].lap != lap);
  enter(i);
}
static void enter(int i) {
  cur = i; at = millis(); step = 0; builtAt = 0; const Scene& c = SCENES[cur];
  agenda::showing = false; agenda::alarmOn = false; ledUntil = 0;
  setTime(c.hh, c.mm, c.fx == F_BUILD ? 59 : 2); setWeather(c);
  S.face = c.face; S.outfit = c.outfit; S.uiTheme = c.ui; S.theme = simKeep.theme; applyTheme();
  page = c.page; scene::dirty = true; scene::flash = 0; scene::birdX = -80; scene::birdWait = 99;
  spot::demoPlay = c.fx == F_MUSICA || c.fx == F_GAVETA; gaveta::reset(); spot::demo.at = millis();
  B.simAct = c.act == I_THROW || c.act == I_WAVE ? I_WANDER : c.act;
  B.stage(c.act < 0 ? 200 : c.act == I_LUNCH ? CR_X1 + 14 : c.act == I_WATER ? CR_X1 + 6 : c.act == I_KICK ? 101 : c.fx == F_BUILD ? 90 : rnd(130, 230));
  if (c.act >= 0 && c.fx != F_BUILD) { B.act(c.act, c.ds / 10.0f + 6); B.ready(); }
  // cada tela já entra no meio da ação
  pg::focusRun = c.page == P_FOCO; pg::focusBreak = false; pg::focusLeft = 14 * 60 + 52; pg::focusDone = 2; pg::focusDay = NOW.tm_yday;
  pg::timerRun = c.page == P_TIMER; pg::timerSet = 60; pg::timerLeft = 9;
  pg::swRun = c.page == P_CRONO; pg::swT = 83.4f; pg::nLaps = 3; pg::laps[0] = 71.2f; pg::laps[1] = 47.9f; pg::laps[2] = 23.6f; pg::calOff = 0;
}

static void start() {
  if (simOn) return;
  simKeep = { S.theme, S.outfit, S.uiTheme, S.face }; keepW = W; keepWx = forceWx; keepPage = page;
  keepT = { pg::focusRun, pg::focusBreak, pg::focusLeft, pg::focusDone, pg::timerSet, pg::timerLeft, pg::timerRun, pg::swRun, pg::swT, { pg::laps[0], pg::laps[1], pg::laps[2], pg::laps[3] }, pg::nLaps, pg::calOff };
  setenv("TZ", S.tz.c_str(), 1); tzset(); forceWx = "";
  uint32_t t = (uint32_t)time(nullptr);
  history = { { "whatsapp", "Chego em 10 minutos", "", "", 3, t, false }, { "email", "Pedido enviado", "", "", 3, t, false }, { "teams", "Viu o relatorio?", "", "", 3, t, true }, { "spotify", "Tarde de Sol", "", "", 2, t, true } };
  spot::demo.ok = spot::demo.playing = true; spot::demo.title = "Tarde de Sol"; spot::demo.artist = "Banda Exemplo"; spot::demo.album = "Musica de amostra"; spot::demo.dur = 214000; spot::demo.prog = 73000; spot::demo.vol = 60; spot::demo.dev = "Caixa da sala";
  simOn = true; save(true); Serial.println("[simulacao] ligada");
  lap = 1; nAviso = 0; enter(0);
}
static void stop() {
  if (!simOn) return;
  S.theme = simKeep.theme; S.outfit = simKeep.outfit; S.uiTheme = simKeep.uiTheme; S.face = simKeep.face;
  simOn = false; save(false);
  W = keepW; forceWx = keepWx; net::wantWx = true; applyTheme(); scene::dirty = true; scene::birdX = -80; scene::birdWait = 5;
  pg::focusRun = keepT.fRun; pg::focusBreak = keepT.fBreak; pg::focusLeft = keepT.fLeft; pg::focusDone = keepT.fDone;
  pg::timerSet = keepT.tSet; pg::timerLeft = keepT.tLeft; pg::timerRun = keepT.tRun;
  pg::swRun = keepT.sRun; pg::swT = keepT.sT; for (int i = 0; i < 4; i++) pg::laps[i] = keepT.laps[i]; pg::nLaps = keepT.nLaps;
  pg::calOff = keepT.cal;
  agenda::showing = false; agenda::alarmOn = false; ledUntil = 0; history.clear();
  gaveta::reset(); page = keepPage; updateNow(); B.simAct = -1; B.stage(200); audio::sfx("yay"); Serial.println("[simulacao] desligada");
}

// Chamado a cada quadro, antes da lógica das telas
static void tick() {
  const Scene& c = SCENES[cur]; float t = (millis() - at) / 1000.0f; bool end = t >= c.ds / 10.0f;
  if (W.src != "exemplo") { setWeather(c); scene::dirty = true; }   // uma busca de clima que ja estava no meio do caminho trocou os dados
  auto once = [&](int n, float when) { if (step == n && t >= when) { step++; return true; } return false; };
  if (!strcmp(c.wx, "storm")) { if (t > 0.7f + step * 1.5f) { step++; scene::flash = 1; scene::boltX = rnd(40, 280); scene::boltSeed = esp_random(); audio::tone(55, 0.7f, 0.4f, 2); } }
  switch (c.fx) {
    case F_BUILD: for (int k = 0; k < 2; k++) B.update(0.033f);   // três vezes mais rápido, e acaba quando a hora fica pronta
      if (NOW.tm_min == 0 && t > 2 && B.countDiff() == 0 && !B.m.carry) { if (!builtAt) builtAt = millis(); end = end || millis() - builtAt > 800; } break;
    case F_BIRDS: if (once(0, 0)) { scene::birdX = 40; scene::birdY = 34; } break;
    case F_STAR: if (t > 0.6f + step * 1.3f) { step++; B.part(5, rnd(60, 220), rnd(8, 34), 150, 45, 0.7f, 0xFFFF, 0); B.emote("!", 1.2f); } break;
    case F_AVISOS: if (step < 2 && t > 0.1f + step * 2.1f) { step++; aviso(nAviso++); } break;
    case F_ALARME: if (once(0, 0)) { agenda::alarmOn = true; agenda::alarmT = agenda::beepT = 0; agenda::alarmLabel = "Academia"; } break;
    case F_TEMAS: { int k = (int)(t / 0.3f) % NTHEMES; if (S.theme != k) { S.theme = k; applyTheme(); } break; }
    case F_BARRA: for (int k = 0; k < 2; k++) B.update(0.033f);
      if (once(0, 0.3f)) for (int i = 6; i < 28; i++) if (B.slots[i]) { Slot s = slot(i / 7, i % 7); B.tap(s.x, s.y); break; } break;
    case F_SUSTO:
      if (once(0, 0.2f)) B.pointer(0, B.m.x, B.m.y - 20);
      if (B.m.grabbed) { B.pointer(1, B.lastPx, max(B.lastPy - 6.0f, 32.0f)); if (t > 1.5f) B.pointer(2, 0, 0); } break;
    case F_SOPRO: if (once(0, 0.4f) || once(1, 2)) { scene::gustBoost = 40; B.onBlow(); } break;
    case F_GAVETA: if (once(0, 1.2f)) gaveta::show(); if (once(1, 3.8f)) gaveta::hide(); break;
    case F_CARINHO: if (once(0, 0.2f) || once(1, 1.8f)) B.tap(B.m.x, B.m.y - 20); break;
  }
  if (end) next();
}

// Toque: um toque curto mostra como sair; segurar 2 segundos sai
static uint32_t downAt = 0, seenAt = 0, hintAt = 0;
static void touch(bool down) {
  uint32_t n = millis();
  if (down) { seenAt = n; if (!downAt) downAt = n; hintAt = n; if (n - downAt >= 2000) { downAt = 0; hintAt = 0; stop(); } }
  else if (n - seenAt > 150) downAt = 0;   // tolera uma leitura falha do toque
}
static void hint(LGFX_Sprite& s) {
  if (!hintAt || (int32_t)(millis() - hintAt) > 2500) return;
  px::box(s, 40, 96, 240, 48, px::uiPanel(), px::acc());
  px::ptxt(s, "MODO SIMULACAO", 160, 104, px::acc(), 1, top_center); px::ptxt(s, "SEGURE PARA SAIR", 160, 116, px::uiTxt(), 2, top_center);
  float k = downAt ? min(1.0f, (millis() - downAt) / 2000.0f) : 0; s.fillRect(52, 136, 216, 3, px::uiLine()); s.fillRect(52, 136, (int)(216 * k), 3, px::acc());
}

}  // namespace sim

void simStop() { sim::stop(); }
void simStart() { sim::start(); }
