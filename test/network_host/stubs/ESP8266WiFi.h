#pragma once
#include "Arduino.h"
#include <vector>
enum WiFiMode_t{WIFI_OFF,WIFI_STA,WIFI_AP,WIFI_AP_STA};
enum {WL_CONNECTED=3,WL_DISCONNECTED=6,WIFI_SCAN_RUNNING=-1,WIFI_SCAN_FAILED=-2};
struct IPAddress{uint8_t octets[4];IPAddress(uint8_t a=0,uint8_t b=0,uint8_t c=0,uint8_t d=0):octets{a,b,c,d}{}bool operator!=(const IPAddress& b)const{return memcmp(octets,b.octets,4)!=0;}};
struct FakeWiFi {
 WiFiMode_t currentMode=WIFI_OFF;int link=WL_DISCONNECTED;int scanStatus=WIFI_SCAN_FAILED;
 bool apFail=false;bool modeFail=false;unsigned begins=0,apStarts=0,modeWrites=0,disconnects=0,scans=0,scanDeletes=0;
 String ssid,lastPassword;
 void persistent(bool){}
 bool mode(WiFiMode_t m){++modeWrites;if(modeFail)return false;currentMode=m;if(m==WIFI_AP)link=WL_DISCONNECTED;return true;}
 WiFiMode_t getMode(){return currentMode;}
 bool softAP(const char*,const char*){++apStarts;return !apFail;}
 void setAutoReconnect(bool){}
 int begin(const char* s,const char* p){++begins;ssid=s;lastPassword=p;link=WL_DISCONNECTED;return link;}
 bool disconnect(bool,bool){++disconnects;link=WL_DISCONNECTED;return true;}
 int status(){return link;}
 IPAddress localIP(){return link==WL_CONNECTED?IPAddress(192,168,1,42):IPAddress();}
 IPAddress softAPIP(){return IPAddress(192,168,4,1);}
 String SSID(){return ssid;}
 int scanNetworks(bool,bool){++scans;if(currentMode==WIFI_AP)currentMode=WIFI_AP_STA;scanStatus=WIFI_SCAN_RUNNING;return scanStatus;}
 int scanComplete(){return scanStatus;}
 void scanDelete(){++scanDeletes;scanStatus=WIFI_SCAN_FAILED;}
 int32_t RSSI(uint8_t i){return -100+int32_t(i);}
 String SSID(uint8_t i){return String(std::string("net")+std::to_string(i));}
 uint8_t channel(uint8_t i){return i%11+1;}
 uint8_t encryptionType(uint8_t){return 4;}
};
extern FakeWiFi WiFi;
