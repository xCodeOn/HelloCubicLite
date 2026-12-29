#include "config/ConfigManager.h"
#include "boot/BootRecoveryPolicy.h"
#include <LittleFS.h>
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <iostream>
FakeESP ESP; FakeWiFi WiFi; FakeEEPROM EEPROM;
unsigned total=0;
void check(bool v,const char* s){if(!v){std::cerr<<"FAIL "<<s<<'\n';exit(1);}++total;std::cout<<"PASS "<<s<<'\n';}
int main(){
 SecureStorage::setSalt("GeekMagicOpenFirmwareIsAwesome");
 ConfigManager a; check(a.secure.begin(),"fresh store initialized");
 LittleFS.files["/config.json"]="{\"lcd_rotation\":4}";
 check(a.load(),"fresh configuration");
 check(a.secure.put("auth_secret","test-auth")&&a.secure.put("weather_key","test-weather"),"unrelated fields seeded");
 auto commits=EEPROM.commits;
 LittleFS.failBegin=true; LittleFS.failOpen=true; LittleFS.failRename=true;
 check(a.saveWiFi("LastNetwork","test-pass")&&EEPROM.commits==commits+1,"Wi-Fi commits without filesystem");
 check(!a.save()&&EEPROM.commits==commits+1,"unrelated config failure does not alter credentials");
 // Power-off represented by fresh ConfigManager + EEPROM.begin reloading durable bytes.
 for(int i=0;i<100;i++){ConfigManager b;check(!b.load(false)&&std::string(b.getSSID())=="LastNetwork"&&std::string(b.getPassword())=="test-pass","cold boot restores confirmed pair before FS");}
 check(EEPROM.commits==commits+1,"100 boots no credential writes");
 EEPROM.failCommit=true; check(!a.saveWiFi("Other","new-pass")&&std::string(a.getSSID())=="LastNetwork","failed commit does not change current network"); EEPROM.failCommit=false;
 ConfigManager after;check(!after.load(false)&&std::string(after.getSSID())=="LastNetwork"&&std::string(after.getPassword())=="test-pass","failed commit reloads previous network");
 check(after.secure.get("auth_secret")=="test-auth"&&after.secure.get("weather_key")=="test-weather","unrelated secret fields preserved");
 LittleFS.failBegin=false;LittleFS.failOpen=false;LittleFS.failRename=false;
 check(after.saveWiFi("Open Network","")&&after.save(),"open network stored and config saved"); auto c=EEPROM.commits;
 ConfigManager open;check(open.load()&&std::string(open.getSSID())=="Open Network"&&std::string(open.getPassword()).empty(),"open network survives reboot");
 check(open.saveWiFi("Open Network","")&&open.save()&&EEPROM.commits==c,"identical credentials and general save no EEPROM wear");
 check(!open.saveWiFi("","")&&!open.saveWiFi(std::string(33,'x').c_str(),"")&&!open.saveWiFi("a",std::string(65,'x').c_str()),"invalid credential lengths blocked");
 EEPROM=FakeEEPROM{};LittleFS.files["/config.json"]="{\"wifi_ssid\":\"Legacy\",\"wifi_password\":\"legacy-pass\",\"api_token\":\"old\"}";
 ConfigManager legacy;check(legacy.load()&&std::string(legacy.getSSID())=="Legacy"&&LittleFS.files["/config.json"].find("legacy-pass")==std::string::npos,"legacy migration persists and sanitizes only after success");
 ConfigManager migrated;check(migrated.load()&&std::string(migrated.getPassword())=="legacy-pass","migrated network survives reboot");
 EEPROM=FakeEEPROM{}; ConfigManager fail;check(fail.secure.begin(),"fresh NVS for fault"); LittleFS.files["/config.json"]="{\"wifi_ssid\":\"Legacy\",\"wifi_password\":\"legacy-pass\",\"api_token\":\"old\"}"; EEPROM.failCommit=true;
 check(!fail.load()&&LittleFS.files["/config.json"].find("legacy-pass")!=std::string::npos,"failed migration keeps legacy config"); EEPROM.failCommit=false;
 uint32_t count=0; for(int i=0;i<100;i++){for(uint32_t r:{0u,4u,5u,6u}){count=BootRecovery::next(count,BootRecovery::isCrash(r));check(count==0,"ordinary reboot cannot trip crash counter");}}
 for(uint32_t r:{1u,2u,3u}){count=BootRecovery::next(count,BootRecovery::isCrash(r));check(count>0,"watchdog/exception counts as crash");}
 check(count==3&&BootRecovery::next(UINT32_MAX,true)==UINT32_MAX&&BootRecovery::next(count,false)==0,"crash threshold preserved, saturating count, normal reset clears stale counter");
 std::cout<<total<<" PASS\n";
}
