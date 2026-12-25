#pragma once
#include "ESP8266WiFi.h"
#include <cassert>
#include "CertStoreBearSSL.h"
namespace BearSSL {
class WiFiClientSecureCtx:public WiFiClient {
 std::string response;size_t pos=0;bool trusted=false;unsigned tlsCost=0,iramCost=0,recv=4096;
protected:bool _connectSSL(const char* hostname){net.tlsCalls++;net.tlsTimeout=timeout;fakeMillis+=net.tlsDelay;net.lastReceive=recv;
#ifdef XCODEON_TEST_SPLIT_HEAP
 tlsCost=6504;iramCost=recv+922;assert(ESP.iram>=iramCost);ESP.iram-=iramCost;
#else
 tlsCost=recv+7426;
#endif
 ESP.heap-=tlsCost;return net.tlsOk&&trusted&&net.lastHost==hostname;}
public:
 WiFiClientSecureCtx(){++net.ctor;ESP.heap-=6200;}
 ~WiFiClientSecureCtx(){ESP.heap+=6200+tlsCost;ESP.iram+=iramCost;}
 int getLastSSLError(){return net.tlsError;}
 void setX509Time(time_t t){net.x509Time=t;}
 void setCertStore(CertStoreBase* c){br_x509_minimal_context ctx;if(c)c->installCertStore(&ctx);trusted=c&&ctx.find&&ctx.release;}
 void setBufferSizes(unsigned r,unsigned){recv=r;}
 size_t write(const uint8_t* p,size_t n){net.lastRequest.assign(reinterpret_cast<const char*>(p),n);
  if(!net.writeOk||net.replies.empty())return 0;response=net.replies.front();net.replies.pop_front();return n;}
 int available(){return response.size()-pos;}
 int read(){return pos<response.size()?uint8_t(response[pos++]):-1;}
 bool connected(){return active&&(pos<response.size()||net.stalled);}
 bool stop(unsigned){if(active){active=false;--net.alive;++net.stops;ESP.heap+=1500+net.extraTcpCost;}return true;}
};
}
