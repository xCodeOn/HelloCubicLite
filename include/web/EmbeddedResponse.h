// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "web/EncodingPolicy.h"
#include "EmbeddedWebAssets.h"

namespace EmbeddedWeb {
// This helper is shared by the device Webserver and host response tests. The
// caller first enforces LocalAccess and GET/HEAD. It never consults LittleFS.
template<typename Server>
void respond(Server& server,const Asset* asset){
    server.sendHeader(F("Cache-Control"),F("no-store, no-cache, must-revalidate"));
    server.sendHeader(F("Vary"),F("Accept-Encoding"));
    server.sendHeader(F("X-Content-Type-Options"),F("nosniff"));
    server.sendHeader(F("X-Frame-Options"),F("DENY"));
    server.sendHeader(F("Referrer-Policy"),F("same-origin"));
    if(!asset){server.send(404,"text/plain; charset=utf-8",F("Ресурс не найден"));return;}
    const auto encoding=server.header("Accept-Encoding");
    if(!acceptsGzip(encoding.c_str())){
        server.send(406,"text/plain; charset=utf-8",F("Для веб-панели xCodeOn нужен браузер с поддержкой gzip. Откройте страницу в Safari, Chrome или Firefox."));
        return;
    }
    server.sendHeader(F("Content-Encoding"),F("gzip"));
    // ESP8266WebServer send_P explicit-length overload uses StreamConstPtr and
    // chunked memcpy_P of flash data. No strlen_P, String or decompressed RAM copy.
    // For HEAD its sendContent implementation emits only the HTTP headers.
    server.send_P(200,asset->mime,reinterpret_cast<const char*>(asset->bytes),asset->length);
}
}
