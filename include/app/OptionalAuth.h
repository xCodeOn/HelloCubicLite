// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include <ESP8266WebServer.h>
class OptionalAuth {
public:
    static void begin();
    static bool enabled();
    static bool permits(ESP8266WebServer& srv);
    // If disabled, remove both stored fields. If enabled and token empty,
    // retain current secret only if protection is already enabled.
    static bool configureFromRequest(ESP8266WebServer& srv,bool enabled,const String& token){return permits(srv)&&configure(enabled,token);}
private:
    static bool configure(bool enabled,const String& token);
public:
    static bool resetProtection(){return configure(false,String());}
};
