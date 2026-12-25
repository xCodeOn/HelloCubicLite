// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/Integrations.h"
#include "app/FlashText.h"
#include "app/IntegrationRules.h"
#include "app/MqttWire.h"
#include "app/LocalAccess.h"
#include "app/OptionalAuth.h"
#include "app/OptionalAuthPolicy.h"
#include "config/ConfigManager.h"
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <new>
extern ConfigManager configManager;
namespace {
IntegrationRules::State state;
IntegrationRules::Broker cfg;
WiFiClient client;
MqttWire::Parser* parser=nullptr;
bool ready=false;
// 0 disconnected, 1 waiting CONNECT ack, 2 waiting SUBACK, 3 subscribed.
uint8_t phase=0;
uint32_t retryAt=0,packetDeadline=0,pingAt=0,pingDeadline=0,rxDeadline=0;
bool awaitingPing=false,partial=false;
uint8_t failedAttempts=0;
char commandTopic[53]{};

void disconnect(uint32_t now,bool failure=true){
  if(client)client.stop(50);
  client=WiFiClient{};delete parser;parser=nullptr;phase=0;awaitingPing=partial=false;
  // A deliberate memory/OTA pause is not a broken broker. Real repeated
  // failures back off exponentially, then recover immediately on valid SUBACK.
  uint32_t backoff=30000u;
  if(failure){backoff<<=failedAttempts;if(failedAttempts<3)++failedAttempts;}
  retryAt=now+backoff;
}
bool send(const uint8_t* p,size_t n){return n&&client.availableForWrite()>=int(n)&&client.write(p,n)==n;}
bool validPeer(const char* host){uint32_t peer;if(!IntegrationRules::localIPv4(host,peer)||WiFi.status()!=WL_CONNECTED)return false;
  return LocalAccess::localPeer(LocalAccess::networkOrder(WiFi.localIP()),peer,LocalAccess::networkOrder(WiFi.subnetMask()));
}
void handleFrame(const MqttWire::Frame& f,uint32_t now){
  if(phase==1){if(f.type!=0x20||f.size!=2||f.body[0]!=0||f.body[1]!=0){disconnect(now);return;}uint8_t b[64];auto n=MqttWire::subscribe(b,sizeof b,commandTopic);if(!send(b,n)){disconnect(now);return;}phase=2;packetDeadline=now+2000;return;}
  if(phase==2){if(f.type!=0x90||f.size!=3||f.body[0]||f.body[1]!=1||f.body[2]!=0){disconnect(now);return;}phase=3;failedAttempts=0;pingAt=now+20000;return;}
  if(f.type==0xd0&&f.size==0){awaitingPing=false;return;}
  const uint8_t* data;size_t n;if(!MqttWire::payload(f,commandTopic,data,n))return;
  if(ESP.getFreeHeap()<12000u||ESP.getMaxFreeBlockSize()<2048u){disconnect(now,false);return;}
  JsonDocument doc;if(deserializeJson(doc,data,n,DeserializationOption::NestingLimit(3))||!doc.is<JsonObject>())return;
  auto obj=doc.as<JsonObjectConst>();
  // Broker is not an authentication bypass. Require the current HTTP token in
  // the JSON command when optional device protection is enabled. Never publish it.
  if(OptionalAuth::enabled()){
    auto t=obj["token"].as<JsonString>();if(!obj["token"].is<const char*>()||!OptionalAuthPolicy::validSecret(t.c_str(),t.size()))return;
    String current=configManager.secure.get("auth_secret","");String auth=String("Bearer ")+t.c_str();
    if(!OptionalAuthPolicy::matches(current.c_str(),current.length(),auth.c_str(),auth.length()))return;
  }else if(obj.containsKey("token"))return;
  IntegrationRules::command(obj,state,now); // no MQTT reconfiguration via MQTT
}
bool load(){auto f=LittleFS.open("/integrations.json","r");if(!f)return true;if(f.size()>512)return false;
  JsonDocument d;if(deserializeJson(d,f,DeserializationOption::NestingLimit(3))||!d.is<JsonObject>())return false;
  String dummy;bool change;IntegrationRules::Broker next;
  if(!IntegrationRules::broker(d.as<JsonObjectConst>(),cfg,next,dummy,change)||change)return false;
  cfg=next;return true;
}
bool persist(const IntegrationRules::Broker& next,const String& password,bool passwordUpdate){
  JsonDocument d;d["action"]="mqtt";d["enabled"]=next.enabled;d["host"]=next.host;d["port"]=next.port;d["topic"]=next.topic;d["username"]=next.username;
  auto f=LittleFS.open("/integrations.tmp","w");if(!f)return false;auto len=measureJson(d),written=serializeJson(d,f);f.close();if(len!=written){LittleFS.remove("/integrations.tmp");return false;}
  auto previous=configManager.secure.get("mqtt_password","");
  if(passwordUpdate&&password!=previous&&!configManager.secure.put("mqtt_password",password.c_str())){LittleFS.remove("/integrations.tmp");return false;}
  if(!LittleFS.rename("/integrations.tmp","/integrations.json")){LittleFS.remove("/integrations.tmp");if(passwordUpdate&&password!=previous)configManager.secure.put("mqtt_password",previous.c_str());return false;}
  return true;
}
}
void Integrations::begin(){ready=true;if(!load())cfg=IntegrationRules::Broker{};retryAt=0;failedAttempts=0;}
const IntegrationView& Integrations::view(uint32_t now){IntegrationRules::expire(state,now);return state.view;}
uint32_t Integrations::generation(){return state.view.generation;}
bool Integrations::apply(JsonObjectConst req,uint32_t now,String& err){
  auto act=req["action"].as<JsonString>();
  if(req["action"].is<const char*>()&&act.size()==4&&!memcmp(act.c_str(),"mqtt",4)){
    IntegrationRules::Broker next;String password;bool update;
    if(!ready||!IntegrationRules::broker(req,cfg,next,password,update)){err=XC_FLASH("Некорректный MQTT");return false;}
    if(next.enabled&&!validPeer(next.host)){err=XC_FLASH("MQTT: нужен IP брокера в той же локальной подсети");return false;}
    if(!update)password=configManager.secure.get("mqtt_password","");
    if(!next.username[0]&&!password.isEmpty()){err=XC_FLASH("MQTT: для пароля нужно указать пользователя");return false;}
    if(!persist(next,password,update)){err=XC_FLASH("Не удалось сохранить MQTT");return false;}
    disconnect(now,false);cfg=next;retryAt=now;failedAttempts=0;return true;
  }
  if(req.containsKey("token")||!IntegrationRules::command(req,state,now)){err=XC_FLASH("Некорректная интеграция");return false;}
  return true;
}
void Integrations::json(JsonObject out,uint32_t now){IntegrationRules::expire(state,now);IntegrationRules::stateJson(state,out,now);
  auto m=out["mqtt"].to<JsonObject>();m["enabled"]=cfg.enabled;m["connected"]=phase==3&&client.connected();m["host"]=cfg.host;m["port"]=cfg.port;m["topic"]=cfg.topic;m["username"]=cfg.username;m["passwordSet"]=!configManager.secure.get("mqtt_password","").isEmpty();m["requiresToken"]=OptionalAuth::enabled();
}
void Integrations::update(uint32_t now,bool networkReady){
  IntegrationRules::expire(state,now);
  // Avoid TCP buffers during OTA/media/TLS weather, never reconnect rapidly.
  if(!ready||!cfg.enabled||!networkReady||!validPeer(cfg.host)||ESP.getFreeHeap()<(phase?12000u:18000u)||(!phase&&ESP.getMaxFreeBlockSize()<8000u)){if(phase||parser)disconnect(now,false);return;}
  if(!phase){if((int32_t)(now-retryAt)<0)return;
    parser=new(std::nothrow) MqttWire::Parser();if(!parser){disconnect(now);return;}
    IPAddress ip;if(!ip.fromString(cfg.host)){disconnect(now);return;}client.setTimeout(150);
    if(!client.connect(ip,cfg.port)){disconnect(now);return;}
    if(ESP.getFreeHeap()<12000u||ESP.getMaxFreeBlockSize()<2048u){disconnect(now,false);return;}
    snprintf(commandTopic,sizeof commandTopic,"%s/set",cfg.topic);
    char id[18];snprintf(id,sizeof id,"xcodeon-%06x",unsigned(ESP.getChipId()));
    uint8_t b[160];auto password=configManager.secure.get("mqtt_password","");auto n=MqttWire::connect(b,sizeof b,id,cfg.username,password.c_str());
    if(!send(b,n)){disconnect(now);return;}phase=1;packetDeadline=now+2000;return;
  }
  if(!client.connected()||(phase<3&&(int32_t)(now-packetDeadline)>=0)||(awaitingPing&&(int32_t)(now-pingDeadline)>=0)||(partial&&(int32_t)(now-rxDeadline)>=0)){disconnect(now);return;}
  // At most 512 bytes per loop; bounded partial-packet deadline prevents a
  // broker from holding RAM forever or starving the display/event loop.
  for(unsigned i=0;i<512&&parser&&client.available();++i){int b=client.read();if(b<0)break;
    if(!partial){partial=true;rxDeadline=now+2000;}
    int r=parser->feed(uint8_t(b));if(r<0){disconnect(now);return;}if(r==1){partial=false;handleFrame(parser->frame,now);}}
  if(phase==3&&!awaitingPing&&(int32_t)(now-pingAt)>=0){const uint8_t ping[]={0xc0,0};if(!send(ping,sizeof ping)){disconnect(now);return;}awaitingPing=true;pingDeadline=now+3000;pingAt=now+20000;}
}
