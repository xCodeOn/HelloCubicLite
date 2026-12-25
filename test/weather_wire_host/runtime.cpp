#include "app/Weather.h"
#include "app/WeatherWire.h"
#include "LittleFS.h"
#include "ESP8266WiFi.h"
#include <fstream>
#include <iostream>
#include <cstring>
#include <iterator>
unsigned total=0;void check(bool pass,const char* title){std::cout<<(pass?"PASS ":"FAIL ")<<title<<'\n';if(!pass)exit(1);++total;}
std::string reply(const std::string& payload){return "HTTP/1.1 200 OK\r\nContent-Length: "+std::to_string(payload.size())+"\r\n\r\n"+payload;}
int main(){
 std::ifstream cert("data/certs.ar",std::ios::binary);LittleFS.files["/certs.ar"]={std::istreambuf_iterator<char>(cert),{}};
 Settings s;s.city="Москва";s.country="RU";s.weatherInterval=5;
 // Exercise exact production public entry point and cache, not only helper.
 net.dnsOk=false;Weather::update(s);check(net.dnsCalls==0&&net.ctor==0,"settings change only queues weather, no immediate TLS");fakeMillis=1999;Weather::update(s);check(net.dnsCalls==0,"2-second transition boundary");fakeMillis=2000;Weather::update(s);
 check(net.dnsCalls==1&&net.dnsTimeout==WeatherWire::dnsMs&&net.tcpCalls==0,"actual weather DNS failure bounded before TCP");
 fakeMillis=121999;Weather::update(s);check(net.dnsCalls==1,"weather retry not before 120 s");
 fakeMillis=122000;Weather::update(s);check(net.dnsCalls==2,"first retry following DNS failure");
 fakeMillis=361999;Weather::update(s);check(net.dnsCalls==2,"second DNS retry backs off to 240 s");
 net.dnsOk=true;fakeMillis=362000;net.tlsOk=false;Weather::update(s);
 check(net.tcpCalls==1&&net.tlsCalls==1&&net.tcpTimeout==WeatherWire::tcpMs&&net.tlsTimeout==WeatherWire::tlsMs&&!net.alive,"TLS failure releases socket, separate timeout values");
 fakeMillis=842000;net.tlsOk=true;
 net.replies.push_back(reply(R"({"results":[{"latitude":55.75,"longitude":37.61,"name":"Москва","country_code":"RU"}]})"));
 Weather::update(s);check(net.lastHost=="geocoding-api.open-meteo.com"&&net.lastRequest.find("GET /v1/search?")==0&&net.lastRequest.find("Host: geocoding-api.open-meteo.com")!=std::string::npos&&!net.alive,"geocode recovers with actual request hostname and SNI");
 fakeMillis=843000;
 net.replies.push_back(reply(R"({"current":{"temperature_2m":12.5,"weather_code":61,"relative_humidity_2m":72},"daily":{"time":["2026-12-25"],"weather_code":[61],"temperature_2m_max":[15],"temperature_2m_min":[10]},"utc_offset_seconds":10800})"));
 Weather::update(s);check(Weather::data().available&&!Weather::data().stale&&Weather::data().temp==12.5f&&net.lastRequest.find("GET /v1/forecast?")==0&&!net.alive,"actual forecast updates following geocode and closes TLS");
 check(LittleFS.files.count("/weather.cache"),"last valid weather cached");
 fakeMillis+=300000;net.replies.push_back("");net.stalled=true;
 auto start=fakeMillis;Weather::update(s);check(fakeMillis-start==WeatherWire::httpMs&&!net.alive&&Weather::data().stale&&Weather::data().temp==12.5f,"silent HTTP fails by deadline, cached value retained stale");
 auto dns=net.dnsCalls;fakeMillis+=119999;Weather::update(s);check(net.dnsCalls==dns,"HTTP retry backoff honored");
 fakeMillis++;ESP.heap=10000;ESP.largest=10000;Weather::update(s);check(net.dnsCalls==dns&&!net.alive,"memory pressure defers before DNS");
 fakeMillis+=30000;ESP.heap=30000;ESP.largest=30000;net.stalled=false;
 net.replies.push_back(reply(R"({"current":{"temperature_2m":13,"weather_code":1,"relative_humidity_2m":65},"daily":{"time":["2026-12-25"],"weather_code":[1],"temperature_2m_max":[15],"temperature_2m_min":[10]},"utc_offset_seconds":10800})"));
 Weather::update(s);check(Weather::data().available&&!Weather::data().stale&&Weather::data().temp==13&&!net.alive,"valid forecast automatically recovers after pressure");
 // At next scheduled attempt force stack shortage and a TCP heap collapse.
 fakeMillis+=300000;ESP.stack=1800;auto beforeCtor=net.ctor;auto beforeDns=net.dnsCalls;Weather::update(s);
 check(net.dnsCalls==beforeDns&&net.ctor==beforeCtor&&Weather::data().stale,"low CONT stack avoids any network allocation");
 ESP.stack=4000;fakeMillis+=30000;net.extraTcpCost=14000;auto beforeTls=net.tlsCalls;Weather::update(s);
 check(net.tlsCalls==beforeTls&&!net.alive&&ESP.heap==30000,"TCP heap collapse aborts before SDK TLS allocation, restores heap");
 net.extraTcpCost=0;fakeMillis+=30000;
 net.replies.push_back(reply(R"({"current":{"temperature_2m":13,"weather_code":1,"relative_humidity_2m":65}})"));
 Weather::update(s);check(Weather::data().available&&!Weather::data().stale&&ESP.heap==30000,"after pressure cleanup forecast recovers without leak");
 #ifdef XCODEON_TEST_SPLIT_HEAP
 // Model the user's 19.8 KiB/16.6 KiB measurements after a conservative
 // 1.1 KiB app preparation allowance. Both TLS heaps are restored on exit.
 ESP.heap=19150;ESP.largest=16998;ESP.iram=19000;ESP.iramLargest=18000;
 fakeMillis+=300000;net.replies.push_back(reply(R"({"current":{"temperature_2m":13,"weather_code":1,"relative_humidity_2m":65}})"));
 Weather::update(s);check(Weather::data().available&&!Weather::data().stale&&ESP.heap==19150&&ESP.iram==19000&&net.lastReceive==16384,"reported DRAM budget minus preparation: actual Weather path full TLS RX using secondary heap, no leak");
 fakeMillis+=300000;ESP.iram=3500;ESP.iramLargest=3500;beforeCtor=net.ctor;Weather::update(s);
 check(net.ctor==beforeCtor&&!net.alive&&Weather::data().stale,"secondary heap exhausted: weather defers before TLS constructor");
 fakeMillis+=30000;ESP.iram=19000;ESP.iramLargest=18000;net.replies.push_back(reply(R"({"current":{"temperature_2m":13,"weather_code":1,"relative_humidity_2m":65}})"));
 Weather::update(s);check(Weather::data().available&&!Weather::data().stale&&ESP.heap==19150&&ESP.iram==19000,"secondary heap restores and weather recovers without restart");
#endif
 // Diagnose each exact stage; no secret URL in status.
 fakeMillis+=300000;net.tlsOk=false;net.tlsError=62;Weather::update(s);
 check(Weather::data().status=="TLS: код 62"&&!net.alive&&net.x509Time>1600000000,"certificate error code preserved, explicit NTP time, freed TLS");
 fakeMillis+=120000;net.tlsError=0;net.tlsDelay=WeatherWire::tlsMs;Weather::update(s);
 check(Weather::data().status=="TLS: тайм-аут соединения"&&!net.alive,"TLS timeout distinguished from validation error");
 fakeMillis+=240000;net.tlsDelay=0;net.tlsOk=true;net.tcpOk=false;Weather::update(s);
 check(Weather::data().status=="TCP: порт 443 недоступен"&&!net.alive,"TCP failure distinct, no socket leak");
 fakeMillis+=480000;net.tcpOk=true;net.tlsOk=false;net.tlsError=-1000;Weather::update(s);
 check(Weather::data().status=="TLS: память, повтор через 30 сек"&&!net.alive,"SDK buffer OOM retry identified separately");
 fakeMillis+=30000;net.tlsOk=true;net.tlsError=0;net.writeOk=false;Weather::update(s);
 check(Weather::data().status=="HTTPS: ошибка отправки"&&!net.alive,"write failure distinguished");
 // Refresh sets a bounded 15s coalescing interval and resets failure backoff.
 net.writeOk=true;Weather::refresh();Weather::update(s);fakeMillis+=15000;
 net.replies.push_back("HTTP/1.1 503 Service Unavailable\r\nContent-Length: 0\r\n\r\n");Weather::update(s);
 check(Weather::data().status=="HTTP: код 503"&&!net.alive,"HTTP status visible after successful TLS");
 Weather::refresh();Weather::update(s);fakeMillis+=15000;
 net.replies.push_back(reply("{bad"));Weather::update(s);check(Weather::data().status=="JSON: неполный или неверный ответ"&&!net.alive,"invalid JSON distinct after successful TLS");
 Weather::refresh();Weather::update(s);fakeMillis+=15000;
 net.replies.push_back(reply(R"({"current":{"temperature_2m":13,"weather_code":1,"relative_humidity_2m":65}})"));Weather::update(s);
 check(Weather::data().available&&!Weather::data().stale&&net.lastRequest.find("Accept-Encoding: identity")!=std::string::npos&&!net.alive,"valid forecast recovery after all stage failures and explicit identity encoding");
 net.connection=0;Weather::update(s);check(Weather::data().stale&&Weather::data().temp==13,"WiFi loss retains current weather marked stale");
 std::cout<<total<<" PASS / 0 FAIL\n";
}
