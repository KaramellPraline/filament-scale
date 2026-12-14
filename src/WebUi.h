#pragma once

#include <ArduinoJson.h>
#include <WebServer.h>
#include "ScaleManager.h"
#include "Pn532Manager.h"
#include "CrealityCfsParser.h"

// Web-Oberfläche der Waage: Gewicht, Tag lesen/schreiben, Tag-Datenbank, Parser
class WebUi {
public:
    WebUi(ScaleManager& scale, Pn532Manager& nfc, CrealityCfsParser& parser, SpoolInfo& currentSpool)
        : _server(80), _scale(scale), _nfc(nfc), _parser(parser), _spool(currentSpool) {}
    void begin();
    void update() { _server.handleClient(); }

private:
    WebServer _server;
    ScaleManager& _scale;
    Pn532Manager& _nfc;
    CrealityCfsParser& _parser;
    SpoolInfo& _spool;

    void sendJson(const JsonDocument& doc, int code = 200);
    bool bodyJson(JsonDocument& doc);
    void handleStatus();
    void handleRead();
    void handleWrite();
    void handleParse();
    void handleTags();
};
