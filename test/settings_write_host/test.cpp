#include "app/SettingsWrite.h"
#include "config/ConfigManager.h"
#include <LittleFS.h>
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <openssl/sha.h>
#include <iostream>
FakeESP ESP;FakeWiFi WiFi;FakeEEPROM EEPROM;ConfigManager configManager;
using namespace SettingsWrite;
int total=0;void check(bool v,const char* s){if(!v){std::cerr<<"FAIL "<<s<<"\n";std::exit(1);}++total;std::cout<<"PASS "<<s<<"\n";}
bool mediaOk(const String& name){return name.empty()||name=="valid.gif";}
void rebootNvs(){configManager.secure=SecureStorage();check(configManager.secure.begin(),"NVS reload after modeled reboot");}
uint32_t crc32(const std::string& s){uint32_t crc=0xffffffffu;for(auto b:s){crc^=uint8_t(b);for(int i=0;i<8;i++)crc=(crc>>1)^((crc&1)?0xedb88320u:0);}return ~crc;}
std::string encodeSettings(const Settings& s){JsonDocument d;s.json(d.to<JsonObject>());d.remove("weatherKeySet");std::string out;serializeJson(d,out);return out;}
void seedOldNvs(const std::string& payload){
 // Exact published 1.1.1 routine: SHA-256(MAC uppercase + decimal chip + salt).
 const std::string identity="AA:BB:CC:01:02:0312345678GeekMagicOpenFirmwareIsAwesome";
 unsigned char hash[32];SHA256(reinterpret_cast<const unsigned char*>(identity.data()),identity.size(),hash);
 EEPROM.durable.fill(0xff);memcpy(EEPROM.durable.data(),"NVS1",4);
 EEPROM.durable[4]=payload.size()>>8;EEPROM.durable[5]=payload.size()&255;
 for(size_t i=0;i<payload.size();i++)EEPROM.durable[i+6]=uint8_t(payload[i])^hash[i%32];
}
int main(){
 SecureStorage::setSalt("GeekMagicOpenFirmwareIsAwesome");
 seedOldNvs("null");auto initialCommits=EEPROM.commits;
 check(configManager.secure.begin()&&configManager.secure.get("auth_enabled").empty()&&EEPROM.commits==initialCommits,"legacy null empty NVS loads without EEPROM rewrite");
 configManager.secure=SecureStorage();
 seedOldNvs(R"({"wifi_ssid":"Router","wifi_password":"SecretPass","weather_key":"oldKey","auth_enabled":"1","auth_secret":"privateToken123"})");
 check(configManager.secure.begin()&&configManager.secure.get("weather_key")=="oldKey"&&configManager.secure.get("auth_secret")=="privateToken123","1.1.1 encrypted NVS fixture decoded unchanged");
 Settings current;current.city="Москва";current.country="RU";current.weatherKey="oldKey";
 check(current.save(),"old settings saved");
 auto oldFS=LittleFS.files["/settings.json"];auto oldNvs=EEPROM.durable;auto commits=EEPROM.commits;
 Candidate c;String error;
 check(prepare(R"({"city":"Казань","country":"RU","cityId":0,"celsius":true,"weatherMedia":"","showForecast":true,"weatherInterval":20})",current,c,error)==Result::ok,"real weather POST parsed");
 check(commit(c,current,false,mediaOk,error)==Result::lowMemory&&current.city=="Москва"&&LittleFS.files["/settings.json"]==oldFS&&EEPROM.durable==oldNvs,"low memory commit rejected, prior config intact");
 check(prepare(R"({"city":"Казань","country":"RU","cityId":0,"celsius":true,"weatherMedia":"","showForecast":true,"weatherInterval":20})",current,c,error)==Result::ok&&commit(c,current,true,mediaOk,error)==Result::ok,"weather POST durable commit");
 check(current.city=="Казань"&&EEPROM.commits==commits,"routine weather location save causes no EEPROM writes");
 rebootNvs();Settings readback;check(readback.load()&&readback.city=="Казань"&&readback.weatherKey=="oldKey"&&readback.country=="RU","reboot loads exact saved weather location/key");
 check(prepare(R"({"weatherMedia":"bad.gif"})",current,c,error)==Result::ok&&commit(c,current,true,mediaOk,error)==Result::invalid&&current.weatherMedia.empty(),"invalid GIF rejected before save");
 check(prepare(R"({"city":"bad\u0000text"})",current,c,error)==Result::invalid,"embedded NUL city rejected");
 oldFS=LittleFS.files["/settings.json"];LittleFS.failRename=true;
 check(prepare(R"({"city":"Сочи","weatherKey":"newKey"})",current,c,error)==Result::ok&&commit(c,current,true,mediaOk,error)==Result::storage&&current.city=="Казань"&&LittleFS.files["/settings.json"]==oldFS&&configManager.secure.get("weather_key")=="oldKey","rename failure preserves old settings and restores old key");
 LittleFS.failRename=false;LittleFS.shortWrite=true;
 check(prepare(R"({"city":"Сочи"})",current,c,error)==Result::ok&&commit(c,current,true,mediaOk,error)==Result::storage&&LittleFS.files["/settings.json"]==oldFS,"short write leaves old file intact");LittleFS.shortWrite=false;
 EEPROM.failCommit=true;
 check(prepare(R"({"city":"Сочи","weatherKey":"newKey"})",current,c,error)==Result::ok&&commit(c,current,true,mediaOk,error)==Result::storage&&LittleFS.files["/settings.json"]==oldFS&&configManager.secure.get("weather_key")=="oldKey","EEPROM commit failure old key retained");EEPROM.failCommit=false;
 Settings target=current;target.city="Сочи";target.weatherKey="newKey";auto targetJson=encodeSettings(target);auto targetCrc=crc32(targetJson);
 check(configManager.secure.beginWeatherKey("newKey",targetCrc)&&configManager.secure.weatherPending(),"journal staged before rename");
 rebootNvs();Settings early;check(early.load()&&early.city=="Казань"&&early.weatherKey=="oldKey"&&!configManager.secure.weatherPending(),"power interruption before rename rolls back old key");
 check(configManager.secure.beginWeatherKey("newKey",targetCrc),"second journal staged");LittleFS.files["/settings.json"]=targetJson;
 rebootNvs();Settings late;check(late.load()&&late.city=="Сочи"&&late.weatherKey=="newKey"&&!configManager.secure.weatherPending(),"power interruption after rename finalizes new key");
 Settings later=late;later.city="Тула";later.weatherKey="otherKey";auto laterJson=encodeSettings(later);
 check(configManager.secure.beginWeatherKey("otherKey",crc32(laterJson)),"third journal staged");LittleFS.files["/settings.json"]=laterJson;
 EEPROM.failCommit=true;rebootNvs();Settings blocked;check(!blocked.load()&&configManager.secure.weatherPending(),"failure clearing pending refuses ambiguous state");EEPROM.failCommit=false;
 rebootNvs();Settings recovered;check(recovered.load()&&recovered.city=="Тула"&&recovered.weatherKey=="otherKey"&&!configManager.secure.weatherPending(),"retry after pending clear failure recovers exact file/key");
 check(configManager.secure.get("wifi_ssid")=="Router"&&configManager.secure.get("wifi_password")=="SecretPass"&&configManager.secure.get("auth_secret")=="privateToken123","all unrelated NVS creds preserved");
 // Existing valid marker with corrupt payload never initializes/erases NVS.
 EEPROM.durable[4]=0xff;EEPROM.durable[5]=0xff;auto corrupt=EEPROM.durable;commits=EEPROM.commits;
 configManager.secure=SecureStorage();check(!configManager.secure.begin()&&EEPROM.durable==corrupt&&EEPROM.commits==commits,"corrupt valid marker fail closed without overwrite");
 ESP.heap=2500;configManager.secure=SecureStorage();auto starts=EEPROM.begins;check(!configManager.secure.begin()&&EEPROM.begins==starts,"low heap prevents EEPROM allocation");
 std::cout<<total<<" PASS\n";
}
