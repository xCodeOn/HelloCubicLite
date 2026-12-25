// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "app/LocalAccessPolicy.h"

namespace LocalAccess {
inline uint32_t networkOrder(const IPAddress& a){return (uint32_t(a[0])<<24)|(uint32_t(a[1])<<16)|(uint32_t(a[2])<<8)|uint32_t(a[3]);}
inline Decision decision(ESP8266WebServer& srv){
    const auto method=srv.method();
    const bool read=method==HTTP_GET||method==HTTP_HEAD;
    const bool mutation=method==HTTP_POST||method==HTTP_PUT||method==HTTP_PATCH||method==HTTP_DELETE;
    if(!read&&!mutation)return Decision::method;
    auto& client=srv.client();
    const uint32_t ip=networkOrder(client.localIP()),peer=networkOrder(client.remoteIP());
    const auto mode=WiFi.getMode();
    uint32_t mask=0;
    if((mode==WIFI_AP||mode==WIFI_AP_STA)&&ip==networkOrder(WiFi.softAPIP()))mask=0xffffff00u;
    else if((mode==WIFI_STA||mode==WIFI_AP_STA)&&WiFi.status()==WL_CONNECTED&&ip==networkOrder(WiFi.localIP()))mask=networkOrder(WiFi.subnetMask());
    else return Decision::subnet;
    // ESP8266WebServer may retain hostHeader() when a malformed following request has no Host.
    // Use the explicitly collected per-request Host field (cleared by framework parser).
    if(!srv.hasHeader("Host"))return Decision::host;
    const String host=srv.header("Host"),origin=srv.header("Origin"),site=srv.header("Sec-Fetch-Site"),local=srv.header("X-XCodeOn");
    return requestDecision(ip,peer,mask,host.c_str(),srv.hasHeader("Origin")?origin.c_str():nullptr,srv.hasHeader("Sec-Fetch-Site")?site.c_str():nullptr,read,mutation,srv.hasHeader("X-XCodeOn")?local.c_str():nullptr);
}
inline bool allowed(ESP8266WebServer& srv){return decision(srv)==Decision::allowed;}
}
