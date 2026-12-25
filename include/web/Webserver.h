// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * GeekMagic Open Firmware
 * Copyright (C) 2026 Times-Z
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <LittleFS.h>
#include <functional>

/**
 * @brief HTTP status code 200
 */
static int constexpr HTTP_CODE_OK = 200;

/**
 * @brief HTTP status code 400
 */
static int constexpr HTTP_CODE_BAD_REQUEST = 400;

/**
 * @brief HTTP status code 404
 */
static int constexpr HTTP_CODE_NOT_FOUND = 404;

/**
 * @brief HTTP status code 401
 */
static int constexpr HTTP_CODE_UNAUTHORIZED = 401;

/**
 * @brief HTTP status code 500
 */
static int constexpr HTTP_CODE_INTERNAL_ERROR = 500;

// ESP8266WebServer 3.1.2 keeps POST/query strings and an aborted multipart
// array until the next request. The API callbacks are synchronous: after
// handleClient returns no parser/upload handler uses these transient fields.
// This reduces TLS/HTTP peak overlap without modifying the shared SDK.
class ReclaimingWebServer : public ESP8266WebServer {
public:
    using ESP8266WebServer::ESP8266WebServer;
    void releaseRequestStorage(){
        delete[] _currentArgs;_currentArgs=nullptr;_currentArgCount=0;_currentArgsHavePlain=0;
        delete[] _postArgs;_postArgs=nullptr;_postArgsLen=0;
        _currentUpload.reset();
        for(int i=0;i<_headerKeysCount;++i)_currentHeaders[i].value=String{};
        _hostHeader=String{};_currentUri=String{};
    }
    bool networkBusy(){return client().connected()||client().available()>0||getServer().hasClient();}
};

class Webserver {
   public:
    explicit Webserver(uint16_t port = 80);
    static auto beginFS(bool formatIfFailed = false) -> bool;
    void begin();
    void handleClient();
    bool networkBusy(){return _server.networkBusy();}
    bool recentRequest(uint32_t withinMs) const{return _requestSeen&&(millis()-_lastRequest)<withinMs;}
    void on(const String& uri, HTTPMethod method, std::function<void()> handler);
    void on(const String& uri, std::function<void()> handler);
    void serveStaticC(const char* uriC, const char* pathC, const char* contentTypeC = nullptr,
                      int cacheSeconds = 86400);
    void registerStaticDir(const String& fsDir, const String& uriPrefix, const String& contentType);
    void registerGenericStaticFallback(const String& fsBasePath = "/web", bool excludeRoot = true);
    void onNotFound(std::function<void()> handler);
    ESP8266WebServer& raw();

   private:
    ReclaimingWebServer _server;
    bool _requestSeen=false,_requestStarted=false;
    uint32_t _lastRequest=0;

};

#endif  // WEB_SERVER_H
