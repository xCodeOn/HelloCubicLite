#pragma once
#include "Arduino.h"
class ESP8266WebServer {
public:
 String authorization;
 const String& header(const char*) const{return authorization;}
};
