#include "wireless/WiFiManager.h"
#include "ntp/NTPClient.h"
#include "config/ConfigManager.h"
#include <iostream>
#include <cassert>
uint32_t testNow=0;FakeESP ESP;FakeWiFi WiFi;ConfigManager configManager;std::function<void()> timeCallback;
unsigned sntpStarts=0,sntpStops=0;time_t testEpoch=0;
void configTime(int,int,const char*,const char*,const char*){++sntpStarts;}
extern "C" time_t time(time_t* out) noexcept{if(out)*out=testEpoch;return testEpoch;}
int total=0;void check(bool v,const char* s){if(!v){std::cerr<<"FAIL "<<s<<"\n";std::exit(1);}++total;std::cout<<"PASS "<<s<<"\n";}
int main(){
 WiFiManager manager("old","oldpass","MagicCube","88888888");
 manager.begin();check(WiFi.begins==1&&!manager.isApMode()&&testNow==0,"saved STA starts asynchronously at boot");
 testNow=11999;manager.loop();check(!manager.isApMode()&&WiFi.apStarts==0,"no AP before boot deadline");
 testNow=12000;manager.loop();check(manager.isApMode()&&WiFi.apStarts==1,"setup AP opens after 12 sec without IP");
 testNow=19999;manager.loop();check(WiFi.begins==1,"no premature retry");
 testNow=20000;manager.loop();check(WiFi.begins==2,"explicit retry after 20 sec");
 WiFi.link=WL_CONNECTED;manager.loop();check(!manager.isApMode()&&manager.connectionState()=="connected","connected station becomes active");
 WiFi.link=WL_DISCONNECTED;testNow=30000;manager.loop();
 testNow=89999;manager.loop();check(!manager.isApMode(),"established network grace 60 sec");
 testNow=90000;manager.loop();check(manager.isApMode(),"fallback after sustained outage");
 WiFi.link=WL_CONNECTED;manager.loop();check(!manager.isApMode(),"saved network recovers without restart");
 testNow=100000;check(manager.connectToNetwork("wrong","badpass"),"manual switch queued");
 manager.loop();check(WiFi.ssid=="old","no radio change before response drain");
 testNow+=400;manager.loop();check(WiFi.ssid=="wrong"&&configManager.ssid=="old","new credential trial not persisted");
 testNow+=10000;manager.loop();check(WiFi.ssid=="old"&&configManager.ssid=="old"&&manager.isApMode()&&manager.connectionState()=="error","failed trial restores old STA plus AP");
 WiFi.link=WL_CONNECTED;manager.loop();check(!manager.isApMode()&&manager.connectionState()=="error","failed trial error retained after old network restoration");
 testNow+=1000;check(manager.connectToNetwork("new","password"),"new trial accepted");testNow+=400;manager.loop();
 WiFi.link=WL_CONNECTED;configManager.saveOk=false;manager.loop();check(WiFi.ssid=="old"&&configManager.ssid=="old","failed persistence rolls back current credentials");
 WiFi.link=WL_CONNECTED;manager.loop();configManager.saveOk=true;
 testNow+=1000;check(manager.connectToNetwork("new","password"),"new trial accepted again");testNow+=400;manager.loop();WiFi.link=WL_CONNECTED;manager.loop();check(configManager.ssid=="new"&&manager.connectionState()=="connected","successful trial commits");
 JsonDocument scan;auto out=scan.to<JsonArray>();using S=WiFiManager::ScanState;
 check(manager.scanNetworks(out)==S::Running&&WiFi.scans==1,"scan starts nonblocking");
 check(manager.scanNetworks(out)==S::Running&&WiFi.scans==1,"poll does not start duplicate scan");
 check(!manager.connectToNetwork("x","y"),"manual connect cannot compete with live scan");
 WiFi.scanStatus=40;check(manager.scanNetworks(out)==S::Ready&&out.size()==24&&out[0]["rssi"].as<int>()==-61&&out[23]["rssi"].as<int>()==-84,"strongest 24 network results bounded and sorted");
 check(WiFi.scanDeletes==1,"scan records freed after response");
 ESP.heap=8000;check(manager.scanNetworks(out)==S::LowMemory,"low heap blocks scan");ESP.heap=30000;
 check(manager.scanNetworks(out)==S::Running,"new scan");testNow+=15001;manager.loop();check(!manager.networkWorkBusy(),"abandoned scan does not indefinitely block normal work");
 check(manager.scanNetworks(out)==S::Failed,"timed out scan reports failure");WiFi.scanStatus=0;manager.loop();
 check(WiFi.scanDeletes==2,"abandoned completed scan freed");
 // User can search alternate networks from offline fallback AP.
 WiFi.link=WL_DISCONNECTED;manager.loop();testNow+=60000;manager.loop();
 check(manager.isApMode(),"fallback AP available for network recovery");
 auto beforeScan=WiFi.begins;JsonDocument alternate;auto alt=alternate.to<JsonArray>();
 check(manager.scanNetworks(alt)==S::Running,"offline setup AP permits alternate WiFi scan");
 WiFi.scanStatus=2;check(manager.scanNetworks(alt)==S::Ready,"offline scan returns candidates");
 testNow+=499;manager.loop();check(WiFi.begins==beforeScan,"saved retry waits for scan response drain");
 testNow+=1;manager.loop();check(WiFi.begins==beforeScan+1&&WiFi.ssid=="new"&&manager.isApMode(),"saved station resumes after scanning, AP remains");
 WiFi.link=WL_CONNECTED;manager.loop();
 // NTP exercised through actual class entry points and fake SDK callbacks.
 NTPClient ntp;ntp.begin();ntp.loop();check(sntpStarts==1&&ntp.lastStatus()=="Синхронизация...","NTP starts once");
 for(int i=0;i<100;i++){ntp.syncNow();ntp.loop();}check(sntpStarts==1,"100 duplicate NTP clicks coalesced");
 testNow+=20000;ntp.loop();check(ntp.lastStatus()=="Повторная попытка"&&!ntp.lastSyncOk(),"NTP timeout backoff");
 testNow+=119999;ntp.loop();check(sntpStarts==1,"no early NTP retry");testNow+=1;ntp.loop();check(sntpStarts==2,"bounded retry");
 testEpoch=1700000000;timeCallback();ntp.loop();check(ntp.lastSyncTime()==testEpoch&&ntp.lastSyncOk(),"real callback updates freshness");
 WiFi.link=WL_DISCONNECTED;ntp.loop();ntp.loop();check(sntpStops==1&&ntp.lastSyncTime()==testEpoch,"offline stops once, keeps clock history");
 WiFi.link=WL_CONNECTED;ntp.loop();check(sntpStarts==3,"NTP reconnect starts new sync");
 ntp.syncNow(true);check(sntpStarts==4,"changed configured NTP server can force resync");
 // Factory AP without saved credentials: scan restores AP-only mode.
 WiFi=FakeWiFi{};WiFiManager factory("","","MagicCube","88888888");factory.begin();
 check(factory.isApMode()&&WiFi.currentMode==WIFI_AP,"factory setup AP starts without station");
 JsonDocument setup;auto setupList=setup.to<JsonArray>();check(factory.scanNetworks(setupList)==S::Running&&WiFi.currentMode==WIFI_AP_STA,"AP scan briefly enables STA");
 WiFi.scanStatus=1;check(factory.scanNetworks(setupList)==S::Ready,"factory scan returns result");
 testNow+=500;factory.loop();check(WiFi.currentMode==WIFI_AP,"factory scan restores AP-only");
 // New manager uses the durable successful network after a modeled restart.
 auto savedSsid=configManager.ssid,savedPassword=configManager.password;const auto saves=configManager.saves;
 for(unsigned reboot=0;reboot<20;reboot++){
   WiFi=FakeWiFi{}; WiFiManager restart(savedSsid.c_str(),savedPassword.c_str(),"MagicCube","88888888");restart.begin();
   check(WiFi.ssid=="new"&&WiFi.lastPassword=="password"&&WiFi.begins==1,"restart begins saved network without pairing");
   testNow+=12000;restart.loop();check(restart.isApMode(),"router late at boot keeps recovery AP");
   testNow+=8000;restart.loop();check(WiFi.ssid=="new"&&WiFi.begins==2,"router late retry uses same saved pair");
   WiFi.link=WL_CONNECTED;restart.loop();check(!restart.isApMode(),"late router connects automatically");
 }
 check(configManager.saves==saves,"retries and cold boots do not persist again");
 // 72h virtual soak with repeated drop/recover and uint32 wrap.
 WifiRecovery::Policy p;uint32_t t=0xffff0000u;unsigned retries=0,ap=0;bool apActive=false;
 for(unsigned i=0;i<72u*3600u;i++,t+=1000u){bool online=(i%3600u)<3300u;if(online)apActive=false;auto a=p.tick(t,online,true,apActive,false);if(a.retry)++retries;if(a.openAp){++ap;apActive=true;}if(online)assert(!a.retry&&!a.openAp);}
 check(ap==72&&retries>=72&&retries<=72*6,"72h millis-wrap soak bounded fallback and retries");
 std::cout<<total<<" PASS\n";
}
