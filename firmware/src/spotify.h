// spotify.h — "tocando agora" do Spotify pela Web API (com o app do próprio dono, modo Desenvolvimento).
// O painel guarda Client ID e Client Secret; a pessoa autoriza no navegador e cola o endereço de volta;
// o relógio troca o código por um refresh token e passa a perguntar a música a cada poucos segundos.
#pragma once
#include <WiFi.h>
#include "tls.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <base64.h>
#include "state.h"
#include "agenda.h"

namespace spot {

static const char* REDIRECT = "http://127.0.0.1:8888/callback";
static const char* SCOPES = "user-read-currently-playing user-read-playback-state user-modify-playback-state";

struct Now { bool ok = false, playing = false, episode = false; String title, artist, album, dev; int vol = -1; uint32_t prog = 0, dur = 0, at = 0; uint32_t rev = 0; };
static Now cur;
static SemaphoreHandle_t mx = nullptr;
static String status = "desligado";
static String token; static uint32_t tokenUntil = 0;
static volatile int pendingCmd = 0;          // 1 tocar/pausar, 2 próxima, 3 anterior, 4 tocar, 5 pausar
static volatile int pendingVol = -1;         // volume pedido na tela, 0 a 100
static volatile bool wake = false;
static uint32_t backoffUntil = 0;
static String lastCmd;                       // resposta do último comando, para o painel (código e motivo)
static String errMsg, errReason;             // motivo da última recusa do Spotify
static volatile bool noScope = false;        // autorização sem permissão de controle

static bool configured() { return S.spId.length() > 8 && S.spSec.length() > 8 && S.spRef.length() > 8; }
static Now snap() { Now n; if (!mx) return n; xSemaphoreTake(mx, portMAX_DELAY); n = cur; xSemaphoreGive(mx); return n; }
static Now demo; static bool demoPlay = false;   // música de exemplo do modo simulação
// O Spotify leva um instante para confirmar um comando. Até lá a tela já mostra o que a pessoa pediu.
static volatile uint32_t optUntil = 0, volUntil = 0, noteUntil = 0; static volatile bool optPlay = false; static volatile int volWant = 0;
static uint32_t optProg = 0, optAt = 0; static const char* volatile noteTxt = nullptr;
static bool before(uint32_t t) { return t && (int32_t)(t - millis()) > 0; }
static void say(const char* t) { noteTxt = t; noteUntil = (millis() + 8000) | 1; }
static const char* noteNow() { return before(noteUntil) ? noteTxt : nullptr; }
static Now view() {   // o que a tela mostra
  if (simOn) return demoPlay ? demo : Now();
  Now n = snap();
  if (before(optUntil) && n.playing != optPlay) { n.playing = optPlay; n.prog = optProg; n.at = optAt; }
  if (before(volUntil) && n.vol >= 0) n.vol = volWant;
  return n;
}
static uint32_t progress(const Now& n) { if (!n.playing) return n.prog; uint32_t p = n.prog + (millis() - n.at); return n.dur && p > n.dur ? n.dur : p; }
static void cmd(int c) { pendingCmd = c; wake = true; }
static void toggle() { Now n = view(); optProg = progress(n); optAt = millis(); optPlay = !n.playing; optUntil = (millis() + 6000) | 1; cmd(n.playing ? 5 : 4); }
static void setVol(int v) { volWant = v; volUntil = (millis() + 6000) | 1; pendingVol = v; wake = true; }

static String basic() { return "Basic " + base64::encode(S.spId + ":" + S.spSec); }
static String formEnc(const String& s) { String o; const char* h = "0123456789ABCDEF"; for (uint8_t c : s) { if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c; else { o += '%'; o += h[c >> 4]; o += h[c & 15]; } } return o; }

// Pede um token em accounts.spotify.com. body já em form-urlencoded. Guarda um refresh token novo se vier.
static int tokenCall(const String& body, String& err) {
  TLSClient c; c.setInsecure(); HTTPClient h; h.setTimeout(8000);
  if (!h.begin(c, "https://accounts.spotify.com/api/token")) { err = "sem conexao"; return -1; }
  h.addHeader("Authorization", basic()); h.addHeader("Content-Type", "application/x-www-form-urlencoded");
  int code = h.POST(body);
  String resp = h.getString(); h.end();
  JsonDocument d; deserializeJson(d, resp);
  if (code != 200) { String e1 = d["error_description"] | "", e2 = d["error"] | "erro"; err = (e1.length() ? e1 : e2) + " (" + String(code) + ")"; return code; }
  token = d["access_token"] | ""; tokenUntil = millis() + ((uint32_t)(d["expires_in"] | 3600) - 60) * 1000UL;
  String sc = d["scope"] | ""; if (sc.length()) noScope = sc.indexOf("user-modify-playback-state") < 0;
  String rt = d["refresh_token"] | "";
  if (rt.length() && rt != S.spRef) { S.spRef = rt; saveSettings(); }
  return 200;
}
static bool refresh() {
  String err; int c = tokenCall("grant_type=refresh_token&refresh_token=" + formEnc(S.spRef), err);
  if (c == 200) return true;
  status = "erro ao renovar acesso: " + err;
  if (c == 400) { S.spRef = ""; saveSettings(); status = "acesso revogado, conecte de novo"; }
  return false;
}
// Chamado pelo painel: troca o código da autorização pelo refresh token
static String exchange(const String& code) {
  if (S.spId.length() < 8 || S.spSec.length() < 8) return "preencha Client ID e Client Secret";
  String err; int c = tokenCall("grant_type=authorization_code&code=" + formEnc(code) + "&redirect_uri=" + formEnc(REDIRECT), err);
  if (c != 200) return "nao deu: " + err;
  status = "conectado"; wake = true; return "";
}
static void forget() { S.spRef = ""; token = ""; saveSettings(); xSemaphoreTake(mx, portMAX_DELAY); cur = Now(); xSemaphoreGive(mx); status = "desligado"; }

// Conexão reaproveitada com api.spotify.com (evita um aperto de mão TLS a cada consulta)
static TLSClient* api = nullptr;
static int apiCall(const char* method, const String& path, bool parse) {
  if (!token.length() || millis() > tokenUntil) { if (!refresh()) return -2; }
  if (!api) { api = new TLSClient(); api->setInsecure(); }
  errMsg = ""; errReason = "";
  HTTPClient h; h.setReuse(true); h.setTimeout(6000);
  if (!h.begin(*api, "https://api.spotify.com/v1" + path)) return -1;
  h.addHeader("Authorization", "Bearer " + token);
  const char* hk[] = { "Retry-After" }; h.collectHeaders(hk, 1);
  int code;
  if (!strcmp(method, "GET")) code = h.GET();
  else { h.addHeader("Content-Length", "0"); code = h.sendRequest(method, (uint8_t*)nullptr, 0); }
  if (code == 429) { String ra = h.header("Retry-After"); backoffUntil = millis() + max(5, (int)ra.toInt()) * 1000UL; }
  if (code == 401) token = "";
  if (parse && code == 200) {
    // só o que a tela usa (a resposta inteira tem dezenas de KB)
    JsonDocument f; f["is_playing"] = true; f["progress_ms"] = true; f["currently_playing_type"] = true;
    JsonObject it = f["item"].to<JsonObject>(); it["name"] = true; it["duration_ms"] = true; it["artists"][0]["name"] = true; it["album"]["name"] = true; it["show"]["name"] = true;
    JsonObject dv = f["device"].to<JsonObject>(); dv["name"] = true; dv["volume_percent"] = true; dv["supports_volume"] = true;
    JsonDocument d; DeserializationError e = deserializeJson(d, h.getStream(), DeserializationOption::Filter(f));
    if (!e) {
      Now n; n.ok = true; n.playing = d["is_playing"] | false; n.prog = d["progress_ms"] | 0; n.at = millis();
      n.episode = strcmp(d["currently_playing_type"] | "", "episode") == 0;
      n.title = d["item"]["name"] | ""; n.dur = d["item"]["duration_ms"] | 0;
      n.artist = n.episode ? String(d["item"]["show"]["name"] | "") : String(d["item"]["artists"][0]["name"] | "");
      n.album = d["item"]["album"]["name"] | "";
      n.dev = d["device"]["name"] | ""; n.vol = (d["device"]["supports_volume"] | true) ? (d["device"]["volume_percent"] | -1) : -1;
      if (n.playing == optPlay) optUntil = 0;
      if (n.vol == volWant && pendingVol < 0) volUntil = 0;
      xSemaphoreTake(mx, portMAX_DELAY);
      bool changed = n.title != cur.title || n.artist != cur.artist;
      n.rev = cur.rev + (changed ? 1 : 0); cur = n;
      xSemaphoreGive(mx);
      if (changed && n.playing && n.title.length() && S.spBanner) agenda::notify("spotify", n.title, n.artist, 2);
    }
  } else if (code >= 400) {   // 200 e 204 de comando não têm corpo: ler esperaria o servidor fechar a conexão
    String b = h.getSize() > 0 ? h.getString() : String(""); JsonDocument d;
    if (b.length() && !deserializeJson(d, b)) { errMsg = d["error"]["message"] | ""; errReason = d["error"]["reason"] | ""; }
  }
  h.end();
  if (code < 0) { delete api; api = nullptr; }
  return code;
}

// Manda um comando e traduz a recusa para a tela. Conexão velha ou token vencido: tenta mais uma vez.
static int order(const char* name, const char* method, const String& path) {
  int code = apiCall(method, path, false);
  String low = errMsg; low.toLowerCase(); bool perm = low.indexOf("permission") >= 0 || low.indexOf("scope") >= 0;
  if (code == -1 || code == -2 || (code == 401 && !perm)) { code = apiCall(method, path, false); low = errMsg; low.toLowerCase(); perm = low.indexOf("permission") >= 0 || low.indexOf("scope") >= 0; }
  lastCmd = String(name) + " " + code + (errMsg.length() ? " " + errMsg : String("")) + (errReason.length() ? " [" + errReason + "]" : String(""));
  if (code >= 200 && code < 300) return code;
  if (perm) { noScope = true; say("Falta permissao: autorize de novo no painel"); }
  else if (low.indexOf("premium") >= 0 || errReason == "PREMIUM_REQUIRED") say("O Spotify pede conta Premium");
  else if (low.indexOf("restricted device") >= 0) say("Este aparelho nao aceita controle de fora");
  else if (code == 404) say("Abra o Spotify em um aparelho");
  else if (code == 429) say("Muitos pedidos, espere um pouco");
  else if (code == 403) say(!strcmp(name, "volume") ? "Este aparelho nao deixa mudar" : "O Spotify nao permitiu agora");
  else say(code < 0 ? "Sem conexao com o Spotify" : "O Spotify deu erro, tente de novo");
  return code;
}

static void task(void*) {
  uint32_t next = 0;
  for (;;) {
    if (gameFocus) { if (api) { delete api; api = nullptr; } pendingCmd = 0; pendingVol = -1; status = "em pausa: modo jogo"; delay(300); continue; }
    bool due = wake || millis() >= next, asked = pendingCmd || pendingVol >= 0;
    // pedido que não dá para mandar agora é descartado: não pode sair sozinho minutos depois
    if (asked && (millis() < backoffUntil || (configured() && WiFi.status() != WL_CONNECTED))) { say(millis() < backoffUntil ? "Muitos pedidos, espere um pouco" : "Sem Wi-Fi agora"); pendingCmd = 0; pendingVol = -1; optUntil = volUntil = 0; }
    if (!due || millis() < backoffUntil) { delay(100); continue; }
    wake = false;
    if (!configured()) { status = S.spRef.length() ? status : String("desligado"); if (cur.ok) { xSemaphoreTake(mx, portMAX_DELAY); cur = Now(); xSemaphoreGive(mx); } next = millis() + 3000; continue; }
    if (WiFi.status() != WL_CONNECTED) { status = "sem Wi-Fi"; next = millis() + 3000; continue; }
    int c = pendingCmd; pendingCmd = 0; int v = pendingVol; pendingVol = -1; bool sent = c || v >= 0;
    if (c) {
      Now n = snap(); int code = 0;
      if (c == 1 || c == 4 || c == 5) { bool pause = c == 5 || (c == 1 && n.playing); code = order(pause ? "pausar" : "tocar", "PUT", pause ? "/me/player/pause" : "/me/player/play"); }
      else if (c == 2) code = order("proxima", "POST", "/me/player/next");
      else if (c == 3) code = order("anterior", "POST", "/me/player/previous");
      if (code < 200 || code > 299) optUntil = 0;
    }
    if (v >= 0) { int code = order("volume", "PUT", "/me/player/volume?volume_percent=" + String(v)); if (code < 200 || code > 299) volUntil = 0; }
    if (sent) { if (millis() < backoffUntil) { status = "limite de pedidos do Spotify, espera de " + String((backoffUntil - millis()) / 1000) + " s"; continue; } delay(350); }
    int code = apiCall("GET", "/me/player?additional_types=episode", true);
    if (code == 200) { Now n = snap(); status = n.playing ? "tocando: " + n.title : "pausado"; }
    else if (code == 204) { xSemaphoreTake(mx, portMAX_DELAY); bool had = cur.title.length(); cur.playing = false; cur.ok = true; cur.vol = -1; cur.dev = ""; if (had) cur.prog = progress(cur); cur.at = millis(); xSemaphoreGive(mx); status = "nada tocando"; }
    else if (code == 403) status = "sem permissao (a conta do app precisa ser Premium e estar na lista de usuarios)";
    else if (code == 401) status = "renovando acesso...";
    else if (code == 429) status = "limite de pedidos do Spotify, espera de " + String((backoffUntil - millis()) / 1000) + " s";
    else if (code > 0) status = "erro " + String(code) + " do Spotify";
    else if (code == -2) { /* status já explica */ }
    else if (code < 0) status = "sem conexao com o Spotify";
    Now n = snap();
    next = millis() + (sent ? 1500 : n.playing ? 4000 : 12000);   // depois de um comando confere logo se pegou
  }
}

static void begin() {
  if (!mx) mx = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(task, "spot", 12288, nullptr, 1, nullptr, 0);
}

}  // namespace spot
