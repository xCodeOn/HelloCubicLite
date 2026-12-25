#pragma once
#include "Arduino.h"
#include <vector>
#include <deque>
#include <ctime>
struct IPAddress {};
constexpr int WL_CONNECTED=3;
struct FakeWeatherNetwork {
 bool dnsOk=true,tcpOk=true,tlsOk=true,stalled=false,writeOk=true;int tlsError=0;uint32_t tlsDelay=0;time_t x509Time=0;int connection=WL_CONNECTED;
 unsigned dnsCalls=0,tcpCalls=0,tlsCalls=0,stops=0,alive=0,dnsTimeout=0,tcpTimeout=0,tlsTimeout=0,ctor=0,extraTcpCost=0,lastReceive=0;
 std::deque<std::string> replies;std::string lastHost,lastRequest;
};inline FakeWeatherNetwork net;
struct FakeWifi {int status(){return net.connection;}int hostByName(const char* host,IPAddress&,unsigned timeout){net.dnsCalls++;net.dnsTimeout=timeout;net.lastHost=host;return net.dnsOk;}};inline FakeWifi WiFi;
struct FakeESP{uint32_t heap=30000,largest=30000,stack=4000,iram=19000,iramLargest=18000;uint32_t getFreeContStack(){return stack;}uint32_t getFreeHeap(){return heap;}uint32_t getMaxFreeBlockSize(){return largest;}};inline FakeESP ESP;
class WiFiClient {
protected:unsigned timeout=0;bool active=false;
public: void setTimeout(unsigned n){timeout=n;}
 bool connect(IPAddress,unsigned){net.tcpCalls++;net.tcpTimeout=timeout;active=net.tcpOk;if(active){++net.alive;ESP.heap-=1500+net.extraTcpCost;}return active;}
};
