#pragma once
#include <Arduino.h>
#include <array>
#include <deque>
#include <vector>
#include <cstdio>
struct IPAddress {std::array<uint8_t,4> b{};IPAddress()=default;IPAddress(uint8_t a,uint8_t c,uint8_t d,uint8_t e):b{a,c,d,e}{};uint8_t operator[](unsigned i)const{return b[i];}bool fromString(const char* x){unsigned a,c,d,e;char z;if(sscanf(x,"%u.%u.%u.%u%c",&a,&c,&d,&e,&z)!=4||a>255||c>255||d>255||e>255)return false;b={uint8_t(a),uint8_t(c),uint8_t(d),uint8_t(e)};return true;}};
enum WiFiMode_t {WIFI_OFF,WIFI_STA,WIFI_AP,WIFI_AP_STA};constexpr int WL_CONNECTED=3;
struct FakeWifi {WiFiMode_t mode=WIFI_STA;int connection=WL_CONNECTED;IPAddress ap{192,168,4,1},sta{192,168,1,55},sm{255,255,255,0};WiFiMode_t getMode()const{return mode;}int status()const{return connection;}IPAddress softAPIP()const{return ap;}IPAddress localIP()const{return sta;}IPAddress subnetMask()const{return sm;}};
inline FakeWifi WiFi;
struct FakeWire {bool connected=false,failConnect=false,failWrite=false;unsigned attempts=0,stops=0,timeout=0;int capacity=512;std::deque<uint8_t> in;std::vector<uint8_t> out;};inline FakeWire wire;
class WiFiClient {public: void setTimeout(unsigned n){wire.timeout=n;}int connect(IPAddress,unsigned){wire.attempts++;wire.connected=!wire.failConnect;return wire.connected;}explicit operator bool() const{return wire.connected;}bool stop(unsigned){wire.stops++;wire.connected=false;wire.in.clear();return true;}uint8_t connected(){return wire.connected;}int available(){return wire.in.size();}int read(){if(wire.in.empty())return -1;int b=wire.in.front();wire.in.pop_front();return b;}int availableForWrite(){return wire.capacity;}size_t write(const uint8_t* b,size_t n){if(wire.failWrite)return 0;wire.out.insert(wire.out.end(),b,b+n);return n;}};
struct FakeESP {uint32_t heap=30000;uint32_t getFreeHeap(){return heap;}uint32_t getMaxFreeBlockSize(){return heap;}uint32_t getChipId(){return 123;}};inline FakeESP ESP;
