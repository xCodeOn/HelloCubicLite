#include "app/Integrations.h"
#include "app/OptionalAuth.h"
#include "app/MqttWire.h"
#include "config/ConfigManager.h"
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <iostream>
#include <cassert>
#include <cstring>
ConfigManager configManager;bool protectedMode=false;bool OptionalAuth::enabled(){return protectedMode;}
unsigned total=0;void check(bool pass,const char* label){std::cout<<(pass?"PASS ":"FAIL ")<<label<<'\n';if(!pass)exit(1);++total;}
JsonDocument parse(const char* body){JsonDocument d;assert(!deserializeJson(d,body));return d;}
bool apply(const char* body,uint32_t now){auto d=parse(body);String err;return Integrations::apply(d.as<JsonObjectConst>(),now,err);}
JsonDocument view(uint32_t now){JsonDocument d;Integrations::json(d.to<JsonObject>(),now);return d;}
void bytes(std::initializer_list<uint8_t> b){wire.in.insert(wire.in.end(),b.begin(),b.end());}
void publish(const char* json,uint8_t type=0x30,const char* topic="cube/set"){std::vector<uint8_t>b={type};size_t len=strlen(json)+strlen(topic)+2;while(len>=128){b.push_back((len&127)|128);len>>=7;}b.push_back(len);b.push_back(0);b.push_back(strlen(topic));b.insert(b.end(),topic,topic+strlen(topic));b.insert(b.end(),json,json+strlen(json));wire.in.insert(wire.in.end(),b.begin(),b.end());}
int main(){
 Integrations::begin();check(!view(0)["mqtt"]["enabled"].as<bool>(),"fresh defaults MQTT OFF");Integrations::update(1,true);check(wire.attempts==0,"disabled never connects");
 check(!apply(R"({"action":"mqtt","enabled":true,"host":"192.168.2.1","topic":"cube"})",1),"different subnet blocked by actual adapter");
 check(apply(R"({"action":"mqtt","enabled":true,"host":"192.168.1.2","topic":"cube","username":"u","password":"my-password"})",2),"persist valid broker config");
 auto d=view(2);check(d["mqtt"]["passwordSet"].as<bool>()&&!d["mqtt"]["password"].is<const char*>(),"read API never reveals broker secret");
 check(LittleFS.files["/integrations.json"].find("my-password")==std::string::npos&&configManager.secure.get("mqtt_password","")=="my-password","password only secure store");
 ESP.heap=16000;Integrations::update(3,true);check(wire.attempts==0,"low memory defer connect");ESP.heap=30000;
 Integrations::update(4,true);check(wire.attempts==1&&wire.out[0]==0x10&&wire.timeout==150,"actual CONNECT capped timeout");
 bytes({0x20,0x02});Integrations::update(5,true);check(!view(5)["mqtt"]["connected"].as<bool>(),"fragmented connack waits without block");
 bytes({0,0});Integrations::update(6,true);check(!view(6)["mqtt"]["connected"].as<bool>(),"subscribe waiting ack");
 bytes({0x90,3,0,1,0});Integrations::update(7,true);check(view(7)["mqtt"]["connected"].as<bool>(),"actual SUBACK sets connected");
 publish(R"({"action":"notify","text":"Home Assistant","ttl":5})");Integrations::update(8,true);check(!strcmp(Integrations::view(8).notification,"Home Assistant"),"broker direct notification");
 publish(R"({"action":"notify","text":"Replay","ttl":5})",0x31);Integrations::update(9,true);check(!strcmp(Integrations::view(9).notification,"Home Assistant"),"retained notification rejected");
 protectedMode=true;configManager.secure.put("auth_secret","ABCDEFGHIJKLMN");
 publish(R"({"action":"notify","text":"Denied","ttl":5})");Integrations::update(10,true);check(!strcmp(Integrations::view(10).notification,"Home Assistant"),"token ON prevents MQTT bypass");
 publish(R"({"action":"notify","text":"Allowed","ttl":5,"token":"ABCDEFGHIJKLMN"})");Integrations::update(11,true);check(!strcmp(Integrations::view(11).notification,"Allowed"),"current bearer in MQTT JSON accepted");
 configManager.secure.put("auth_secret","NEW-KEY-987654");publish(R"({"action":"notify","text":"Old denied","ttl":5,"token":"ABCDEFGHIJKLMN"})");Integrations::update(12,true);check(!strcmp(Integrations::view(12).notification,"Allowed"),"token rotation revokes old MQTT token");
 auto before=wire.attempts;Integrations::update(13,false);check(!wire.connected&&wire.stops==1,"TLS/GIF/OTA pause disconnects");Integrations::update(14,true);check(wire.attempts==before,"reconnect backoff");
 Integrations::update(5012,false);check(!*Integrations::view(5012).notification,"notification expires while MQTT paused");
 auto old=LittleFS.files["/integrations.json"];LittleFS.failRename=true;check(!apply(R"({"action":"mqtt","enabled":true,"host":"192.168.1.2","topic":"other","username":"u","password":"new"})",5013),"failed rename rejects config change");check(LittleFS.files["/integrations.json"]==old&&configManager.secure.get("mqtt_password","")=="my-password","atomic rollback config+secret");LittleFS.failRename=false;
 check(apply(R"({"action":"mqtt","enabled":false,"username":"","password":""})",5014)&&!view(5014)["mqtt"]["enabled"].as<bool>(),"disable clear MQTT secret");
 // Repeated broker failures, short-write pressure and recovery exercise the
 // public update/apply/view path, not a stand-alone backoff calculation.
 check(apply(R"({"action":"mqtt","enabled":true,"host":"192.168.1.2","topic":"cube"})",6000),"re-enable MQTT for failure injection");
 wire.failConnect=true;auto attempts=wire.attempts;Integrations::update(6000,true);
 check(wire.attempts==attempts+1&&!view(6000)["mqtt"]["connected"].as<bool>(),"broker unreachable fails closed");
 Integrations::update(35999,true);check(wire.attempts==attempts+1,"no busy retry after broker failure");
 Integrations::update(36000,true);check(wire.attempts==attempts+2,"first retry at 30 s");
 Integrations::update(95999,true);check(wire.attempts==attempts+2,"second retry backed off to 60 s");
 wire.failConnect=false;wire.capacity=0;Integrations::update(96000,true);
 check(wire.attempts==attempts+3&&!wire.connected,"zero socket capacity disconnects instead of waiting for write");
 wire.capacity=512;Integrations::update(215999,true);check(wire.attempts==attempts+3,"third retry backed off to 120 s");
 Integrations::update(216000,true);bytes({0x20,2,0,0});Integrations::update(216001,true);bytes({0x90,3,0,1,0});Integrations::update(216002,true);
 check(view(216002)["mqtt"]["connected"].as<bool>(),"valid broker recovers without restart");
 bytes({0x30,0x80});Integrations::update(216003,true);Integrations::update(218003,true);
 check(!wire.connected,"partial frame deadline is bounded");
 Integrations::update(248003,true);check(wire.attempts==attempts+5,"backoff reset after successful SUBACK");
 std::cout<<total<<" PASS / 0 FAIL\n";
}
