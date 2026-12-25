#include <limits>
// Actual production JSON integration rules, MQTT codec, weather extras/cache rules.
#include "app/IntegrationRules.h"
#include "app/MqttWire.h"
#include "app/WeatherCache.h"
#include "app/WeatherExtras.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace IntegrationRules;
unsigned total=0;
void check(bool pass,const char* label){std::cout<<(pass?"PASS ":"FAIL ")<<label<<'\n';if(!pass)std::exit(1);++total;}
JsonDocument parse(const char* body){JsonDocument d;assert(!deserializeJson(d,body));return d;}
bool cmd(State& s,const char* j,uint32_t now){auto d=parse(j);return command(d.as<JsonObjectConst>(),s,now);}
using MqttWire::Parser;
int feed(Parser& p,const std::vector<uint8_t>& bytes){int r=0;for(auto b:bytes){r=p.feed(b);if(r<0)break;}return r;}
int main(){
 State s;uint32_t t=0xffffff00u;
 check(cmd(s,R"({"action":"notify","text":"Проверка","ttl":2})",t),"notify UTF-8 bounded expiry");
 check(s.view.generation==1&&remaining(s.notificationUntil,t)==2,"notification generation + TTL wrap");
 expire(s,t+1999);check(*s.view.notification,"notification before expiration");
 expire(s,t+2000);check(!*s.view.notification&&s.view.generation==2,"notification expired across wrap");
 auto g=s.view.generation;check(!cmd(s,R"({"action":"notify","text":"x\u0000y","ttl":1})",0)&&s.view.generation==g,"NUL rejection atomic");
 check(!cmd(s,R"({"action":"notify","text":"a","ttl":901})",0),"oversize TTL rejected");
 check(!cmd(s,R"({"action":"notify","text":"a","ttl":1.5})",0),"fractional TTL rejected");
 check(!cmd(s,R"({"action":"notify","text":"a","ttl":5,"x":0})",0),"unknown keys rejected");
 check(cmd(s,R"({"action":"metric","label":"USD","value":"99.01","ttl":3600})",0)&&!strcmp(s.view.metricValue,"99.01"),"metric card bounded");
 check(cmd(s,R"({"action":"event","title":"Встреча","at":1800000000})",0)&&s.view.eventAt==1800000000u,"calendar UTC event");
 check(!cmd(s,R"({"action":"event","title":"Invalid","at":1})",0),"invalid UTC rejected");
 check(!cmd(s,R"({"action":"metric","label":"USD","value":"","ttl":30})",0),"metric both label and value required");
 check(cmd(s,R"({"action":"clear"})",0),"clear accepts");
 check(cmd(s,R"({"action":"metric","label":"","value":"","ttl":30})",0)&&!*s.view.metricLabel,"clear metric");
 check(cmd(s,R"({"action":"event","title":"","at":0})",0)&&s.view.eventAt==0,"clear event");
 uint32_t ip;check(localIPv4("192.168.4.2",ip)&&ip==0xc0a80402,"numeric private broker");
 for(auto host:{"8.8.8.8","192.168.4.2.evil","192.168.004.2","192.168.4.256","localhost","127.0.0.1"})check(!localIPv4(host,ip),host);
 Broker old,next;String pwd;bool changed=false;
 auto d=parse(R"({"action":"mqtt","enabled":true,"host":"192.168.4.2","topic":"cube/test","username":"u","password":"p","port":1883})");
 check(broker(d.as<JsonObjectConst>(),old,next,pwd,changed)&&changed&&pwd=="p"&&next.enabled,"broker config accepted");
 old=next;d=parse(R"({"action":"mqtt","enabled":false})");check(broker(d.as<JsonObjectConst>(),old,next,pwd,changed)&&!changed&&!next.enabled,"disable broker no password mutation");
 d=parse(R"({"action":"mqtt","enabled":true,"topic":"cube/#"})");check(!broker(d.as<JsonObjectConst>(),old,next,pwd,changed),"wildcard broker topic rejected");
 uint8_t bytes[160];size_t n=MqttWire::connect(bytes,sizeof bytes,"cube","user","pass");check(n>0&&bytes[0]==0x10,"valid CONNECT");
 Parser p;check(feed(p,std::vector<uint8_t>(bytes,bytes+n))==1&&p.frame.body[7]==0xc2,"CONNECT flags username password clean session");
 check(!MqttWire::connect(bytes,sizeof bytes,"cube","","pass"),"password without username invalid");
 n=MqttWire::subscribe(bytes,sizeof bytes,"cube/set");check(feed(p,std::vector<uint8_t>(bytes,bytes+n))==1&&p.frame.type==0x82&&p.frame.body[1]==1,"SUBSCRIBE QOS0");
 std::vector<uint8_t> good={0x30,11,0,8,'c','u','b','e','/','s','e','t','x'};check(feed(p,good)==1,"fragmented PUBLISH parse");
 const uint8_t* payload;size_t len;check(MqttWire::payload(p.frame,"cube/set",payload,len)&&len==1&&*payload=='x',"exact topic live QOS0");
 check(!MqttWire::payload(p.frame,"different",payload,len),"foreign topic denied");
 good[0]=0x31;check(feed(p,good)==1&&!MqttWire::payload(p.frame,"cube/set",payload,len),"retained command denied");
 good[0]=0x32;check(feed(p,good)==1&&!MqttWire::payload(p.frame,"cube/set",payload,len),"non-qos0 denied");
 check(feed(p,{0x30,0xff,0xff})<0,"oversize packet fail closed");p.reset();check(feed(p,{0x30,0x80,0x00})<0,"noncanonical length rejected");
 auto wdoc=parse(R"({"current":{"wind_speed_10m":6.2,"pressure_msl":1030.2},"daily":{"uv_index_max":[0.5],"sunrise":["2026-12-25T08:59"],"sunset":["2026-12-25T16:00"]},"hourly":{"time":["2026-12-25T23:00","2026-12-26T00:00"],"precipitation_probability":[5,3]}})");
 WeatherExtras e;WeatherExtrasRules::parse(wdoc.as<JsonObjectConst>(),e);
 check(e.windTenths==62&&e.pressureTenths==10302&&e.uvTenths==5,"Open-Meteo extended current actual units");
 check(e.sunrise==539&&e.sunset==960&&e.precipStartHour==23&&e.precipCount==2&&e.precip[1]==3,"sun and hourly midnight boundary");
 wdoc["hourly"]["precipitation_probability"][1]=999;WeatherExtrasRules::parse(wdoc.as<JsonObjectConst>(),e);check(e.precipCount==1,"invalid optional precip truncated");
 JsonDocument out;WeatherExtrasRules::toJson(e,out.to<JsonObject>());check(out["sunrise"]=="08:59"&&out["hourPrecip"].size()==1,"web extra JSON fields");
 wdoc.clear();WeatherExtrasRules::parse(wdoc.as<JsonObjectConst>(),e);check(e.windTenths==65535&&e.uvTenths==255&&e.precipCount==0,"missing weather extras safely omitted");
 Settings settings;settings.city="Москва";settings.country="RU";WeatherData w;w.available=true;w.temp=-3.1;w.humidity=70;w.code=3;w.city="Москва";w.updated=1798188000;
 WeatherCache::Record record{};check(WeatherCache::pack(settings,w,record)&&WeatherCache::valid(record),"bounded weather record");
 WeatherData restored;check(WeatherCache::decode(record,settings,0,restored)&&restored.available&&restored.stale&&!restored.timezoneAvailable&&restored.forecastCount==0,"offline cache restored stale no fabricated timezone/forecast");
 check(!WeatherCache::decode(record,settings,1798188000+8*86400,restored),"stale cache >7d rejected");
 Settings other=settings;other.city="Париж";check(!WeatherCache::decode(record,other,0,restored),"location mismatch rejected");
 auto rehash=[](WeatherCache::Record& r){auto p=reinterpret_cast<const uint8_t*>(&r);uint32_t h=2166136261u;for(size_t i=0;i<offsetof(WeatherCache::Record,checksum);++i){h^=p[i];h*=16777619u;}r.checksum=h;};
 auto malformed=record;malformed.displayCity[0]=char(0xff);rehash(malformed);check(!WeatherCache::valid(malformed),"invalid UTF-8 cache rejected even with matching checksum");
 malformed=record;malformed.extra.precipCount=13;rehash(malformed);check(!WeatherCache::valid(malformed),"out-of-bounds precip count in cache rejected with matching checksum");
 malformed=record;malformed.extra.precipCount=1;malformed.extra.precipStartHour=1;malformed.extra.precip[0]=255;rehash(malformed);check(!WeatherCache::valid(malformed),"invalid precip percentage cache rejected with matching checksum");
 malformed=record;malformed.temp=std::numeric_limits<float>::quiet_NaN();rehash(malformed);check(!WeatherCache::valid(malformed),"NaN cache denied with matching checksum");
 WeatherExtras damaged;damaged.precipCount=255;damaged.precipStartHour=1;damaged.precip[0]=100;damaged.precip[1]=255;JsonDocument safeJson;
 WeatherExtrasRules::toJson(damaged,safeJson.to<JsonObject>());check(safeJson["hourPrecip"].size()==1,"JSON transport clamps corrupt optional values");
 record.temp=12;check(!WeatherCache::valid(record),"corrupt cache digest rejected");
 std::cout<<total<<" PASS / 0 FAIL\n";
}
