#pragma once
#include <cstdint>
#include <array>
#include <string>
using String=std::string;
struct IPAddress {std::array<uint8_t,4> b{};IPAddress()=default;IPAddress(uint8_t a,uint8_t c,uint8_t d,uint8_t e):b{a,c,d,e}{};uint8_t operator[](unsigned i)const{return b[i];}};
enum WiFiMode_t {WIFI_OFF,WIFI_STA,WIFI_AP,WIFI_AP_STA};
constexpr int WL_CONNECTED=3;
struct FakeWifi {
 WiFiMode_t mode=WIFI_AP;int connection=WL_CONNECTED;
 IPAddress ap{192,168,4,1},sta{10,1,4,33},sm{255,255,254,0};
 WiFiMode_t getMode()const{return mode;}int status()const{return connection;}
 IPAddress softAPIP()const{return ap;}IPAddress localIP()const{return sta;}IPAddress subnetMask()const{return sm;}
};inline FakeWifi WiFi;
