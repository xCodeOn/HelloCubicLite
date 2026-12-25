#pragma once
#include "ESP8266WiFi.h"
#include <map>
enum HTTPMethod {HTTP_ANY,HTTP_GET,HTTP_HEAD,HTTP_POST,HTTP_PUT,HTTP_PATCH,HTTP_DELETE,HTTP_OPTIONS};
struct FakeClient{IPAddress local{192,168,4,1},remote{192,168,4,2};IPAddress localIP(){return local;}IPAddress remoteIP(){return remote;}};
struct ESP8266WebServer{HTTPMethod op=HTTP_GET;FakeClient socket;std::map<String,String> headers;String hostHeaderStale="192.168.4.1";
 HTTPMethod method(){return op;}FakeClient& client(){return socket;}String header(const String&n){auto i=headers.find(n);return i==headers.end()?"":i->second;}bool hasHeader(const String&n){return !header(n).empty();}String hostHeader()const{return hostHeaderStale;}};
