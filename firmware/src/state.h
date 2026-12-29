// state.h — ajustes salvos, clima, hora e a paleta do tema atual.
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <time.h>
#include "gfx.h"

// Segmentos apagados dos dígitos: de dia um azul claro e suave, perto do céu, para não brigar com o amarelo
static const uint32_t OFF_DAY_DEF = 0x5f8fcc, OFF_DAY_EDGE = 0x4b7cba, OFF_NIGHT_DEF = 0x0a1d24;

struct Settings {
  uint8_t padMap[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };   // botão que cada botão do controle representa (games.h)
  String ssid, pass;
  String city = "Uberlandia";
  float lat = -18.919f, lon = -48.277f;
  String tz = TZ_DEFAULT;
  String ntfy;           // tópico do ntfy.sh
  String ics;            // endereço iCal (.ics)
  String msg;            // recado que passa embaixo da hora
  int theme = 5;          // Solar: amarelo no escuro, como o Sulphon
  bool h24 = true;
  int outfit = -1;       // -1 = automático
  int uiTheme = 0;       // cor das telas internas (0 = automática, segue o relógio)
  int face = 0;          // mostrador: 0 Construtor, 1 Paisagem, 2 Neon, 3 Analogico, 4 Retro, 5 Palavras
  bool dnd = false; int dndFrom = 22, dndTo = 7;
  int volume = 70;
  int bright = 100;
  bool tpSwap = true, tpInvX = false, tpInvY = true;   // orientação do toque
  bool tpCal = false; float tpAx = 1, tpBx = 0, tpAy = 1, tpBy = 0;   // calibração feita na tela
  bool lcdInvert = false;
  bool lcdBGR = false;                                 // troca vermelho/azul
  String spId, spSec, spRef;                           // Spotify: app do dono e o acesso autorizado
  bool spBanner = false;                               // aviso na tela quando a música muda
  int32_t offDay = -1, offNight = -1;                  // cor dos segmentos apagados (RGB); -1 = padrão
};
Settings S;
Preferences prefs;
// Modo simulação (sim.h): enquanto roda, S.theme/outfit/uiTheme/face mudam sozinhos. Os ajustes da pessoa
// ficam em simKeep, e é isso que saveSettings() grava e que o painel mostra.
volatile bool simOn = false;
// Modo jogo (games.h): tela Jogos em uso. Avisos, Spotify, clima e agenda esperam sair dela; o LED vira luz de jogo.
volatile bool gameFocus = false;
struct SimKeep { int theme, outfit, uiTheme, face; } simKeep;
SimKeep looks() { if (simOn) return simKeep; return { S.theme, S.outfit, S.uiTheme, S.face }; }
void simStop();
void simStart();

void loadSettings() {
  prefs.begin("relogio", true);
  S.ssid = prefs.getString("ssid", ""); S.pass = prefs.getString("pass", "");
  S.city = prefs.getString("city", S.city); S.lat = prefs.getFloat("lat", S.lat); S.lon = prefs.getFloat("lon", S.lon);
  S.tz = prefs.getString("tz", S.tz); S.ntfy = prefs.getString("ntfy", ""); S.ics = prefs.getString("ics", ""); S.msg = prefs.getString("msg", "");
  S.theme = prefs.getInt("theme", 5) % NTHEMES; if (prefs.getInt("ver", 0) < 2) S.theme = 5;   // 1.2: passa para o tema Solar uma vez
  S.h24 = prefs.getBool("h24", true); S.outfit = prefs.getInt("outfit", -1); S.face = prefs.getInt("face", 0); S.uiTheme = prefs.getInt("uiTheme", 0);
  S.dnd = prefs.getBool("dnd", false); S.dndFrom = prefs.getInt("dndFrom", 22); S.dndTo = prefs.getInt("dndTo", 7);
  S.volume = prefs.getInt("vol", 70); S.bright = prefs.getInt("bright", 100);
  S.tpSwap = prefs.getBool("tpSwap", true); S.tpInvX = prefs.getBool("tpInvX", false); S.tpInvY = prefs.getBool("tpInvY", true);
  S.tpCal = prefs.getBool("tpCal", false); S.tpAx = prefs.getFloat("tpAx", 1); S.tpBx = prefs.getFloat("tpBx", 0); S.tpAy = prefs.getFloat("tpAy", 1); S.tpBy = prefs.getFloat("tpBy", 0);
  S.lcdInvert = prefs.getBool("lcdInvB", false);
  S.lcdBGR = prefs.getBool("lcdBgr", false);
  S.spId = prefs.getString("spId", ""); S.spSec = prefs.getString("spSec", ""); S.spRef = prefs.getString("spRef", ""); S.spBanner = prefs.getBool("spBan", false);
  { uint8_t m[12]; int seen = 0; if (prefs.getBytesLength("padKey") == 12 && prefs.getBytes("padKey", m, 12) == 12) { for (uint8_t v : m) if (v < 12) seen |= 1 << v; if (seen == 0xFFF) memcpy(S.padMap, m, 12); } }
  S.offDay = prefs.getInt("offDay", -1); S.offNight = prefs.getInt("offNight", -1);
  prefs.end();
}
void saveSettings() {
  SimKeep L = looks();
  prefs.begin("relogio", false);
  prefs.putString("ssid", S.ssid); prefs.putString("pass", S.pass);
  prefs.putString("city", S.city); prefs.putFloat("lat", S.lat); prefs.putFloat("lon", S.lon);
  prefs.putString("tz", S.tz); prefs.putString("ntfy", S.ntfy); prefs.putString("ics", S.ics); prefs.putString("msg", S.msg);
  prefs.putInt("theme", L.theme); prefs.putInt("ver", 2); prefs.putBool("h24", S.h24); prefs.putInt("outfit", L.outfit); prefs.putInt("face", L.face); prefs.putInt("uiTheme", L.uiTheme);
  prefs.putBool("dnd", S.dnd); prefs.putInt("dndFrom", S.dndFrom); prefs.putInt("dndTo", S.dndTo);
  prefs.putInt("vol", S.volume); prefs.putInt("bright", S.bright);
  prefs.putBool("tpSwap", S.tpSwap); prefs.putBool("tpInvX", S.tpInvX); prefs.putBool("tpInvY", S.tpInvY);
  prefs.putBool("tpCal", S.tpCal); prefs.putFloat("tpAx", S.tpAx); prefs.putFloat("tpBx", S.tpBx); prefs.putFloat("tpAy", S.tpAy); prefs.putFloat("tpBy", S.tpBy);
  prefs.putBool("lcdInvB", S.lcdInvert);
  prefs.putBool("lcdBgr", S.lcdBGR);
  prefs.putString("spId", S.spId); prefs.putString("spSec", S.spSec); prefs.putString("spRef", S.spRef); prefs.putBool("spBan", S.spBanner);
  prefs.putBytes("padKey", S.padMap, 12);
  prefs.putInt("offDay", S.offDay); prefs.putInt("offNight", S.offNight);
  prefs.end();
}

// Clima (Open-Meteo)
struct Weather { int gust = 0, wdir = 0, pop = 0; float uv = 0, rainDay = 0; int hT[6] = {0}, hP[6] = {0}, hH[6] = {0}; String hK[6]; bool valid = false; int code = 0, cloud = 20; float rainMM = 0; bool fog = false; String src = "modelo", stn; int obsAge = -1; int temp = 24, feels = 24, hum = 60, wind = 5; String kind = "clear"; float rise = 5.5f, set = 18.7f; int hiT[4] = {0}, loT[4] = {0}; String dk[4]; };
Weather W;
int forcePlay = -1;        // pedido de brincadeira pelo painel ou USB: 0 pipa, 1 pedrinha, 2 bola, 3 estrelas, 4 pedra na tela
String forceWx = "";      // "" = clima real; "rain", "snow"... para testar pelo painel
String wxKind() { return forceWx.length() ? forceWx : W.kind; }

// Paleta do tema atual em RGB565
struct Pal { uint16_t bgTop, bgBot, card, cardHi, pri, acc, txt, sub, dim; uint32_t led; };
Pal P;
void applyTheme() {
  const Theme& t = THEMES[S.theme];
  P = { C(t.bgTop), C(t.bgBot), C(t.card), C(t.cardHi), C(t.pri), C(t.acc), C(t.txt), C(t.sub), C(t.dim), t.led };
}

// Hora
struct tm NOW;
bool timeOk = false;
time_t simBase = 0; uint32_t simBaseMs = 0;    // hora inventada da cena, no modo simulação
time_t nowT() { return simOn ? simBase + (time_t)((millis() - simBaseMs) / 1000) : time(nullptr); }
void updateNow() {
  time_t t = nowT();
  localtime_r(&t, &NOW);
  timeOk = NOW.tm_year > 120;
}
float hourF() { return NOW.tm_hour + NOW.tm_min / 60.0f + NOW.tm_sec / 3600.0f; }

static const char* DIAS[] = { "DOM", "SEG", "TER", "QUA", "QUI", "SEX", "SAB" };
static const char* MESES[] = { "JAN", "FEV", "MAR", "ABR", "MAI", "JUN", "JUL", "AGO", "SET", "OUT", "NOV", "DEZ" };
String pad2(int v) { char b[4]; snprintf(b, 4, "%02d", v); return String(b); }

// Números aleatórios
static inline float rnd(float a, float b) { return a + (b - a) * (esp_random() / 4294967295.0f); }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float dampf(float a, float b, float k, float dt) { return b + (a - b) * expf(-k * dt); }
