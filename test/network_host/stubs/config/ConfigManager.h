#pragma once
#include "Arduino.h"
struct ConfigManager{
 String ssid="old",password="oldpass",ntp="pool.ntp.org";bool saveOk=true;unsigned saves=0;
 const char* getSSID()const{return ssid.c_str();}
 const char* getPassword()const{return password.c_str();}
 const char* getNtpServer()const{return ntp.c_str();}
 void setWiFi(const char* s,const char* p){ssid=s;password=p;}
 bool save(){++saves;return saveOk;}
};
