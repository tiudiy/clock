// net.h — Wi-Fi, hora pela internet, clima, avisos do ntfy, calendário .ics e o painel web.
#pragma once
#include <functional>
#include <algorithm>
#include <WiFi.h>
#include "tls.h"
#include <HTTPClient.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include "state.h"
#include "agenda.h"
#include "spotify.h"
#include "panel_html.h"

namespace net {

static WebServer server(80);
static DNSServer dns;
volatile bool wantCalib = false, wantWx = false;
static bool apMode = false;
static String ip = "";
static String ntfyStatus = "desligado", icsStatus = "sem calendario";
static volatile bool wantIcs = true;
static volatile bool ntfyRestart = false;

// Redes por perto (para o painel listar e a pessoa só digitar a senha)
struct Net { String ssid; int rssi; bool lock; };
static std::vector<Net> nets;
static void scanNow() {
  int n = WiFi.scanNetworks(false, false);
  nets.clear();
  for (int i = 0; i < n; i++) {
    String id = WiFi.SSID(i); if (!id.length()) continue;
    bool dup = false; for (auto& x : nets) if (x.ssid == id) { dup = true; if (WiFi.RSSI(i) > x.rssi) x.rssi = WiFi.RSSI(i); }
    if (!dup) nets.push_back({ id, WiFi.RSSI(i), WiFi.encryptionType(i) != WIFI_AUTH_OPEN });
  }
  std::sort(nets.begin(), nets.end(), [](const Net& a, const Net& b) { return a.rssi > b.rssi; });
  if (nets.size() > 20) nets.resize(20);
  WiFi.scanDelete();
  Serial.printf("[wifi] %d redes por perto\n", (int)nets.size());
}

static void startAP() {
  apMode = true;
  WiFi.persistent(false);
  WiFi.disconnect(true, true); delay(100);
  WiFi.mode(WIFI_AP); delay(100);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  bool ok = false;
  for (int i = 0; i < 3 && !ok; i++) { ok = WiFi.softAP(AP_NAME, nullptr, 6, 0, 4); if (!ok) delay(300); }
  dns.start(53, "*", WiFi.softAPIP());
  ip = WiFi.softAPIP().toString();
  Serial.printf("[wifi] modo configuracao: rede %s canal 6 ip %s softAP=%s mac=%s\n", AP_NAME, ip.c_str(), ok ? "ok" : "FALHOU", WiFi.softAPmacAddress().c_str());
}

static bool begun = false;
static void early() {
  if (!S.ssid.length()) return;
  WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setHostname(MDNS_NAME); WiFi.begin(S.ssid.c_str(), S.pass.c_str()); begun = true;
}
static bool connectWifi(uint32_t timeoutMs = 15000) {
  if (!S.ssid.length()) return false;
  Serial.printf("[wifi] conectando em %s...\n", S.ssid.c_str());
  if (!begun) early();
  begun = false;
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < timeoutMs) delay(200);
  if (WiFi.status() != WL_CONNECTED) { Serial.printf("[wifi] nao conectou (status %d)\n", WiFi.status()); WiFi.disconnect(true); return false; }
  ip = WiFi.localIP().toString();
  configTzTime(S.tz.c_str(), "pool.ntp.org", "time.google.com");
  MDNS.begin(MDNS_NAME); MDNS.addService("http", "tcp", 80);
  Serial.printf("[wifi] conectado: %s\n", ip.c_str());
  return true;
}

static String wxFromCode(int c) {
  if (c >= 95) return "storm";
  if (c == 45 || c == 48) return "cloud";
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return "snow";
  if (c >= 51) return "rain";
  if (c >= 2) return "cloud";
  return "clear";
}
static float hhmm(const char* iso) { const char* t = strchr(iso, 'T'); if (!t) return 0; return atoi(t + 1) + atoi(t + 4) / 60.0f; }

// Observação real (METAR) da estação de aeroporto mais próxima: o que está acontecendo
// de verdade agora, medido. Os modelos do Open-Meteo são previsão e erram muito em
// pancadas de verão no Brasil (diziam tempestade com céu só nublado). Grátis, sem chave.
static bool fetchObs() {
  TLSClient c; c.setInsecure(); HTTPClient h; h.setTimeout(10000);
  char url[200];
  snprintf(url, sizeof(url), "https://aviationweather.gov/api/data/metar?format=json&bbox=%.2f,%.2f,%.2f,%.2f", S.lat - 0.6f, S.lon - 0.6f, S.lat + 0.6f, S.lon + 0.6f);
  h.useHTTP10(true);
  if (!h.begin(c, url)) return false;
  int code = h.GET();
  if (code != 200) { Serial.printf("[obs] HTTP %d\n", code); h.end(); return false; }
  JsonDocument d; DeserializationError e = deserializeJson(d, h.getStream()); h.end();
  if (e || !d.is<JsonArray>()) { Serial.println("[obs] sem estacao por perto"); return false; }
  time_t now = time(nullptr); JsonObject best; float bd = 1e9;
  for (JsonObject o : d.as<JsonArray>()) {
    long t = o["obsTime"] | 0L; if (!t || now - t > 2 * 3600 || !o["temp"].is<float>()) continue;   // só observação recente
    float dy = (o["lat"] | 0.0f) - S.lat, dx = ((o["lon"] | 0.0f) - S.lon) * cosf(S.lat * 0.01745f), dd = dx * dx + dy * dy;
    if (dd < bd) { bd = dd; best = o; }
  }
  if (best.isNull()) { Serial.println("[obs] nenhuma observacao recente"); return false; }
  String wx = " " + String(best["wxString"] | "") + " ", cov = best["cover"] | "";
  // tira o que é "nas vizinhanças" (VC...): não está caindo aqui
  String here; { int i = 0; while (i < (int)wx.length()) { int j = wx.indexOf(' ', i); if (j < 0) j = wx.length(); String t = wx.substring(i, j); if (t.length() && !t.startsWith("VC") && !t.startsWith("RE")) here += " " + t; i = j + 1; } }
  here += " ";
  bool ts = here.indexOf("TS") >= 0, sn = here.indexOf("SN") >= 0 || here.indexOf("SG") >= 0,
       rn = here.indexOf("RA") >= 0 || here.indexOf("DZ") >= 0 || here.indexOf("SH") >= 0 || here.indexOf("GR") >= 0,
       fg = here.indexOf("FG") >= 0 || here.indexOf("BR") >= 0;
  int cl = cov == "OVC" || cov == "OVX" ? 100 : cov == "BKN" ? 75 : cov == "SCT" ? 45 : cov == "FEW" ? 20 : 5;
  String k = ts ? "storm" : sn ? "snow" : rn ? "rain" : (fg || cl >= 75) ? "cloud" : "clear";
  int t = lround(best["temp"].as<float>()), dp = lround(best["dewp"] | (float)t);
  W.feels += t - W.temp; W.temp = t;
  W.hum = constrain(lround(100 * expf(17.625f * dp / (243.04f + dp)) / expf(17.625f * t / (243.04f + t))), 1, 100);
  if (best["wspd"].is<int>()) W.wind = lround(best["wspd"].as<int>() * 1.852f);
  W.kind = k; W.fog = fg && !rn && !ts; W.cloud = rn || ts ? max(cl, 85) : cl;
  W.code = ts ? 95 : sn ? 73 : rn ? 61 : W.fog ? 45 : cl >= 75 ? 3 : cl >= 45 ? 2 : cl >= 20 ? 1 : 0;
  if (!rn && !ts && !sn) W.rainMM = 0;
  W.src = "observado"; W.stn = best["icaoId"] | ""; W.obsAge = (now - (long)(best["obsTime"] | 0L)) / 60;
  Serial.printf("[obs] %s %s -> %s, %d graus (%d min atras)\n", W.stn.c_str(), (const char*)(best["rawOb"] | ""), k.c_str(), t, W.obsAge);
  return true;
}

static bool fetchWeather() {
  TLSClient c; c.setInsecure();
  HTTPClient h;
  char url[768];
  snprintf(url, sizeof(url), "https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f&current=temperature_2m,apparent_temperature,relative_humidity_2m,wind_speed_10m,wind_direction_10m,wind_gusts_10m,weather_code,cloud_cover,precipitation,rain,showers,is_day,uv_index&minutely_15=precipitation&past_minutely_15=2&forecast_minutely_15=2&hourly=temperature_2m,weather_code,precipitation_probability&forecast_hours=7&daily=temperature_2m_max,temperature_2m_min,weather_code,sunrise,sunset,precipitation_probability_max,precipitation_sum,uv_index_max&timezone=auto&forecast_days=4", S.lat, S.lon);
  h.useHTTP10(true);   // sem "chunked": o getStream() entrega o JSON limpo
  if (!h.begin(c, url)) { Serial.println("[clima] falha ao abrir a URL"); return false; }
  int code = h.GET();
  if (code != 200) { Serial.printf("[clima] HTTP %d\n", code); h.end(); return false; }
  JsonDocument d; DeserializationError e = deserializeJson(d, h.getStream()); h.end();
  if (e) { Serial.printf("[clima] JSON invalido: %s\n", e.c_str()); return false; }
  W.temp = lround(d["current"]["temperature_2m"].as<float>()); W.feels = lround(d["current"]["apparent_temperature"].as<float>());
  W.hum = d["current"]["relative_humidity_2m"] | 60; W.wind = lround(d["current"]["wind_speed_10m"].as<float>());
  W.code = d["current"]["weather_code"] | 0; W.kind = wxFromCode(W.code);
  W.cloud = d["current"]["cloud_cover"] | (W.kind == "clear" ? 10 : 70); W.rainMM = d["current"]["precipitation"] | 0.0f;
  W.fog = W.code == 45 || W.code == 48;
  // O código do "agora" vem de modelo e às vezes diz sol/nublado com chuva caindo.
  // Se há chuva medida agora ou nos 15 min ao redor, mostra chuva.
  { float pr = W.rainMM, sh = d["current"]["showers"] | 0.0f, rn = d["current"]["rain"] | 0.0f, m15 = 0;
    for (JsonVariant v : d["minutely_15"]["precipitation"].as<JsonArray>()) m15 = max(m15, v.as<float>());
    float wet = max(max(pr, sh), max(rn, m15));
    W.rainMM = wet;
    if (wet >= 0.1f && (W.kind == "clear" || W.kind == "cloud")) { W.kind = "rain"; if (W.cloud < 80) W.cloud = 85; }
    Serial.printf("[clima] codigo %d, chuva agora %.1f mm, 15min %.1f mm\n", W.code, pr, m15); }
  W.gust = lround(d["current"]["wind_gusts_10m"] | 0.0f); W.wdir = d["current"]["wind_direction_10m"] | 0; W.uv = d["current"]["uv_index"] | 0.0f;
  W.pop = d["daily"]["precipitation_probability_max"][0] | 0; W.rainDay = d["daily"]["precipitation_sum"][0] | 0.0f;
  for (int i = 0; i < 6; i++) { W.hT[i] = lround(d["hourly"]["temperature_2m"][i + 1] | 0.0f); W.hK[i] = wxFromCode(d["hourly"]["weather_code"][i + 1] | 0); W.hP[i] = d["hourly"]["precipitation_probability"][i + 1] | 0; W.hH[i] = (int)hhmm(d["hourly"]["time"][i + 1] | "T00:00"); }
  W.rise = hhmm(d["daily"]["sunrise"][0] | "T05:30"); W.set = hhmm(d["daily"]["sunset"][0] | "T18:40");
  for (int i = 0; i < 4; i++) { W.hiT[i] = lround(d["daily"]["temperature_2m_max"][i].as<float>()); W.loT[i] = lround(d["daily"]["temperature_2m_min"][i].as<float>()); String dt = d["daily"]["time"][i] | ""; struct tm t = {}; t.tm_year = dt.substring(0, 4).toInt() - 1900; t.tm_mon = dt.substring(5, 7).toInt() - 1; t.tm_mday = dt.substring(8, 10).toInt(); t.tm_hour = 12; mktime(&t); W.dk[i] = DIAS[t.tm_wday]; }
  W.src = "modelo"; W.stn = ""; W.obsAge = -1;
  fetchObs();   // se houver estação perto com dado recente, ela manda no "agora"
  W.valid = true;
  Serial.printf("[clima] %d graus, %s (%s)\n", W.temp, W.kind.c_str(), W.src.c_str());
  return true;
}

static bool fetchIcs() {
  if (!S.ics.length()) { agenda::cal.clear(); icsStatus = "sem calendario"; return false; }
  String url = S.ics; url.replace("webcal://", "https://");
  TLSClient c; c.setInsecure();
  HTTPClient h; h.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); h.setTimeout(15000);
  if (!h.begin(c, url)) { icsStatus = "endereco invalido"; return false; }
  int code = h.GET();
  if (code != 200) { icsStatus = "erro " + String(code); h.end(); return false; }
  WiFiClient* st = h.getStreamPtr();
  std::vector<agenda::Ev> out; agenda::IcsState is; String line, prev;
  uint32_t t0 = millis();
  while ((h.connected() || st->available()) && millis() - t0 < 30000) {
    if (!st->available()) { delay(2); continue; }
    line = st->readStringUntil('\n');
    if (line.startsWith(" ") || line.startsWith("\t")) { prev.trim(); prev += line.substring(1); continue; }
    if (prev.length()) agenda::icsLine(is, prev, out);
    prev = line;
  }
  if (prev.length()) agenda::icsLine(is, prev, out);
  h.end();
  agenda::cal = out;
  icsStatus = String(out.size()) + " eventos nos proximos 7 dias";
  Serial.printf("[ics] %s\n", icsStatus.c_str());
  return true;
}

// Fluxo do ntfy: uma linha JSON por aviso
static void ntfyTask(void*) {
  String lastId = "";
  for (;;) {
    if (gameFocus) { ntfyStatus = "em pausa: modo jogo"; delay(500); continue; }
    if (!S.ntfy.length() || WiFi.status() != WL_CONNECTED) { ntfyStatus = S.ntfy.length() ? "sem Wi-Fi" : "desligado"; delay(3000); continue; }
    TLSClient c; c.setInsecure(); c.setTimeout(70);
    ntfyRestart = false;
    if (!c.connect("ntfy.sh", 443)) { ntfyStatus = "sem conexao com ntfy.sh"; delay(10000); continue; }
    String path = "/" + S.ntfy + "/json" + (lastId.length() ? "?since=" + lastId : "");
    c.print("GET " + path + " HTTP/1.1\r\nHost: ntfy.sh\r\nUser-Agent: relogio-construtor\r\nConnection: keep-alive\r\n\r\n");
    ntfyStatus = "conectado a ntfy.sh/" + S.ntfy;
    bool body = false;
    uint32_t lastData = millis();
    while (c.connected() && !ntfyRestart && !gameFocus) {
      if (!c.available()) { if (millis() - lastData > 90000) break; delay(20); continue; }
      String l = c.readStringUntil('\n'); lastData = millis(); l.trim();
      if (!body) { if (l.length() == 0) body = true; continue; }
      if (!l.startsWith("{")) continue;   // tamanhos do "chunked"
      JsonDocument d; if (deserializeJson(d, l)) continue;
      if (strcmp(d["event"] | "", "message") != 0) continue;
      lastId = d["id"] | "";
      String title = d["title"] | "", msg = d["message"] | "", src = "aviso";
      for (JsonVariant t : d["tags"].as<JsonArray>()) { String s = t.as<String>(); s.toLowerCase(); if (agenda::guessSrc(s, "", "") != "aviso") src = agenda::guessSrc(s, "", ""); }
      if (src == "aviso") src = agenda::guessSrc("", "", title);
      if (src == "aviso" && title.startsWith("Fwd")) src = "email";
      int prio = d["priority"] | 3;
      if (!title.length()) { title = msg; msg = ""; }
      String from = "";
      if (src == "whatsapp" || src == "teams") { int k = title.indexOf(": "); if (k > 0 && agenda::guessSrc("", title.substring(0, k), "") == src) title = title.substring(k + 2); }
      if (src == "alarme") agenda::ring(title); else agenda::notify(src, title, msg, prio, from);
    }
    c.stop();
    ntfyStatus = "reconectando...";
    delay(2000);
  }
}

// Tarefa de fundo: clima a cada 20 min, calendário a cada 15 min
static void bgTask(void*) {
  uint32_t lastWx = 0, lastIcs = 0;
  for (;;) {
    if (gameFocus) { delay(500); continue; }
    if (simOn) { delay(1000); continue; }   // simulação: o clima é inventado, e reiniciar para achar o Wi-Fi interromperia a amostra
    if (WiFi.status() == WL_CONNECTED) {
      if (wantWx) { wantWx = false; lastWx = 0; }
      if (!lastWx || millis() - lastWx > 10 * 60000UL) { if (fetchWeather()) lastWx = millis(); else lastWx = millis() - 8 * 60000UL; }
      if (wantIcs || millis() - lastIcs > 15 * 60000UL) { wantIcs = false; fetchIcs(); lastIcs = millis(); }
    } else if (apMode && S.ssid.length() && WiFi.softAPgetStationNum() == 0 && millis() > 180000UL) {
      Serial.println("[wifi] tentando a rede salva de novo"); ESP.restart();   // a rede pode ter voltado
    }
    delay(1000);
  }
}

// ─── Painel web ───────────────────────────────────────────────────────────
static String stateJson() {
  JsonDocument d;
  JsonObject s = d["s"].to<JsonObject>();
  s["ssid"] = S.ssid; s["city"] = S.city; s["lat"] = S.lat; s["lon"] = S.lon; s["tz"] = S.tz; s["ntfy"] = S.ntfy; s["ics"] = S.ics; s["msg"] = S.msg;
  SimKeep L = looks();
  s["theme"] = L.theme; s["h24"] = S.h24; s["outfit"] = L.outfit; s["uiTheme"] = L.uiTheme; s["face"] = L.face; s["dnd"] = S.dnd; s["dndFrom"] = S.dndFrom; s["dndTo"] = S.dndTo; s["vol"] = S.volume; s["bright"] = S.bright;
  s["tpSwap"] = S.tpSwap; s["tpInvX"] = S.tpInvX; s["tpInvY"] = S.tpInvY; s["lcdInv"] = S.lcdInvert; s["lcdBgr"] = S.lcdBGR;
  { char b[8]; auto hx = [&](int32_t v) { snprintf(b, 8, "#%06x", (unsigned)(v & 0xFFFFFF)); return String(b); };
    s["offDay"] = S.offDay < 0 ? String("") : hx(S.offDay); s["offNight"] = S.offNight < 0 ? String("") : hx(S.offNight);
    s["offDayDef"] = hx(OFF_DAY_DEF); s["offNightDef"] = hx(OFF_NIGHT_DEF); }
  JsonArray ev = d["events"].to<JsonArray>();
  for (auto& e : agenda::events) { JsonObject o = ev.add<JsonObject>(); o["t"] = e.title; o["m"] = e.min; o["d"] = e.days; o["dt"] = e.date; o["l"] = e.lead; o["a"] = e.alarm; }
  JsonArray cal = d["cal"].to<JsonArray>();
  for (auto& e : agenda::cal) { JsonObject o = cal.add<JsonObject>(); o["t"] = e.title; o["m"] = e.min; o["dt"] = e.date; }
  JsonArray hi = d["history"].to<JsonArray>();
  for (auto& n : agenda::history) { JsonObject o = hi.add<JsonObject>(); o["src"] = n.src; o["t"] = n.title; o["msg"] = n.msg; o["at"] = n.at; }
  JsonObject st = d["status"].to<JsonObject>();
  st["ip"] = ip; st["ap"] = apMode; st["rssi"] = WiFi.RSSI(); st["ntfy"] = ntfyStatus; st["ics"] = icsStatus; st["temp"] = W.temp; st["wx"] = W.kind; st["wcode"] = W.code; st["rainMM"] = W.rainMM; st["wxSrc"] = W.src; st["wxStn"] = W.stn; st["wxAge"] = W.obsAge; st["forceWx"] = forceWx;
  st["time"] = pad2(NOW.tm_hour) + ":" + pad2(NOW.tm_min); st["heap"] = ESP.getFreeHeap(); st["psram"] = ESP.getFreePsram(); st["fw"] = "1.13.0"; st["sim"] = (bool)simOn;
  st["bat"] = bat::pct; st["batV"] = roundf(bat::volts * 100) / 100; st["batPinMv"] = bat::pinMv; st["chg"] = bat::chg.on; st["usb"] = bat::usb;
  s["spId"] = S.spId; s["spSec"] = S.spSec.length() > 0; s["spOk"] = S.spRef.length() > 0; s["spBan"] = S.spBanner;
  { spot::Now n = spot::snap(); JsonObject sp = d["spotify"].to<JsonObject>(); sp["status"] = spot::status; sp["playing"] = n.playing; sp["title"] = n.title; sp["artist"] = n.artist; sp["prog"] = spot::progress(n); sp["dur"] = n.dur; sp["vol"] = n.vol; sp["cmd"] = spot::lastCmd; sp["noScope"] = (bool)spot::noScope; sp["redirect"] = spot::REDIRECT; sp["scopes"] = spot::SCOPES; }
  String out; serializeJson(d, out); return out;
}
static std::function<void()> onSettingsChanged;
static String urlenc(const String& s) { String o; const char* h = "0123456789ABCDEF"; for (uint8_t c : s) { if (isalnum(c) || c == '-' || c == '_' || c == '.') o += (char)c; else { o += '%'; o += h[c >> 4]; o += h[c & 15]; } } return o; }

static void setupServer() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", PANEL_HTML); });
  server.on("/api/state", HTTP_GET, []() { server.send(200, "application/json", stateJson()); });
  server.on("/api/settings", HTTP_POST, []() {
    JsonDocument d; if (deserializeJson(d, server.arg("plain"))) { server.send(400, "text/plain", "json"); return; }
    simStop();   // mexer nos ajustes encerra a simulação
    bool wifiChanged = false, ntfyChanged = false;
    if (d["ssid"].is<const char*>() && d["ssid"].as<String>() != S.ssid) { S.ssid = d["ssid"].as<String>(); wifiChanged = true; }
    if (d["pass"].is<const char*>() && (wifiChanged || d["pass"].as<String>().length())) { S.pass = d["pass"].as<String>(); wifiChanged = true; }
    if (d["city"].is<const char*>()) S.city = d["city"].as<String>();
    if (d["lat"].is<float>() && d["lon"].is<float>() && (fabsf(d["lat"].as<float>() - S.lat) > 0.001f || fabsf(d["lon"].as<float>() - S.lon) > 0.001f)) { S.lat = d["lat"]; S.lon = d["lon"]; wantWx = true; }
    if (d["tz"].is<const char*>()) S.tz = d["tz"].as<String>();
    if (d["ntfy"].is<const char*>() && d["ntfy"].as<String>() != S.ntfy) { S.ntfy = d["ntfy"].as<String>(); ntfyChanged = true; }
    if (d["ics"].is<const char*>() && d["ics"].as<String>() != S.ics) { S.ics = d["ics"].as<String>(); wantIcs = true; }
    if (d["msg"].is<const char*>()) S.msg = d["msg"].as<String>();
    if (d["theme"].is<int>()) S.theme = constrain(d["theme"].as<int>(), 0, NTHEMES - 1);
    if (d["face"].is<int>()) S.face = constrain(d["face"].as<int>(), 0, 5);
    if (d["h24"].is<bool>()) S.h24 = d["h24"]; if (d["outfit"].is<int>()) S.outfit = constrain(d["outfit"].as<int>(), -1, 5); if (d["uiTheme"].is<int>()) S.uiTheme = constrain(d["uiTheme"].as<int>(), 0, 6);
    if (d["dnd"].is<bool>()) S.dnd = d["dnd"]; if (d["dndFrom"].is<int>()) S.dndFrom = d["dndFrom"]; if (d["dndTo"].is<int>()) S.dndTo = d["dndTo"];
    if (d["vol"].is<int>()) S.volume = d["vol"]; if (d["bright"].is<int>()) S.bright = d["bright"];
    if (d["tpSwap"].is<bool>()) S.tpSwap = d["tpSwap"]; if (d["tpInvX"].is<bool>()) S.tpInvX = d["tpInvX"]; if (d["tpInvY"].is<bool>()) S.tpInvY = d["tpInvY"];
    if (d["lcdInv"].is<bool>()) S.lcdInvert = d["lcdInv"];
    if (d["lcdBgr"].is<bool>()) S.lcdBGR = d["lcdBgr"];
    if (d["wx"].is<const char*>()) forceWx = d["wx"].as<String>();
    if (d["spId"].is<const char*>()) { String v = d["spId"].as<String>(); v.trim(); if (v != S.spId) { S.spId = v; S.spRef = ""; } }
    if (d["spSec"].is<const char*>()) { String v = d["spSec"].as<String>(); v.trim(); if (v.length()) { S.spSec = v; } }
    if (d["spBan"].is<bool>()) S.spBanner = d["spBan"];
    auto offCol = [](JsonVariant v, int32_t& out) { if (!v.is<const char*>()) return; String h = v.as<String>(); h.trim(); if (h.startsWith("#")) h.remove(0, 1);
      out = h.length() == 6 ? (int32_t)strtoul(h.c_str(), nullptr, 16) : -1; };
    offCol(d["offDay"], S.offDay); offCol(d["offNight"], S.offNight);
    if (d["play"].is<int>()) { forcePlay = constrain(d["play"].as<int>(), 0, 6); server.send(200, "application/json", "{\"ok\":true}"); return; }
    saveSettings();
    if (ntfyChanged) ntfyRestart = true;
    if (onSettingsChanged) onSettingsChanged();
    server.send(200, "application/json", "{\"ok\":true}");
    if (wifiChanged) { delay(500); ESP.restart(); }
  });
  server.on("/api/events", HTTP_POST, []() {
    JsonDocument d; if (deserializeJson(d, server.arg("plain"))) { server.send(400, "text/plain", "json"); return; }
    agenda::fromJson(d.as<JsonArrayConst>()); agenda::save(); agenda::lastMin = -1;
    server.send(200, "application/json", "{\"ok\":true}");
  });
  // Aviso direto pela rede local: POST JSON {title,msg,src,prio} ou GET /notify?title=...
  auto notifyH = []() {
    String title = server.arg("title"), msg = server.arg("msg"), src = server.arg("src"), app = server.arg("app"), from = server.arg("from"); int prio = server.hasArg("prio") ? server.arg("prio").toInt() : 3;
    if (server.method() == HTTP_POST && server.hasArg("plain")) { JsonDocument d; if (!deserializeJson(d, server.arg("plain"))) { title = d["title"] | title; msg = d["msg"] | msg; src = d["src"] | src; app = d["app"] | app; from = d["from"] | from; prio = d["prio"] | prio; } }
    if (!title.length()) { title = msg.length() ? msg : String("Aviso"); if (msg == title) msg = ""; }
    src = agenda::guessSrc(src, app, title);
    if (src == "alarme") agenda::ring(title); else agenda::notify(src, title, msg, prio, from);
    server.send(200, "application/json", "{\"ok\":true}");
  };
  server.on("/notify", HTTP_ANY, notifyH);
  server.on("/api/notify", HTTP_ANY, notifyH);
  // Spotify: {code} troca o código da autorização; {forget:true} desconecta; {cmd:1|2|3} tocar/pausar, próxima, anterior
  server.on("/api/spotify", HTTP_POST, []() {
    JsonDocument d; if (deserializeJson(d, server.arg("plain"))) { server.send(400, "text/plain", "json"); return; }
    if (d["forget"] | false) { spot::forget(); server.send(200, "application/json", "{\"ok\":true}"); return; }
    if (d["cmd"].is<int>()) { spot::cmd(d["cmd"]); server.send(200, "application/json", "{\"ok\":true}"); return; }
    String code = d["code"] | "";
    int k = code.indexOf("code="); if (k >= 0) { code = code.substring(k + 5); int e = code.indexOf('&'); if (e >= 0) code = code.substring(0, e); }
    code.trim();
    if (code.length() < 20) { server.send(200, "application/json", "{\"ok\":false,\"err\":\"nao achei o codigo no endereco colado\"}"); return; }
    String err = spot::exchange(code);
    JsonDocument o; o["ok"] = err.length() == 0; o["err"] = err; String out; serializeJson(o, out);
    server.send(200, "application/json", out);
  });
  server.on("/api/wx", HTTP_POST, []() { forceWx = ""; wantWx = true; server.send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/ics", HTTP_POST, []() { wantIcs = true; server.send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/geocode", HTTP_GET, []() {
    String q = server.arg("q"); if (q.length() < 2 || apMode) { server.send(200, "application/json", "[]"); return; }
    TLSClient c; c.setInsecure(); HTTPClient h;
    String url = "https://geocoding-api.open-meteo.com/v1/search?count=6&language=pt&format=json&name=" + urlenc(q);
    if (!h.begin(c, url) || h.GET() != 200) { h.end(); server.send(502, "application/json", "[]"); return; }
    JsonDocument in; deserializeJson(in, h.getStream()); h.end();
    JsonDocument out; JsonArray a = out.to<JsonArray>();
    for (JsonObject r : in["results"].as<JsonArray>()) { JsonObject o = a.add<JsonObject>(); o["name"] = r["name"]; o["admin1"] = r["admin1"]; o["country"] = r["country"]; o["lat"] = r["latitude"]; o["lon"] = r["longitude"]; }
    String s; serializeJson(out, s); server.send(200, "application/json", s);
  });
  server.on("/api/time", HTTP_POST, []() {
    JsonDocument d; deserializeJson(d, server.arg("plain"));
    double t = d["t"] | 0.0; time_t cur = time(nullptr);
    if (t > 1.6e9 && (cur < 1.6e9 || fabs(t - cur) > 30)) { struct timeval tv = { (time_t)t, 0 }; settimeofday(&tv, nullptr); Serial.printf("[hora] ajustada pelo navegador\n"); }
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/api/scan", HTTP_GET, []() {
    if (server.hasArg("fresh")) { if (apMode) WiFi.mode(WIFI_AP_STA); scanNow(); }
    JsonDocument d; JsonArray a = d.to<JsonArray>();
    for (auto& n : nets) { JsonObject o = a.add<JsonObject>(); o["s"] = n.ssid; o["r"] = n.rssi; o["l"] = n.lock; }
    String out; serializeJson(d, out); server.send(200, "application/json", out);
  });
  server.on("/api/calib", HTTP_POST, []() { wantCalib = true; server.send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/bat", HTTP_GET, []() { server.send(200, "text/plain", bat::csv()); });
  server.on("/api/restart", HTTP_POST, []() { server.send(200, "application/json", "{\"ok\":true}"); delay(300); ESP.restart(); });
  server.onNotFound([]() {   // portal de configuração: qualquer endereço abre o painel
    if (apMode) { server.sendHeader("Location", "http://" + ip + "/"); server.send(302, "text/plain", ""); }
    else server.send(404, "text/plain", "nao encontrado");
  });
  server.begin();
}

static void begin() {
  if (!connectWifi()) { WiFi.mode(WIFI_STA); delay(100); scanNow(); startAP(); }
  setupServer();
  xTaskCreatePinnedToCore(ntfyTask, "ntfy", 10240, nullptr, 1, nullptr, 0);
  xTaskCreatePinnedToCore(bgTask, "net", 12288, nullptr, 1, nullptr, 0);
  spot::begin();
}
// Configuração pelo cabo USB: uma linha  WIFI <rede><TAB><senha>  (ou WIFI <rede> para rede aberta)
static String serBuf;
static void serialLoop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c != '\n') { if (serBuf.length() < 200) serBuf += c; continue; }
    String l = serBuf; serBuf = "";
    if (l.startsWith("WIFI ")) {
      String r = l.substring(5); int t = r.indexOf('\t');
      S.ssid = t >= 0 ? r.substring(0, t) : r; S.pass = t >= 0 ? r.substring(t + 1) : "";
      saveSettings(); Serial.printf("[wifi] rede salva pelo USB: %s. Reiniciando...\n", S.ssid.c_str()); delay(300); ESP.restart();
    } else if (l.startsWith("BRINCA ")) { forcePlay = constrain(l.substring(7).toInt(), 0, 6); Serial.printf("[brinca] %d\n", forcePlay);
    } else if (l == "INFO") {
      Serial.printf("[info] ap=%d ip=%s rede=%s status=%d rssi=%d\n", apMode, ip.c_str(), S.ssid.c_str(), WiFi.status(), WiFi.RSSI());
    } else if (l == "AP") { S.ssid = ""; saveSettings(); Serial.println("[wifi] voltando ao modo configuracao"); delay(200); ESP.restart(); }
  }
}
static void loop() {
  serialLoop();
  static uint32_t lastLog = 0;
  if (apMode && millis() - lastLog > 10000) { lastLog = millis(); Serial.printf("[wifi] AP ativo canal %d, clientes %d\n", WiFi.channel(), WiFi.softAPgetStationNum()); }
  if (apMode) dns.processNextRequest();
  server.handleClient();
}

}  // namespace net
