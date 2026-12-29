#pragma once
#include "Arduino.h"
struct ConfigManager{
 String ssid="old",password="oldpass",ntp="pool.ntp.org";bool saveOk=true;unsigned saves=0;
 const char* getSSID()const{return ssid.c_str();}
 const char* getPassword()const{return password.c_str();}
 const char* getNtpServer()const{return ntp.c_str();}
 bool saveWiFi(const char* s,const char* p){++saves;if(!saveOk)return false;ssid=s;password=p;return true;}
};
