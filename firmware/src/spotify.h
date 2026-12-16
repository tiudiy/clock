// spotify.h — "tocando agora" do Spotify pela Web API (com o app do próprio dono, modo Desenvolvimento).
// O painel guarda Client ID e Client Secret; a pessoa autoriza no navegador e cola o endereço de volta;
// o relógio troca o código por um refresh token e passa a perguntar a música a cada poucos segundos.
#pragma once
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <base64.h>
#include "state.h"
#include "agenda.h"

namespace spot {

static const char* REDIRECT = "http://127.0.0.1:8888/callback";
static const char* SCOPES = "user-read-currently-playing user-read-playback-state user-modify-playback-state";

struct Now { bool ok = false, playing = false, episode = false; String title, artist, album; uint32_t prog = 0, dur = 0, at = 0; uint32_t rev = 0; };
static Now cur;
static SemaphoreHandle_t mx = nullptr;
static String status = "desligado";
static String token; static uint32_t tokenUntil = 0;
static volatile int pendingCmd = 0;          // 1 tocar/pausar, 2 próxima, 3 anterior
static volatile bool wake = false;
static uint32_t backoffUntil = 0;

static bool configured() { return S.spId.length() > 8 && S.spSec.length() > 8 && S.spRef.length() > 8; }
static Now snap() { Now n; if (!mx) return n; xSemaphoreTake(mx, portMAX_DELAY); n = cur; xSemaphoreGive(mx); return n; }
static uint32_t progress(const Now& n) { if (!n.playing) return n.prog; uint32_t p = n.prog + (millis() - n.at); return n.dur && p > n.dur ? n.dur : p; }
static void cmd(int c) { pendingCmd = c; wake = true; }

static String basic() { return "Basic " + base64::encode(S.spId + ":" + S.spSec); }
static String formEnc(const String& s) { String o; const char* h = "0123456789ABCDEF"; for (uint8_t c : s) { if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c; else { o += '%'; o += h[c >> 4]; o += h[c & 15]; } } return o; }

// Pede um token em accounts.spotify.com. body já em form-urlencoded. Guarda um refresh token novo se vier.
static int tokenCall(const String& body, String& err) {
  WiFiClientSecure c; c.setInsecure(); HTTPClient h; h.setTimeout(8000);
  if (!h.begin(c, "https://accounts.spotify.com/api/token")) { err = "sem conexao"; return -1; }
  h.addHeader("Authorization", basic()); h.addHeader("Content-Type", "application/x-www-form-urlencoded");
  int code = h.POST(body);
  String resp = h.getString(); h.end();
  JsonDocument d; deserializeJson(d, resp);
  if (code != 200) { String e1 = d["error_description"] | "", e2 = d["error"] | "erro"; err = (e1.length() ? e1 : e2) + " (" + String(code) + ")"; return code; }
  token = d["access_token"] | ""; tokenUntil = millis() + ((uint32_t)(d["expires_in"] | 3600) - 60) * 1000UL;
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
static WiFiClientSecure* api = nullptr;
static int apiCall(const char* method, const String& path, bool parse) {
  if (!token.length() || millis() > tokenUntil) { if (!refresh()) return -2; }
  if (!api) { api = new WiFiClientSecure(); api->setInsecure(); }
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
    JsonDocument d; DeserializationError e = deserializeJson(d, h.getStream(), DeserializationOption::Filter(f));
    if (!e) {
      Now n; n.ok = true; n.playing = d["is_playing"] | false; n.prog = d["progress_ms"] | 0; n.at = millis();
      n.episode = strcmp(d["currently_playing_type"] | "", "episode") == 0;
      n.title = d["item"]["name"] | ""; n.dur = d["item"]["duration_ms"] | 0;
      n.artist = n.episode ? String(d["item"]["show"]["name"] | "") : String(d["item"]["artists"][0]["name"] | "");
      n.album = d["item"]["album"]["name"] | "";
      xSemaphoreTake(mx, portMAX_DELAY);
      bool changed = n.title != cur.title || n.artist != cur.artist;
      n.rev = cur.rev + (changed ? 1 : 0); cur = n;
      xSemaphoreGive(mx);
      if (changed && n.playing && n.title.length() && S.spBanner) agenda::notify("spotify", n.title, n.artist, 2);
    }
  } else if (code > 0 && code != 200) h.getString();
  h.end();
  if (code < 0) { delete api; api = nullptr; }
  return code;
}

static void task(void*) {
  uint32_t next = 0;
  for (;;) {
    bool due = wake || millis() >= next;
    if (!due || millis() < backoffUntil) { delay(100); continue; }
    wake = false;
    if (!configured()) { status = S.spRef.length() ? status : String("desligado"); if (cur.ok) { xSemaphoreTake(mx, portMAX_DELAY); cur = Now(); xSemaphoreGive(mx); } next = millis() + 3000; continue; }
    if (WiFi.status() != WL_CONNECTED) { status = "sem Wi-Fi"; next = millis() + 3000; continue; }
    int c = pendingCmd; pendingCmd = 0;
    if (c) {
      Now n = snap(); int code = 0;
      if (c == 1) code = apiCall("PUT", n.playing ? "/me/player/pause" : "/me/player/play", false);
      else if (c == 2) code = apiCall("POST", "/me/player/next", false);
      else if (c == 3) code = apiCall("POST", "/me/player/previous", false);
      if (code == 403) status = "controle precisa do Spotify Premium";
      else if (code == 404) status = "nenhum aparelho tocando agora";
      delay(350);
    }
    int code = apiCall("GET", "/me/player/currently-playing?additional_types=episode", true);
    if (code == 200) { Now n = snap(); status = n.playing ? "tocando: " + n.title : "pausado"; }
    else if (code == 204) { xSemaphoreTake(mx, portMAX_DELAY); bool had = cur.title.length(); cur.playing = false; cur.ok = true; if (had) cur.prog = progress(cur); cur.at = millis(); xSemaphoreGive(mx); status = "nada tocando"; }
    else if (code == 403) status = "sem permissao (a conta do app precisa ser Premium e estar na lista de usuarios)";
    else if (code == 401) status = "renovando acesso...";
    else if (code == -2) { /* status já explica */ }
    else if (code < 0) status = "sem conexao com o Spotify";
    Now n = snap();
    next = millis() + (n.playing ? 4000 : 12000);
  }
}

static void begin() {
  if (!mx) mx = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(task, "spot", 12288, nullptr, 1, nullptr, 0);
}

}  // namespace spot
