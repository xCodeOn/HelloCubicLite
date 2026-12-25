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

#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <LittleFS.h>
#include <functional>
#include <Logger.h>
#include <cstring>
#include <cstdlib>

#include "web/Webserver.h"
#include "app/LocalAccess.h"
#include "web/EmbeddedResponse.h"

static constexpr size_t URI_BUF_SIZE = 192;
Webserver::Webserver(uint16_t port) : _server(port) {}

/**
 * @brief Initializes the LittleFS filesystem
 * @param formatIfFailed Whether to format the filesystem if mounting fails
 *
 * @return true if filesystem is mounted false otherwise
 */
auto Webserver::beginFS(bool formatIfFailed) -> bool {
    if (LittleFS.begin()) {
        return true;
    };

    if (formatIfFailed) {
        return LittleFS.begin();
    };

    return false;
}

// NOLINTBEGIN(readability-convert-member-functions-to-static)
/**
 * @brief Starts the webserver
 *
 * @return void
 */
void Webserver::begin() {
    Logger::info("Starting webserver", "Webserver");
    _server.collectHeaders("Host","Origin","Sec-Fetch-Site","X-XCodeOn","Accept-Encoding");
    _server.addHook([this](const String& method,const String& url,WiFiClient*,auto){
        _requestSeen=true;_requestStarted=true;_lastRequest=millis();
        // SDK parses unknown HTTP methods as GET; reject rather than route them
        // through a read endpoint. This hook does not read or modify headers.
        if(url.length()>=URI_BUF_SIZE||(!method.equals(F("GET"))&&!method.equals(F("HEAD"))&&!method.equals(F("POST"))&&
           !method.equals(F("PUT"))&&!method.equals(F("PATCH"))&&!method.equals(F("DELETE"))&&!method.equals(F("OPTIONS"))))
            return ESP8266WebServer::CLIENT_MUST_STOP;
        return ESP8266WebServer::CLIENT_REQUEST_CAN_CONTINUE;
    });
    _server.begin();
}
// NOLINTEND(readability-convert-member-functions-to-static)

/**
 * @brief Handles incoming client requests
 *
 * @return void
 */
void Webserver::handleClient() {
    _server.handleClient();
    // All callbacks including a multipart abort/finish have returned. Keeping
    // the request bytes alive could otherwise starve the next HTTPS request.
    _server.releaseRequestStorage();
    if(_requestStarted){_requestStarted=false;_lastRequest=millis();}
}

/**
 * @brief Register a handler for a route
 * @param uri The URI path to handle
 * @param method The HTTP method to handle
 * @param handler The function to call when the route is accessed
 *
 * @return void
 */
void Webserver::on(const String& uri, HTTPMethod method, std::function<void()> handler) {
    _server.on(uri.c_str(), method, [handler]() { handler(); });
}

/**
 * @brief Register a generic handler (all methods)
 * @param uri The URI path to handle
 * @param handler The function to call when the route is accessed
 *
 * @return void
 */
void Webserver::on(const String& uri, std::function<void()> handler) {
    _server.on(uri.c_str(), [handler]() { handler(); });
}

/**
 * @brief Serve a route from the immutable firmware web assets
 * @param uriC The URL path
 * @param pathC Legacy /web asset path, matched to a generated allowlist
 * @param contentTypeC Retained for source compatibility; generated MIME type is authoritative
 * @param cacheSeconds Retained for source compatibility; UI always uses no-store
 *
 * @return void
 */
void Webserver::serveStaticC(const char* uriC,const char* pathC,const char* contentTypeC,int cacheSeconds){
    // Preserve the internal registration interface, but all normal web assets
    // come from the firmware of this exact version. LittleFS remains user data.
    (void)contentTypeC;(void)cacheSeconds;
    const String path=pathC&&strncmp(pathC,"/web/",5)==0?String(pathC+4):String();
    const auto serve=[this,path](){
        _server.keepAlive(false);
        if(!LocalAccess::allowed(_server)){_server.send(403,"text/plain; charset=utf-8",F("Локальный доступ"));return;}
        EmbeddedWeb::respond(_server,EmbeddedWeb::find(path.c_str()));
    };
    _server.on(uriC,HTTP_GET,serve);
    _server.on(uriC,HTTP_HEAD,serve);
}

// Deprecated internal helper: only the root-mapped packaged web assets are
// supported. Never expose a raw directory from mutable LittleFS.
void Webserver::registerStaticDir(const String& fsDir,const String& uriPrefix,const String& contentType){
    (void)contentType;
    if(fsDir=="/web"&&(uriPrefix.isEmpty()||uriPrefix=="/"))registerGenericStaticFallback(fsDir,false);
    else Logger::warn("Non-embedded static directory rejected","Webserver");
}

void Webserver::registerGenericStaticFallback(const String& fsBasePath,bool excludeRoot){
    const bool webRoot=fsBasePath=="/web"||fsBasePath=="/web/";
    _server.onNotFound([this,webRoot,excludeRoot](){
        _server.keepAlive(false);
        if(!LocalAccess::allowed(_server)){_server.send(403,"text/plain; charset=utf-8",F("Локальный доступ"));return;}
        const auto method=_server.method();
        if(!webRoot||(method!=HTTP_GET&&method!=HTTP_HEAD)){
            _server.send(HTTP_CODE_NOT_FOUND,"text/plain; charset=utf-8",F("Ресурс не найден"));return;
        }
        const String& uri=_server.uri();
        // Exact allowlisted asset names only. Unknown API, traversal and user files
        // cannot be served through this route, regardless of filesystem contents.
        if((excludeRoot&&uri=="/")||uri.startsWith("/api/")||uri.indexOf("..")>=0||
           uri.indexOf('\\')>=0||uri.indexOf('%')>=0||uri.length()>=URI_BUF_SIZE){
            _server.send(HTTP_CODE_NOT_FOUND,"text/plain; charset=utf-8",F("Ресурс не найден"));return;
        }
        const EmbeddedWeb::Asset* const asset=EmbeddedWeb::find(uri=="/"?"/index.html":uri.c_str());
        EmbeddedWeb::respond(_server,asset);
    });
}

/**
 * @brief Simple notFound handler registration
 * @param handler The function to call when a route is not found
 *
 * @return void
 */
void Webserver::onNotFound(std::function<void()> handler) {
    _server.onNotFound([handler]() { handler(); });
}

/**
 * @brief Expose underlying server where advanced config is needed
 *
 * @return reference to the underlying ESP8266WebServer
 */
auto Webserver::raw() -> ESP8266WebServer& { return _server; }
