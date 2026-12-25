#pragma once
#include "ESP8266WiFi.h"
#include <map>
enum HTTPMethod {HTTP_GET,HTTP_HEAD,HTTP_POST,HTTP_PUT,HTTP_PATCH,HTTP_DELETE,HTTP_OPTIONS};
class FakeSocket {public:IPAddress local{192,168,1,55},remote{192,168,1,44};IPAddress localIP(){return local;}IPAddress remoteIP(){return remote;}};
class ESP8266WebServer {public:HTTPMethod method(){return HTTP_POST;}FakeSocket socket;FakeSocket& client(){return socket;}std::map<std::string,String> headers;bool hasHeader(const char* k){return headers.count(k);}String header(const char* k){return headers[k];}};
