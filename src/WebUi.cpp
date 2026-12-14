#include "WebUi.h"
#include "web_ui.h"
#include <ArduinoJson.h>
#include <LittleFS.h>

static const char* DB_FILE = "/tags.json";

static void loadDb(JsonDocument& doc) {
    File f = LittleFS.open(DB_FILE, "r");
    if (!f || deserializeJson(doc, f)) doc.to<JsonObject>();
    if (f) f.close();
}

static void saveDb(const JsonDocument& doc) {
    File f = LittleFS.open(DB_FILE, "w");
    if (f) { serializeJson(doc, f); f.close(); }
}

static void spoolToJson(const SpoolInfo& s, JsonObject o) {
    o["uid"] = s.tag_uid;
    o["filament_type"] = s.filament_type;
    o["color_hex"] = s.color_hex;
    o["vendor"] = s.vendor;
    o["spool_empty_g"] = s.spool_empty_g;
}

void WebUi::begin() {
    LittleFS.begin(true);
    _server.on("/", HTTP_GET, [this] { _server.send_P(200, "text/html; charset=utf-8", WEB_UI_HTML); });
    _server.on("/api/status", HTTP_GET, [this] { handleStatus(); });
    _server.on("/api/nfc/read", HTTP_POST, [this] { handleRead(); });
    _server.on("/api/nfc/write", HTTP_POST, [this] { handleWrite(); });
    _server.on("/api/parse", HTTP_POST, [this] { handleParse(); });
    _server.on("/api/tags", HTTP_ANY, [this] { handleTags(); });
    _server.on("/api/scale/tare", HTTP_POST, [this] { _scale.tare(); _server.send(200, "application/json", "{\"ok\":true}"); });
    _server.begin();
    Serial.println("[WEB] Server gestartet (Port 80)");
}

void WebUi::sendJson(const JsonDocument& doc, int code) {
    String out;
    serializeJson(doc, out);
    _server.send(code, "application/json", out);
}

bool WebUi::bodyJson(JsonDocument& doc) {
    return !deserializeJson(doc, _server.arg("plain"));
}

void WebUi::handleStatus() {
    JsonDocument doc;
    WeightData w = _scale.getWeightData();
    doc["gross_g"] = w.gross_g;
    doc["net_g"] = w.net_g;
    doc["stable"] = w.stable;
    doc["spool_present"] = w.spool_present;
    doc["nfc_available"] = _nfc.available();
    doc["tag_present"] = _nfc.tagDetected();
    if (_nfc.tagDetected()) spoolToJson(_spool, doc["spool"].to<JsonObject>());
    sendJson(doc);
}

void WebUi::handleRead() {
    JsonDocument doc;
    if (!_nfc.available()) { doc["error"] = "NFC-Modul nicht verfügbar"; return sendJson(doc, 503); }
    _nfc.update();
    if (!_nfc.tagDetected()) { doc["error"] = "Kein Tag erkannt"; return sendJson(doc, 404); }
    std::vector<uint8_t> data;
    std::array<bool, 16> ok;
    if (!_nfc.dump(data, ok)) { doc["error"] = "Tag nicht lesbar (Key unbekannt?)"; return sendJson(doc, 422); }
    SpoolInfo info;
    _parser.parseTag(_nfc.getUid(), data, info);
    _spool = info;
    spoolToJson(info, doc["spool"].to<JsonObject>());
    doc["known_format"] = (info.filament_type != "unknown");
    JsonArray s = doc["sectors_ok"].to<JsonArray>();
    for (bool b : ok) s.add(b);
    doc["hex"] = CrealityCfsParser::bytesToHex(data);
    sendJson(doc);
}

void WebUi::handleWrite() {
    JsonDocument in, doc;
    if (!bodyJson(in)) { doc["error"] = "Ungültiges JSON"; return sendJson(doc, 400); }
    if (!_nfc.available()) { doc["error"] = "NFC-Modul nicht verfügbar"; return sendJson(doc, 503); }
    _nfc.update();
    if (!_nfc.tagDetected()) { doc["error"] = "Kein Tag erkannt"; return sendJson(doc, 404); }

    SpoolInfo info;
    info.filament_type = in["filament_type"] | "PLA";
    info.color_hex = in["color_hex"] | "#FFFFFF";
    info.vendor = in["vendor"] | "Creality";
    info.spool_empty_g = in["spool_empty_g"] | DEFAULT_SPOOL_EMPTY_G;
    uint8_t buf[48];
    if (!CrealityCfsParser::encodeTag(info, buf)) { doc["error"] = "Farbe muss #RRGGBB sein"; return sendJson(doc, 400); }

    uint8_t sector = CrealityCfsParser::TAG_FIRST_BLOCK / 4;
    if (!_nfc.authSector(sector)) { doc["error"] = "Authentifizierung fehlgeschlagen"; return sendJson(doc, 422); }
    for (size_t i = 0; i < CrealityCfsParser::TAG_BLOCKS; i++) {
        if (!_nfc.writeBlock(CrealityCfsParser::TAG_FIRST_BLOCK + i, buf + i * 16)) {
            doc["error"] = String("Schreiben von Block ") + (CrealityCfsParser::TAG_FIRST_BLOCK + i) + " fehlgeschlagen";
            return sendJson(doc, 500);
        }
    }
    info.tag_uid = CrealityCfsParser::uidToHex(_nfc.getUid());
    info.valid = true;
    _spool = info;
    doc["ok"] = true;
    spoolToJson(info, doc["spool"].to<JsonObject>());
    sendJson(doc);
}

void WebUi::handleParse() {
    JsonDocument in, doc;
    if (!bodyJson(in)) { doc["error"] = "Ungültiges JSON"; return sendJson(doc, 400); }
    String hex = in["hex"] | "";
    std::vector<uint8_t> data;
    int hi = -1;
    for (char c : hex) {
        int v = isdigit(c) ? c - '0' : (isxdigit(c) ? (tolower(c) - 'a' + 10) : -1);
        if (v < 0) continue;
        if (hi < 0) hi = v; else { data.push_back(hi << 4 | v); hi = -1; }
    }
    SpoolInfo info;
    _parser.parseTag({}, data, info);
    doc["bytes"] = data.size();
    spoolToJson(info, doc["spool"].to<JsonObject>());
    sendJson(doc);
}

// GET: Liste, POST {uid,...}: speichern, DELETE ?uid=: löschen
void WebUi::handleTags() {
    JsonDocument db;
    loadDb(db);
    if (_server.method() == HTTP_POST) {
        JsonDocument in;
        String uid;
        if (!bodyJson(in) || !(uid = in["uid"] | "").length()) return sendJson(in, 400);
        db[uid] = in;
        saveDb(db);
    } else if (_server.method() == HTTP_DELETE) {
        db.remove(_server.arg("uid"));
        saveDb(db);
    }
    sendJson(db);
}
