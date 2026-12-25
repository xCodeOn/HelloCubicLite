// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/LocalAccess.h"
#include <iostream>
int passed=0,failed=0;
void expect(const char*l,bool ok){std::cout<<(ok?"PASS ":"FAIL ")<<l<<'\n';(ok?passed:failed)++;}
int main(){ESP8266WebServer s;s.headers["Host"]="192.168.4.1";
 expect("AP adapter local GET no secret",LocalAccess::allowed(s));
 s.headers.erase("Host");expect("stale parser host cannot satisfy absent per-request Host",!LocalAccess::allowed(s));s.headers["Host"]="192.168.4.1";
 s.op=HTTP_POST;expect("AP adapter mutation absent local header",!LocalAccess::allowed(s));s.headers["X-XCodeOn"]="local";expect("AP adapter mutation with fixed header",LocalAccess::allowed(s));
 s.headers["Origin"]="http://outside.test";expect("AP adapter foreign origin rejected",!LocalAccess::allowed(s));s.headers.erase("Origin");
 s.headers["Sec-Fetch-Site"]="same-site";expect("AP adapter cross-origin same-site rejected",!LocalAccess::allowed(s));s.headers.erase("Sec-Fetch-Site");
 s.op=HTTP_OPTIONS;expect("AP adapter preflight denied",!LocalAccess::allowed(s));s.op=HTTP_GET;
 WiFi.mode=WIFI_STA;expect("AP IP socket denied when AP inactive",!LocalAccess::allowed(s));s.socket.local=WiFi.sta;s.socket.remote=IPAddress{10,1,5,20};s.headers["Host"]="10.1.4.33";expect("STA adapter /23 valid",LocalAccess::allowed(s));
 s.op=HTTP_POST;s.headers["Origin"]="null";s.headers["Sec-Fetch-Site"]="same-origin";expect("STA Safari null Origin same-origin POST allowed",LocalAccess::allowed(s));
 s.headers.erase("Sec-Fetch-Site");expect("STA older Safari null Origin no Fetch-Site POST allowed",LocalAccess::allowed(s));
 s.headers.erase("X-XCodeOn");expect("STA null Origin simple form denied",LocalAccess::decision(s)==LocalAccess::Decision::marker);
 s.headers["X-XCodeOn"]="local";s.headers["Origin"]="http://foreign.test";expect("STA foreign explicit Origin denied without Fetch-Site",LocalAccess::decision(s)==LocalAccess::Decision::origin);
 s.headers["Origin"]="null";s.headers["Sec-Fetch-Site"]="cross-site";expect("STA null Origin cross-site denied",LocalAccess::decision(s)==LocalAccess::Decision::site);
 s.headers.erase("Origin");s.headers.erase("Sec-Fetch-Site");s.op=HTTP_GET;
 WiFi.connection=0;expect("disconnected STA denied",!LocalAccess::allowed(s));WiFi.connection=WL_CONNECTED;
 s.socket.local=IPAddress{10,1,4,34};s.headers["Host"]="10.1.4.34";expect("non-device local address rejected",!LocalAccess::allowed(s));
 s.socket.local=WiFi.sta;s.headers["Host"]="10.1.4.33";s.socket.remote=IPAddress{10,1,6,20};expect("STA adapter /23 outside rejected",!LocalAccess::allowed(s));
 WiFi.mode=WIFI_AP_STA;s.socket.local=WiFi.ap;s.headers["Host"]="192.168.4.1";s.socket.remote=IPAddress{192,168,4,40};expect("AP/STA simultaneous AP peer allowed",LocalAccess::allowed(s));s.socket.remote=IPAddress{10,1,4,40};expect("AP IP cannot use STA peer range",!LocalAccess::allowed(s));
 WiFi.mode=WIFI_OFF;expect("closed WiFi interface denied",!LocalAccess::allowed(s));
 std::cout<<passed<<" PASS / "<<failed<<" FAIL\n";return failed?1:0;}
