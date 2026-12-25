#pragma once
#include <functional>
#include <map>
#include <string>
constexpr int HTTP_GET=0,HTTP_POST=1;
constexpr auto CONTENT_LENGTH_UNKNOWN=size_t(-1);
struct FakeClient{bool connected()const{return true;}};
struct FakeServer {std::map<int,std::function<void()>> handlers;String body;std::string response;int status=0;
 void on(const char*,int method,std::function<void()> cb){handlers.emplace(method,std::move(cb));}
 String arg(const char*){return body;}
 void send(int code,const char*,const String& payload){status=code;response=payload;}
 void sendContent_P(const char* body){response+=body;}
 void sendContent(const char* body,size_t n){response.append(body,n);}
 void chunkedResponseFinalize(){} void setContentLength(size_t){} void keepAlive(bool){} FakeClient client(){return {};}
 void request(int method,const char* payload=""){body=payload;status=0;response.clear();handlers.at(method)();}
};
class Webserver {public: FakeServer server; FakeServer& raw(){return server;}};
