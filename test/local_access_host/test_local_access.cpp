// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/LocalAccessPolicy.h"
#include <iostream>
using namespace LocalAccess;
constexpr uint32_t I(unsigned a,unsigned b,unsigned c,unsigned d){return (a<<24)|(b<<16)|(c<<8)|d;}
int passed=0,failed=0;
void expect(const char*l,bool ok){std::cout<<(ok?"PASS ":"FAIL ")<<l<<'\n';(ok?passed:failed)++;}
int main(){const uint32_t ap=I(192,168,4,1),p=I(192,168,4,2),mask=0xffffff00u;
 auto allowed=[&](const char*h,const char*o,const char*s,bool read,bool write,const char*header){return requestAllowed(ap,p,mask,h,o,s,read,write,header);};
 expect("local AP GET no token",allowed("192.168.4.1",nullptr,nullptr,true,false,nullptr));
 expect("local AP direct typed GET",allowed("192.168.4.1",nullptr,"none",true,false,nullptr));
 expect("local AP browser POST",allowed("192.168.4.1","http://192.168.4.1","same-origin",false,true,"local"));
 expect("local AP CLI POST no origin",allowed("192.168.4.1",nullptr,nullptr,false,true,"local"));
 expect("explicit standard port Host and Origin",allowed("192.168.4.1:80","http://192.168.4.1:80","same-origin",false,true,"local"));
 expect("implicit default Origin matches explicit Host",allowed("192.168.4.1:80","http://192.168.4.1","same-origin",false,true,"local"));
 expect("explicit default Origin matches implicit Host",allowed("192.168.4.1","http://192.168.4.1:80","same-origin",false,true,"local"));
 expect("same-origin GET no local header",allowed("192.168.4.1","http://192.168.4.1","same-origin",true,false,nullptr));
 expect("non-secret header required for write",!allowed("192.168.4.1","http://192.168.4.1","same-origin",false,true,nullptr));
 expect("empty/wrong header rejects write",!allowed("192.168.4.1",nullptr,nullptr,false,true,"")&&!allowed("192.168.4.1",nullptr,nullptr,false,true,"xcodeon"));
 expect("cross-site origin rejects even local header",!allowed("192.168.4.1","http://evil.example","cross-site",false,true,"local"));
 expect("cross-origin GET blocked",!allowed("192.168.4.1","http://evil.example",nullptr,true,false,nullptr));
 expect("DNS rebinding Host blocked",!allowed("evil.example","http://evil.example","same-origin",false,true,"local"));
 expect("DNS rebinding no Origin blocked",!allowed("evil.example",nullptr,nullptr,true,false,nullptr));
 expect("DNS suffix exact comparison",!allowed("192.168.4.1.evil.example",nullptr,"none",true,false,nullptr));
 expect("absent or invalid host rejected",!allowed(nullptr,nullptr,nullptr,true,false,nullptr)&&!allowed("192.168.4.1:81",nullptr,nullptr,true,false,nullptr));
 expect("host injection rejected",!allowed("192.168.4.1\r\nX: evil",nullptr,nullptr,true,false,nullptr));
 expect("null Origin with navigation metadata rejected",!allowed("192.168.4.1","null","none",false,true,"local"));
 expect("Safari same-origin null Origin POST with marker allowed",allowed("192.168.4.1","null","same-origin",false,true,"local"));
 expect("older Safari null Origin missing fetch metadata allowed with marker",allowed("192.168.4.1","null",nullptr,false,true,"local"));
 expect("null Origin missing marker denied",!allowed("192.168.4.1","null","same-origin",false,true,nullptr)&&!allowed("192.168.4.1","null",nullptr,false,true,nullptr));
 expect("null Origin wrong marker denied",!allowed("192.168.4.1","null",nullptr,false,true,"evil"));
 expect("null Origin cross-site marker denied",!allowed("192.168.4.1","null","cross-site",false,true,"local"));
 expect("null Origin same-site marker denied",!allowed("192.168.4.1","null","same-site",false,true,"local"));
 expect("null Origin GET denied even marker",!allowed("192.168.4.1","null","same-origin",true,false,"local"));
 expect("null Origin DNS rebinding denied",!allowed("evil.example","null",nullptr,false,true,"local"));
 expect("null Origin outside subnet denied",!requestAllowed(ap,I(192,168,5,2),mask,"192.168.4.1","null",nullptr,false,true,"local"));
 expect("explicit foreign Origin denied even missing fetch metadata",!allowed("192.168.4.1","http://evil.example",nullptr,false,true,"local"));
 expect("diagnostics missing write marker",requestDecision(ap,p,mask,"192.168.4.1",nullptr,nullptr,false,true,nullptr)==Decision::marker);
 expect("diagnostics hostile origin",requestDecision(ap,p,mask,"192.168.4.1","http://evil.example",nullptr,false,true,"local")==Decision::origin);
 expect("diagnostics cross-site",requestDecision(ap,p,mask,"192.168.4.1","null","cross-site",false,true,"local")==Decision::site);
 expect("diagnostics DNS rebind",requestDecision(ap,p,mask,"evil.example",nullptr,nullptr,true,false,nullptr)==Decision::host);
 expect("diagnostics subnet mismatch",requestDecision(ap,I(192,168,5,2),mask,"192.168.4.1",nullptr,nullptr,true,false,nullptr)==Decision::subnet);
 expect("HTTPS Origin doesn't match HTTP server",!allowed("192.168.4.1","https://192.168.4.1","same-origin",false,true,"local"));
 expect("malformed Origin rejected",!allowed("192.168.4.1","http://192.168.4.1/","same-origin",false,true,"local"));
 expect("fetch cross-site rejected even matching Origin",!allowed("192.168.4.1","http://192.168.4.1","cross-site",false,true,"local"));
 expect("same-site cross-origin rejected",!allowed("192.168.4.1",nullptr,"same-site",false,true,"local"));
 expect("unknown fetch metadata rejected",!allowed("192.168.4.1",nullptr,"unknown",false,true,"local"));
 expect("preflight/OPTIONS denied",!allowed("192.168.4.1","http://192.168.4.1","same-origin",false,false,"local"));
 expect("invalid read+write method denied",!allowed("192.168.4.1",nullptr,nullptr,true,true,"local"));
 expect("outside AP subnet denied",!requestAllowed(ap,I(192,168,5,2),mask,"192.168.4.1",nullptr,nullptr,true,false,nullptr));
 expect("public remote denied",!requestAllowed(ap,I(8,8,8,8),mask,"192.168.4.1",nullptr,nullptr,false,true,"local"));
 expect("network and broadcast peers denied",!localPeer(ap,I(192,168,4,0),mask)&&!localPeer(ap,I(192,168,4,255),mask));
 expect("AP self/public/loopback denied",!localPeer(ap,ap,mask)&&!localPeer(ap,0,mask)&&!localPeer(I(127,0,0,1),I(127,0,0,2),mask));
 expect("invalid local network mask denied",!localPeer(ap,p,0)&&!localPeer(ap,p,0xff00ff00u)&&!localPeer(ap,p,0xffffffffu)&&!localPeer(ap,p,0xfffffffeu));
 expect("STA /23 same subnet not hardcoded /24",requestAllowed(I(10,1,4,33),I(10,1,5,123),0xfffffe00u,"10.1.4.33",nullptr,nullptr,false,true,"local"));
 expect("STA /23 wrong subnet denied",!requestAllowed(I(10,1,4,33),I(10,1,6,123),0xfffffe00u,"10.1.4.33",nullptr,nullptr,false,true,"local"));
 expect("STA /16 same subnet",localPeer(I(172,16,5,10),I(172,16,200,5),0xffff0000u));
 expect("globally-routed local IP/subnet denied",!localPeer(I(8,8,8,1),I(8,8,8,2),mask));
 expect("link-local IPv4 peer accepted",localPeer(I(169,254,1,1),I(169,254,99,2),0xffff0000u));
 expect("RFC6598 shared subnet accepted",localPeer(I(100,64,5,1),I(100,64,5,2),mask));
 expect("outside RFC6598 boundary denied",!localPeer(I(100,128,5,1),I(100,128,5,2),mask));
 expect("STA wrong local Host rejected",!requestAllowed(I(10,1,4,33),I(10,1,5,123),0xfffffe00u,"192.168.4.1",nullptr,nullptr,true,false,nullptr));
 std::cout<<passed<<" PASS / "<<failed<<" FAIL\n";return failed?1:0;}
