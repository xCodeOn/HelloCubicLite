// SPDX-License-Identifier: GPL-3.0-or-later
#include "Arduino.h"
#include "web/Webserver.h"
#include "web/EmbeddedResponse.h"
#ifdef XCODEON_RECOVERY_HEADER_TEST
#include "app/RecoveryPage.h"
#endif
#include <iostream>
#include <fstream>
#include <filesystem>
#include <algorithm>
using namespace EmbeddedWeb;
int passed=0,failed=0;
void expect(const char*l,bool ok){std::cout<<(ok?"PASS ":"FAIL ")<<l<<'\n';(ok?passed:failed)++;}
int main(int argc,char**argv){
 expect("Chrome gzip negotiation",acceptsGzip("gzip, deflate, br, zstd"));
 expect("Safari gzip negotiation",acceptsGzip("gzip, deflate, br"));
 expect("case-insensitive coding and q",acceptsGzip("GZip;Q=0.1, br"));
 expect("weighted positive gzip",acceptsGzip("br;q=1,gzip;q=0.123"));
 expect("whitespace around q accepted",acceptsGzip(" gzip ; q = 1.000 "));
 expect("permitted wildcard",acceptsGzip("br, *;q=0.5"));
 expect("explicit gzip positive overrides wildcard zero",acceptsGzip("*;q=0,gzip;q=1"));
 expect("legacy x-gzip alias",acceptsGzip("x-gzip"));
 expect("explicit gzip zero overrides wildcard positive",!acceptsGzip("*;q=1,gzip;q=0"));
 expect("duplicate conflicting gzip conservatively denied",!acceptsGzip("gzip;q=0,gzip;q=1"));
 expect("no partial token match",!acceptsGzip("notgzip, gzip2, br"));
 expect("identity-only rejected",!acceptsGzip("identity, br"));
 expect("malformed q-value rejected",!acceptsGzip("gzip;q=2")&&!acceptsGzip("gzip;q=1.1")&&!acceptsGzip("gzip;q=.5")&&!acceptsGzip("gzip;q=0.0000"));
 expect("bad parameter rejected",!acceptsGzip("gzip;xyz=1")&&!acceptsGzip("gzip;q=0;foo=1"));
 expect("empty/absent header understandable decline",!acceptsGzip("")&&!acceptsGzip(nullptr));
 expect("zero variants all decline",!acceptsGzip("gzip;q=0.000")&&!acceptsGzip("gzip;q=0."));
 expect("RFC decimal point allowed",acceptsGzip("gzip;q=1."));
 Webserver w;w.begin();w.serveStaticC("/","/web/index.html","text/html");w.registerGenericStaticFallback("/web",true);auto& s=w.raw();
 const std::map<String,String> local{{"Host","192.168.4.1"},{"Sec-Fetch-Site","same-origin"},{"Accept-Encoding","gzip, deflate, br"}};
 expect("actual Webserver collects Accept-Encoding",std::find(s.collected.begin(),s.collected.end(),String("Accept-Encoding"))!=s.collected.end());
 ESP8266WebServer sameTU; sameTU.headers=local;EmbeddedWeb::respond(sameTU,&assets[0]);
 expect("explicit-length binary response passes source pointer unchanged",sameTU.flashBody==reinterpret_cast<const char*>(assets[0].bytes)&&sameTU.declaredLength==assets[0].length);
 bool binary=true,headers=true,head=true,noCORS=true;
 for(const auto& a:assets){
   s.request(HTTP_GET,a.path,local);
   binary&=s.status==200&&s.flashBody&&s.declaredLength==a.length&&memcmp(s.flashBody,a.bytes,a.length)==0&&s.actualBodyBytes==a.length;
   headers&=s.contentType==a.mime&&s.responseHeaders["Content-Encoding"]=="gzip"&&s.responseHeaders["Vary"]=="Accept-Encoding"&&s.responseHeaders["Cache-Control"].find("no-store")!=String::npos&&s.responseHeaders["X-Frame-Options"]=="DENY"&&s.responseHeaders["Referrer-Policy"]=="same-origin";
   noCORS&=s.responseHeaders.find("Access-Control-Allow-Origin")==s.responseHeaders.end();
   if(argc>1&&s.status==200){auto path=std::filesystem::path(argv[1])/std::string(a.path+1);path+=".gz";std::filesystem::create_directories(path.parent_path());std::ofstream f(path,std::ios::binary);f.write(s.flashBody,s.actualBodyBytes);}
   s.request(HTTP_HEAD,a.path,local);head&=s.status==200&&s.declaredLength==a.length&&s.actualBodyBytes==0&&s.responseHeaders["Content-Encoding"]=="gzip";
 }
 expect("all actual registered assets match exact original bytes and binary length",binary);
 expect("all asset MIME/encoding/vary/no-store/deny/same-origin headers",headers);
 expect("all asset HEAD exact declared compressed length and no payload",head);
 expect("no wildcard/other CORS grant on assets",noCORS);
 s.request(HTTP_GET,"/",local);const auto* index=find("/index.html");expect("root alias returns embedded index",index&&s.status==200&&s.flashBody&&s.declaredLength==index->length&&memcmp(s.flashBody,index->bytes,index->length)==0);
 if(argc>1){std::ofstream f(std::filesystem::path(argv[1])/"root-response-headers.txt");for(auto& x:s.responseHeaders)f<<x.first<<": "<<x.second<<'\n';}
#ifdef XCODEON_RECOVERY_HEADER_TEST
 ESP8266WebServer rescueServer;rescueServer.headers=local;SafeOta::serveRecovery(rescueServer);
 expect("actual flash recovery response same-origin, no CORS",rescueServer.status==200&&rescueServer.responseHeaders["Referrer-Policy"]=="same-origin"&&rescueServer.responseHeaders.find("Access-Control-Allow-Origin")==rescueServer.responseHeaders.end()&&rescueServer.responseHeaders["Content-Security-Policy"].find("connect-src 'self'")!=String::npos);
 if(argc>1){std::ofstream f(std::filesystem::path(argv[1])/"rescue-response-headers.txt");for(auto& x:rescueServer.responseHeaders)f<<x.first<<": "<<x.second<<'\n';}
#endif
 s.request(HTTP_HEAD,"/",local);expect("root HEAD no body",s.status==200&&s.actualBodyBytes==0&&s.declaredLength==index->length);
 const auto* wasm=find("/js/clockface-preview.wasm");s.request(HTTP_GET,"/js/clockface-preview.wasm?v=1.1.1",local);
 expect("WASM binary route has application/wasm MIME and gzip exact flash payload",wasm&&s.status==200&&s.contentType=="application/wasm"&&s.responseHeaders["Content-Encoding"]=="gzip"&&s.flashBody&&s.declaredLength==wasm->length&&memcmp(s.flashBody,wasm->bytes,wasm->length)==0);
 s.request(HTTP_GET,"/js/app.js?v=1.1.1",local);expect("cache-busted app route same immutable bytes",s.status==200&&s.flashBody&&s.declaredLength==find("/js/app.js")->length&&memcmp(s.flashBody,find("/js/app.js")->bytes,s.declaredLength)==0);
 auto h=local;h["Accept-Encoding"]="identity";s.request(HTTP_GET,"/",h);expect("no gzip -> clear 406 no stale fallback",s.status==406&&s.plain.find("gzip")!=String::npos&&s.responseHeaders.find("Content-Encoding")==s.responseHeaders.end()&&s.flashBody==nullptr);
 h.erase("Accept-Encoding");s.request(HTTP_GET,"/js/app.js",h);expect("missing Accept-Encoding -> 406",s.status==406&&s.flashBody==nullptr);
 bool restricted=true;for(const char* path:{"/settings.json","/config.json","/gif/personal.jpg","/api/v1/unknown","/../config.json","/%2e%2e/config.json","/xcodeon.marker","/unknown.js","/certs.ar"}){s.request(HTTP_GET,path,local);restricted&=s.status==404&&s.flashBody==nullptr;}
 expect("user data, traversal, marker, API and unknown paths never served as static",restricted);
 h=local;h["Host"]="evil.example";s.request(HTTP_GET,"/",h);expect("DNS rebinding root denied",s.status==403&&s.flashBody==nullptr);
 h=local;h["Sec-Fetch-Site"]="cross-site";s.request(HTTP_GET,"/css/style.css",h);expect("cross-site asset denied",s.status==403&&s.flashBody==nullptr);
 s.request(HTTP_OPTIONS,"/js/app.js",local);expect("preflight denied",s.status==403&&s.responseHeaders.find("Access-Control-Allow-Origin")==s.responseHeaders.end());
 h=local;h["X-XCodeOn"]="local";s.request(HTTP_POST,"/js/app.js",h);expect("mutation never writes or serves asset",s.status==404&&s.flashBody==nullptr);
 s.request(HTTP_GET,"/",local);expect("actual root response disables keepalive",s.status==200&&!s.keepAliveState);
 s.request(HTTP_GET,"/",local,"CONNECT");expect("unknown raw method rejected before GET route",s.status==0&&s.flashBody==nullptr);
 std::string tooLong="/"+std::string(191,'a');s.request(HTTP_GET,tooLong.c_str(),local);expect("oversized URL rejected before routing",s.status==0&&s.flashBody==nullptr);
 fakeMillis=100;s.request(HTTP_GET,"/",local);w.handleClient();expect("request activity tracked for network deferral",w.recentRequest(50));fakeMillis=151;expect("request activity expires without further request",!w.recentRequest(50));
 s.retainRequest();w.handleClient();expect("completed or aborted parser transient allocations released, header keys retained",s.storageReleased());
 w.handleClient();expect("repeated idle reclaim idempotent",s.storageReleased());
 s.socket.live=true;expect("active HTTP socket defers TLS",w.networkBusy());s.socket.live=false;
 s.socket.buffered=1;expect("buffered socket defers TLS",w.networkBusy());s.socket.buffered=0;
 s.server.pending=true;expect("pending HTTP peer defers TLS",w.networkBusy());s.server.pending=false;
 expect("drained HTTP listener permits network work",!w.networkBusy());
 s.socket.remote=IPAddress{192,168,5,2};s.request(HTTP_GET,"/",local);expect("wrong subnet denied",s.status==403&&s.flashBody==nullptr);
 std::cout<<passed<<" PASS / "<<failed<<" FAIL ("<<sizeof(assets)/sizeof(assets[0])<<" assets)\n";return failed?1:0;
}
