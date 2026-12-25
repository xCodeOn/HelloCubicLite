#pragma once
#include "ESP8266WiFi.h"
#include <functional>
#include <map>
#include <vector>
#include <utility>
#include <cstring>
#include <memory>
enum HTTPMethod {HTTP_ANY,HTTP_GET,HTTP_HEAD,HTTP_POST,HTTP_PUT,HTTP_PATCH,HTTP_DELETE,HTTP_OPTIONS};
struct FakeClient{IPAddress local{192,168,4,1},remote{192,168,4,2};bool live=false;int buffered=0;bool connected(){return live;}int available(){return buffered;}IPAddress localIP(){return local;}IPAddress remoteIP(){return remote;}};
using WiFiClient=FakeClient;
struct FakeServer {bool pending=false;bool hasClient(){return pending;}};
struct ESP8266WebServer {
 enum ClientFuture{CLIENT_MUST_STOP,CLIENT_REQUEST_CAN_CONTINUE};
 using Hook=std::function<ClientFuture(const String&,const String&,WiFiClient*,int)>;
 Hook hook;bool keepAliveState=true;
 struct RequestArgument {String key,value;};
 RequestArgument* _currentArgs=nullptr;int _currentArgCount=0,_currentArgsHavePlain=0;
 RequestArgument* _postArgs=nullptr;int _postArgsLen=0;
 std::unique_ptr<int> _currentUpload;
 RequestArgument keptHeaders[2];RequestArgument* _currentHeaders=keptHeaders;int _headerKeysCount=2;
 String _hostHeader,_currentUri;
 FakeServer server;
 FakeServer& getServer(){return server;}
 void retainRequest(){_currentArgs=new RequestArgument[1]{{"plain",String(2048,'p')}};_currentArgCount=1;_currentArgsHavePlain=1;_postArgs=new RequestArgument[1]{{"upload",String(1024,'x')}};_postArgsLen=1;_currentUpload=std::make_unique<int>(1);keptHeaders[0]={"Host","local"};keptHeaders[1]={"Authorization",String(128,'t')};_hostHeader="local";_currentUri="url";}
 bool storageReleased(){return !_currentArgs&&!_currentArgCount&&!_currentArgsHavePlain&&!_postArgs&&!_postArgsLen&&!_currentUpload&&keptHeaders[0].value.empty()&&keptHeaders[1].value.empty()&&keptHeaders[0].key=="Host"&&keptHeaders[1].key=="Authorization"&&_hostHeader.empty()&&_currentUri.empty();}
 template<typename H>void addHook(H h){hook=h;}
 void keepAlive(bool state){keepAliveState=state;}
 using Handler=std::function<void()>;
 HTTPMethod op=HTTP_GET;FakeClient socket;String currentUri;
 std::map<String,String> headers,responseHeaders;
 std::map<std::pair<String,HTTPMethod>,Handler> routes;Handler fallback;
 std::vector<String> collected;
 int status=0;String contentType,plain;const char* flashBody=nullptr;size_t declaredLength=0,actualBodyBytes=0;
 explicit ESP8266WebServer(uint16_t port=80){(void)port;}
 template<typename... Args>void collectHeaders(const Args&... args){collected={String(args)...};}
 void begin(){}void handleClient(){}
 HTTPMethod method(){return op;}FakeClient& client(){return socket;}const String& uri()const{return currentUri;}
 String header(const String&n)const{auto i=headers.find(n);return i==headers.end()?String():i->second;}bool hasHeader(const String&n)const{return !header(n).empty();}
 void on(const char* path,HTTPMethod m,Handler h){routes[{String(path),m}]=std::move(h);}void on(const char* path,Handler h){on(path,HTTP_ANY,std::move(h));}
 void onNotFound(Handler h){fallback=std::move(h);}
 void sendHeader(const char* k,const char* v){responseHeaders[k]=v;}
 void send(int c,const char* mime,const char* data){status=c;contentType=mime;plain=data;declaredLength=plain.size();actualBodyBytes=op==HTTP_HEAD?0:plain.size();}
 // Only explicit-length binary overload intentionally available. Any use of
 // String or NUL-terminated send_P fails compilation or pointer checks.
 void send_P(int c,const char* mime,const char* bytes,size_t size){status=c;contentType=mime;flashBody=bytes;declaredLength=size;actualBodyBytes=op==HTTP_HEAD?0:size;}
 #ifdef XCODEON_RECOVERY_HEADER_TEST
 void send_P(int c,const char* mime,const char* bytes){send_P(c,mime,bytes,strlen(bytes));}
 #endif
 void request(HTTPMethod m,const char* path,const std::map<String,String>& requestHeaders,const char* rawMethod=nullptr){
  op=m;headers=requestHeaders;currentUri=path;auto q=currentUri.find('?');if(q!=String::npos)currentUri.resize(q);
  status=0;plain.clear();responseHeaders.clear();flashBody=nullptr;declaredLength=actualBodyBytes=0;contentType.clear();keepAliveState=true;
  const char* methods[]={"UNKNOWN","GET","HEAD","POST","PUT","PATCH","DELETE","OPTIONS"};
  if(hook&&hook(String(rawMethod?rawMethod:methods[m]),currentUri,&socket,0)==CLIENT_MUST_STOP)return;
  auto it=routes.find({currentUri,m});if(it==routes.end())it=routes.find({currentUri,HTTP_ANY});if(it!=routes.end())it->second();else if(fallback)fallback();else send(404,"text/plain","missing");
 }
};
