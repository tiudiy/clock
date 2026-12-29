// agenda.h — eventos, alarmes com nome e a central de avisos (fila, cartão na tela, histórico).
#pragma once
#include <ArduinoJson.h>
#include <vector>
#include <algorithm>
#include "state.h"
#include "audio.h"

namespace agenda {

struct Ev { String title; uint16_t min; uint8_t days; uint32_t date; uint8_t lead; bool alarm; bool cal; };   // days: bits dom..sáb; 0 = só na data
struct Notif { String src, title, msg, from; uint8_t prio; uint32_t at; bool read; };

static std::vector<Ev> events;     // salvos no relógio
static std::vector<Ev> cal;        // vindos do .ics (próximos 7 dias)
static std::vector<Notif> history; // últimos avisos
static std::vector<Notif> queue;
static SemaphoreHandle_t lock = nullptr;
static Notif cur; static bool showing = false; static float curT = 0, curLife = 9, repT = 0;
static int lastMin = -1;
static std::vector<String> fired;
static String alarmLabel;
static bool alarmOn = false; static float alarmT = 0, beepT = 0;

static uint32_t ymd(const struct tm& t) { return (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday; }

static void save() {
  JsonDocument d; JsonArray a = d.to<JsonArray>();
  for (auto& e : events) { JsonObject o = a.add<JsonObject>(); o["t"] = e.title; o["m"] = e.min; o["d"] = e.days; o["dt"] = e.date; o["l"] = e.lead; o["a"] = e.alarm; }
  String s; serializeJson(d, s);
  prefs.begin("relogio", false); prefs.putString("events", s); prefs.end();
}
static void fromJson(JsonArrayConst a) {
  events.clear();
  for (JsonObjectConst o : a) events.push_back({ o["t"] | String("Evento"), (uint16_t)(o["m"] | 540), (uint8_t)(o["d"] | 0), (uint32_t)(o["dt"] | 0), (uint8_t)(o["l"] | 10), (bool)(o["a"] | false), false });
}
static void load() {
  prefs.begin("relogio", true); String s = prefs.getString("events", ""); prefs.end();
  if (s.length()) { JsonDocument d; if (!deserializeJson(d, s)) fromJson(d.as<JsonArrayConst>()); }
  if (events.empty()) {   // exemplos para começar
    events.push_back({ "Daily da equipe", 9 * 60 + 30, 0b0111110, 0, 5, false, false });
    events.push_back({ "Beber agua", 10 * 60 + 30, 0x7F, 0, 0, false, false });
    events.push_back({ "Almoco", 12 * 60, 0b0111110, 0, 0, false, false });
  }
}

static void notify(const String& src, const String& title, const String& msg, uint8_t prio = 3, const String& from = "") {
  if (!lock) lock = xSemaphoreCreateMutex();
  xSemaphoreTake(lock, portMAX_DELAY);
  Notif n = { src, title, msg, from, prio, (uint32_t)time(nullptr), false };
  history.insert(history.begin(), n); if (history.size() > 20) history.pop_back();
  if (!simOn) queue.push_back(n);   // na simulação o aviso só entra no histórico
  xSemaphoreGive(lock);
}
static int unread() { if (simOn) return 0; int u = 0; for (auto& n : history) if (!n.read) u++; return u; }
static bool quiet() { if (!S.dnd || simOn) return false; int h = NOW.tm_hour; return S.dndFrom > S.dndTo ? (h >= S.dndFrom || h < S.dndTo) : (h >= S.dndFrom && h < S.dndTo); }
static int srcIndex(const String& s) { if (s == "email") return 1; if (s == "whatsapp") return 2; if (s == "agenda") return 3; if (s == "chat") return 4; if (s == "alarme") return 5; if (s == "teams") return 6; if (s == "spotify") return 7; return 0; }
static const uint32_t SRC_COL[] = { 0xb58cff, 0x4f8cff, 0x25d366, 0xffb020, 0xe8508a, 0xff5a5a, 0x7b83eb, 0x1ed760 };
static const char* SRC_NAME[] = { "Aviso", "E-mail", "WhatsApp", "Agenda", "Mensagem", "Alarme", "Teams", "Spotify" };
static const char* SRC_G[] = { "!", "@", "W", "A", "M", "!", "T", "S" };
static const int NSRC = 8;
// Descobre de onde veio o aviso: etiqueta (src/tags), nome ou pacote do app, ou o começo do título
static String guessSrc(String src, String app, const String& title) {
  src.toLowerCase(); app.toLowerCase();
  static const char* KNOWN[] = { "email", "whatsapp", "agenda", "chat", "alarme", "teams", "spotify" };
  for (auto k : KNOWN) if (src == k) return src;
  String t = title; t.toLowerCase(); String hay = app + " " + src + " " + t.substring(0, 24);
  if (hay.indexOf("whatsapp") >= 0) return "whatsapp";
  if (hay.indexOf("teams") >= 0) return "teams";
  if (hay.indexOf("spotify") >= 0) return "spotify";
  if (hay.indexOf("outlook") >= 0 || hay.indexOf("gmail") >= 0 || hay.indexOf("com.apple.mail") >= 0 || hay.indexOf("e-mail") >= 0) return "email";
  if (hay.indexOf("slack") >= 0 || hay.indexOf("telegram") >= 0 || hay.indexOf("discord") >= 0 || hay.indexOf("messages") >= 0) return "chat";
  if (hay.indexOf("calendar") >= 0 || hay.indexOf("agenda") >= 0) return "agenda";
  return "aviso";
}

static void dismiss() {
  if (!showing) return;
  for (auto& n : history) if (n.at == cur.at && n.title == cur.title) n.read = true;
  showing = false; audio::sfx("tap");
}
static void ring(const String& label) { if (simOn) { notify("alarme", label, "tocou durante a simulacao"); return; } if (gameFocus) { notify("alarme", label, "tocou durante o jogo"); return; } alarmOn = true; alarmT = 0; beepT = 0; alarmLabel = label; }
static void stopAlarm() { if (alarmOn) { alarmOn = false; audio::sfx("yay"); } }

// Ocorrências de hoje, ordenadas: (minuto, evento)
static std::vector<std::pair<int, Ev>> today() {
  std::vector<std::pair<int, Ev>> out; uint32_t dk = ymd(NOW);
  if (simOn) {   // agenda de exemplo: quem olha a amostra não vê os compromissos da pessoa
    static const struct { const char* t; uint16_t m; bool a, c; } EX[] = { { "Cafe da manha", 450, false, false }, { "Reuniao", 630, false, true }, { "Almoco", 720, false, false }, { "Buscar encomenda", 930, false, false }, { "Academia", 1080, true, false } };
    for (auto& e : EX) out.push_back({ e.m, Ev{ e.t, e.m, 0, dk, 10, e.a, e.c } });
    return out;
  }
  for (auto& e : events) if (e.days ? (e.days >> NOW.tm_wday) & 1 : e.date == dk) out.push_back({ e.min, e });
  for (auto& e : cal) if (e.date == dk) out.push_back({ e.min, e });
  std::sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.first < b.first; });
  return out;
}

// Chamado a cada quadro. onNew(src) é avisado quando um cartão novo aparece (para o operário).
template <typename F> void update(float dt, F onNew) {
  int mk = NOW.tm_hour * 60 + NOW.tm_min;
  if (timeOk && !simOn && mk != lastMin) {
    lastMin = mk; String dk = String(ymd(NOW));
    if (fired.size() > 200) fired.clear();
    for (auto& o : today()) {
      const Ev& e = o.second; String key = dk + "|" + e.title + "|" + String(e.min);
      if (e.lead && o.first - e.lead == mk && std::find(fired.begin(), fired.end(), key + "p") == fired.end()) {
        fired.push_back(key + "p"); notify("agenda", e.title, "em " + String(e.lead) + " min - " + pad2(e.min / 60) + ":" + pad2(e.min % 60));
      }
      if (o.first == mk && std::find(fired.begin(), fired.end(), key + "n") == fired.end()) {
        fired.push_back(key + "n");
        if (e.alarm) ring(e.title); else notify("agenda", e.title, "agora", 4);
      }
    }
  }
  if (alarmOn) { alarmT += dt; beepT -= dt; if (beepT <= 0) { beepT = 1.1f; audio::alarmBeep(min(1.0f, alarmT / 12)); } if (alarmT > 120) stopAlarm(); }
  if (!simOn && !gameFocus && !showing && !alarmOn && lock) {
    xSemaphoreTake(lock, portMAX_DELAY);
    if (!queue.empty()) { cur = queue.front(); queue.erase(queue.begin()); showing = true; curT = 0; curLife = cur.prio >= 5 ? 1e9 : cur.prio >= 4 ? 14 : 9; repT = 8; }
    xSemaphoreGive(lock);
    if (showing) { if (!quiet() || cur.prio >= 5) audio::sfx(cur.src == "email" || cur.src == "whatsapp" || cur.src == "agenda" || cur.src == "chat" ? cur.src.c_str() : cur.src == "teams" ? "teams" : cur.src == "spotify" ? "tap" : "aviso"); onNew(srcIndex(cur.src)); }
  }
  if (gameFocus) showing = false;
  if (showing) { curT += dt; if (cur.prio >= 5) { repT -= dt; if (repT <= 0) { repT = 8; audio::sfx("aviso"); } } if (curT > curLife) showing = false; }
}

static String fit(LGFX_Sprite& s, String t, int w) { t = ascii(t); while (t.length() > 1 && s.textWidth(t) > w) t.remove(t.length() - 1); return t; }

static void drawBanner(LGFX_Sprite& s) {
  if (!showing) return;
  int si = srcIndex(cur.src); uint16_t col = C(SRC_COL[si]);
  float kin = min(1.0f, curT / 0.35f), kout = curLife > 1e8 ? 0 : max(0.0f, (curT - curLife + 0.4f) / 0.4f);
  int y = SB + 4 - (int)(64 * (1 - kin)) - (int)(64 * kout), x = 8, w = 304, h = 50;
  s.fillRoundRect(x + 2, y + 3, w, h, 12, 0x0000);
  s.fillRoundRect(x, y, w, h, 12, P.card); s.fillRoundRect(x, y, 4, h, 2, col);
  if (cur.prio >= 5 && ((int)(curT * 3) & 1)) s.drawRoundRect(x, y, w, h, 12, col);
  s.fillCircle(x + 26, y + h / 2, 14, col);
  s.setFont(&fonts::FreeSansBold9pt7b); s.setTextDatum(middle_center); s.setTextColor(0xFFFF); s.drawString(SRC_G[si], x + 26, y + h / 2);
  struct tm t; time_t tt = cur.at; localtime_r(&tt, &t);
  txt(s, String(SRC_NAME[si]) + (cur.from.length() ? " - " + cur.from : ""), x + 48, y + 6, P.sub, 0, top_left, false);
  txt(s, pad2(t.tm_hour) + ":" + pad2(t.tm_min), x + w - 10, y + 6, P.sub, 0, top_right, false);
  s.setFont(&fonts::FreeSansBold9pt7b); txt(s, fit(s, cur.title, w - 60), x + 48, y + 17, P.txt, 1, top_left, false);
  s.setFont(&fonts::Font0); if (cur.msg.length()) txt(s, fit(s, cur.msg, w - 60), x + 48, y + 37, P.sub, 0, top_left, false);
  if (curLife < 1e8) s.fillRect(x + 12, y + h - 2, (int)((w - 24) * (1 - curT / curLife)), 1, col);
}

static void drawAlarm(LGFX_Sprite& s) {
  if (!alarmOn) return;
  float pulse = (sinf(alarmT * 6) + 1) / 2;
  s.fillRect(0, 0, 320, 240, mix565(0x0000, P.acc, pulse * 0.25f));
  txt(s, pad2(NOW.tm_hour) + ":" + pad2(NOW.tm_min), 160, 70, P.txt, 2, top_center);
  txt(s, alarmLabel.length() ? alarmLabel : String("Alarme"), 160, 120, P.acc, 1, top_center);
  txt(s, "toque na tela ou bata palma", 160, 160, P.sub, 0, top_center);
  s.fillRect(60, 190, 200, 6, P.dim); s.fillRect(60, 190, (int)(200 * min(1.0f, alarmT / 12)), 6, P.pri);
}

// Página AGENDA
static void page(LGFX_Sprite& s) {
  int Y = SB;
  auto list = today(); int nowM = NOW.tm_hour * 60 + NOW.tm_min;
  const std::pair<int, Ev>* nx = nullptr; for (auto& o : list) if (o.first > nowM) { nx = &o; break; }
  s.fillRoundRect(10, Y + 8, 300, 58, 12, P.card);
  txt(s, "PROXIMO", 22, Y + 14, P.pri, 0, top_left, false);
  if (nx) {
    int mins = nx->first - nowM; String left = mins >= 60 ? String(mins / 60) + "h " + pad2(mins % 60) : String(mins) + " min";
    s.setFont(&fonts::FreeSansBold9pt7b); txt(s, fit(s, nx->second.title, 180), 22, Y + 28, P.txt, 1, top_left, false);
    txt(s, pad2(nx->first / 60) + ":" + pad2(nx->first % 60) + (nx->second.alarm ? " - alarme" : ""), 22, Y + 50, P.sub, 0, top_left, false);
    txt(s, left, 298, Y + 30, P.acc, 1, top_right, false);
  } else txt(s, "nada mais hoje", 22, Y + 30, P.sub, 1, top_left, false);
  txt(s, "HOJE", 14, Y + 76, P.sub, 0, top_left, false);
  int i = 0;
  for (auto& o : list) {
    if (i >= 6) break; int y = Y + 90 + i * 16; bool past = o.first <= nowM;
    uint16_t c = past ? P.dim : o.second.alarm ? C(0xff5a5a) : o.second.cal ? C(0x4f8cff) : C(0xffb020);
    s.fillCircle(18, y + 4, 3, c);
    txt(s, pad2(o.first / 60) + ":" + pad2(o.first % 60), 28, y, past ? P.dim : P.txt, 0, top_left, false);
    s.setFont(&fonts::Font0); txt(s, fit(s, o.second.title, 110), 64, y, past ? P.dim : P.txt, 0, top_left, false);
    i++;
  }
  if (list.empty()) txt(s, "sem eventos", 18, Y + 92, P.sub, 0, top_left, false);
  txt(s, "AVISOS", 194, Y + 76, P.sub, 0, top_left, false);
  for (int k = 0; k < (int)history.size() && k < 5; k++) {
    auto& n = history[k]; int y = Y + 88 + k * 22, si = srcIndex(n.src);
    s.fillRoundRect(190, y, 120, 19, 6, n.read ? mix565(P.card, P.bgTop, 0.5f) : P.card);
    s.fillCircle(200, y + 9, 5, C(SRC_COL[si]));
    s.setFont(&fonts::Font0); txt(s, fit(s, n.title, 92), 210, y + 6, n.read ? P.sub : P.txt, 0, top_left, false);
  }
  if (history.empty()) txt(s, "nenhum aviso", 194, Y + 92, P.sub, 0, top_left, false);
}

// ─── Calendário iCal (.ics) ───────────────────────────────────────────────
// Lê linha a linha (o arquivo do Google pode ser grande) e guarda só os próximos 7 dias.
struct IcsState { String title, start, rrule, last; bool inEv = false; };
static time_t parseDT(const String& v, bool& utc) {
  struct tm t = {}; utc = v.endsWith("Z");
  t.tm_year = v.substring(0, 4).toInt() - 1900; t.tm_mon = v.substring(4, 6).toInt() - 1; t.tm_mday = v.substring(6, 8).toInt();
  t.tm_hour = v.length() >= 13 ? v.substring(9, 11).toInt() : 9; t.tm_min = v.length() >= 13 ? v.substring(11, 13).toInt() : 0; t.tm_isdst = -1;
  return mktime(&t);   // como hora local; corrigido abaixo se for UTC
}
static void icsEvent(IcsState& st, std::vector<Ev>& out) {
  if (!st.title.length() || !st.start.length()) return;
  int c = st.start.lastIndexOf(':'); String v = st.start.substring(c + 1);
  bool utc; time_t t = parseDT(v, utc);
  if (utc) { struct tm g; time_t nowt = time(nullptr); gmtime_r(&nowt, &g); g.tm_isdst = -1; time_t off = nowt - mktime(&g); t += off; }
  time_t day0; { struct tm d = NOW; d.tm_hour = 0; d.tm_min = 0; d.tm_sec = 0; day0 = mktime(&d); }
  auto push = [&](time_t when) { if (when >= day0 && when < day0 + 7 * 86400 && out.size() < 60) { struct tm lt; localtime_r(&when, &lt); out.push_back({ st.title, (uint16_t)(lt.tm_hour * 60 + lt.tm_min), 0, ymd(lt), 10, false, true }); } };
  if (!st.rrule.length()) { push(t); return; }
  bool weekly = st.rrule.indexOf("FREQ=WEEKLY") >= 0, daily = st.rrule.indexOf("FREQ=DAILY") >= 0;
  if (!weekly && !daily) return;
  int until = st.rrule.indexOf("UNTIL="); time_t untilT = 0; if (until >= 0) { bool u; untilT = parseDT(st.rrule.substring(until + 6, until + 22), u); }
  static const char* BD[] = { "SU", "MO", "TU", "WE", "TH", "FR", "SA" };
  struct tm st0; localtime_r(&t, &st0);
  for (int k = 0; k < 7; k++) {
    time_t d = day0 + k * 86400; if (d + 86400 < t) continue; if (untilT && d > untilT) continue;
    struct tm dt; localtime_r(&d, &dt);
    if (weekly) { int bi = st.rrule.indexOf("BYDAY="); bool okd = bi >= 0 ? st.rrule.indexOf(BD[dt.tm_wday], bi) >= 0 : dt.tm_wday == st0.tm_wday; if (!okd) continue; }
    dt.tm_hour = st0.tm_hour; dt.tm_min = st0.tm_min; dt.tm_sec = 0; dt.tm_isdst = -1; push(mktime(&dt));
  }
}
static void icsLine(IcsState& st, String line, std::vector<Ev>& out) {
  line.trim();
  if (line == "BEGIN:VEVENT") { st = IcsState(); st.inEv = true; return; }
  if (line == "END:VEVENT") { icsEvent(st, out); st.inEv = false; return; }
  if (!st.inEv) return;
  if (line.startsWith("SUMMARY")) { st.title = line.substring(line.indexOf(':') + 1); st.title.replace("\\,", ","); }
  else if (line.startsWith("DTSTART")) st.start = line;
  else if (line.startsWith("RRULE:")) st.rrule = line.substring(6);
}

}  // namespace agenda
