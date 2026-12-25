#include "app/WeatherWire.h"
#include "app/WeatherExtras.h"
#include "app/WeatherParsing.h"
#include <ArduinoJson.h>
#include <iostream>
#include <string>
#include <cstdlib>
struct Clock{uint32_t t=0;bool live=true;uint32_t now(){return t;}bool online(){return live;}void idle(){++t;}};
struct Client {Clock& clock;std::string bytes;size_t pos=0;unsigned drip=0;bool stall=false;uint32_t disconnectAt=0;
 int available(){return pos<bytes.size()&&(!drip||clock.t>=pos*drip);}
 int read(){if(pos>=bytes.size())return -1;return uint8_t(bytes[pos++]);}
 bool connected(){return (stall||pos<bytes.size())&&(!disconnectAt||clock.t<disconnectAt);}
};
unsigned total=0;void check(bool pass,const char* title){std::cout<<(pass?"PASS ":"FAIL ")<<title<<'\n';if(!pass)exit(1);++total;}
bool parse(const std::string& response,uint32_t& spent,JsonDocument* out=nullptr,unsigned drip=0,bool stall=false,uint32_t disconnectAt=0){
 Clock t;Client c{t,response,0,drip,stall,disconnectAt};WeatherWire::Reader<Client,Clock> in(c,t);WeatherWire::Response headers;
 char line[WeatherWire::maxLine+1];bool ok=WeatherWire::headers(in,headers,line)&&headers.status==200&&headers.length!=0;
 if(ok){in.beginBody(headers.length,headers.chunked);JsonDocument local;auto& d=out?*out:local;ok=!deserializeJson(d,in)&&in.finish()&&!d.overflowed();}
 spent=t.t;return ok;
}
int main(){
 uint32_t spent;JsonDocument doc;
 const std::string body=R"({"current":{"temperature_2m":12.5,"weather_code":61,"relative_humidity_2m":72},"daily":{"time":["2026-12-25"],"weather_code":[61],"temperature_2m_max":[15],"temperature_2m_min":[10]},"utc_offset_seconds":10800})";
 const std::string prefix="HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n";
 const std::string response=prefix+"Content-Length: "+std::to_string(body.size())+"\r\n\r\n"+body;
 check(parse(response,spent,&doc)&&spent==0,"actual response headers and custom reader deserialize JSON");
 WeatherData weather;check(WeatherParsing::meteo(doc.as<JsonObjectConst>(),weather)&&weather.temp==12.5f&&weather.humidity==72,"response reaches production weather parser");
 check(parse(prefix+"\r\n"+body,spent),"HTTP/1.0-style close-delimited response");
 check(parse(prefix+"content-length: "+std::to_string(body.size())+"\r\n\r\n"+body,spent),"case insensitive header");
 check(!parse(prefix+"Content-Length: 1\r\nContent-Length: 2\r\n\r\n{}",spent),"contradictory duplicate lengths denied");
 check(!parse(prefix+"Content-Length: 16385\r\n\r\n{}",spent),"oversize body declared denied");
 check(parse(prefix+"Transfer-Encoding: chunked\r\n\r\n1\r\n{\r\n1\r\n}\r\n0\r\n\r\n",spent),"valid chunked JSON response");
 check(!parse(prefix+"Transfer-Encoding: chunked\r\nContent-Length: 2\r\n\r\n{}",spent),"conflicting chunked and length rejected");
 check(!parse(prefix+"Transfer-Encoding: chunked\r\n\r\nXYZ\r\n{}",spent),"invalid chunk size rejected");
 check(!parse(prefix+"Transfer-Encoding: chunked\r\n\r\n4001\r\n{}",spent),"oversize chunk rejected");
 check(!parse(prefix+"Content-Encoding: gzip\r\n\r\n{}",spent),"unexpected compression rejected");
 check(!parse(prefix+"Content-Length: 0\r\n\r\n",spent),"empty body rejected");
 check(!parse(prefix+"Content-Length: 1\r\n\r\n{}",spent),"bounded body parser refuses data beyond declared length");
 check(!parse(prefix+"Content-Length: 3\r\n\r\n{}",spent),"truncated declared length denied even when JSON complete");
 check(!parse(prefix+"Transfer-Encoding: chunked\r\n\r\n2\r\n{}\r\n",spent),"truncated final chunk denied even when JSON complete");
 check(!parse(prefix+"Content-Length: 3\r\n\r\n{}x",spent),"garbage after valid JSON denied");
 check(!parse(prefix+"X-Huge: "+std::string(400,'a')+"\r\n\r\n{}",spent),"oversized header line denied");
 std::string huge=prefix;for(int i=0;i<30;i++)huge+="X-Other: "+std::string(80,'a')+"\r\n";
 check(!parse(huge+"\r\n{}",spent),"oversized aggregate header denied");
 check(!parse("HTTP/1.1 302 Found\r\nLocation: https://bad.test/\r\n\r\n{}",spent),"redirect not followed");
 check(!parse("HTTP/1.1 429 Too Many Requests\r\n\r\n{}",spent),"rate limited response denied");
 check(!parse("",spent,nullptr,0,true)&&spent==WeatherWire::httpMs,"silent server timeout exact");
 check(!parse(response,spent,nullptr,40,true)&&spent==WeatherWire::httpMs,"slow trickle cannot reset absolute deadline");
 check(parse(response,spent,nullptr,3,true)&&spent<WeatherWire::httpMs,"fragmented responsive peer succeeds");
 check(!parse(prefix+"\r\n"+std::string("{\"current\":"),spent,nullptr,0,true,50)&&spent<WeatherWire::httpMs,"dropped TCP exits promptly");
 check(!parse(prefix+"\r\n"+std::string(WeatherWire::maxBody+10,' '),spent),"undeclared oversize body fails closed");
 Clock wrap;wrap.t=UINT32_MAX-1000;Client stalled{wrap,"",0,0,true};WeatherWire::Reader<Client,Clock> reader(stalled,wrap);
 check(reader.read()<0&&reader.failed()&&wrap.t==uint32_t(UINT32_MAX-1000+WeatherWire::httpMs),"deadline survives millis rollover");
 check(WeatherWire::retryDelay(0,false)==120000&&WeatherWire::retryDelay(1,false)==240000&&WeatherWire::retryDelay(4,false)==1920000&&WeatherWire::retryDelay(255,false)==1920000,"bounded exponential weather backoff");
 check(WeatherWire::retryDelay(4,true)==30000,"memory pressure short retry without network");
 check(WeatherWire::bufferSize(18499,10000)==0&&WeatherWire::bufferSize(25000,6400)==0,"heap and fragmentation jointly gate TLS");
 check(WeatherWire::bufferSize(23500,7000)==4096&&WeatherWire::bufferSize(28000,10000)==8192&&WeatherWire::bufferSize(36000,18000)==16384,"TLS buffer policy admits fitting sizes");
 check(WeatherWire::bufferSize(18500,7000)==0&&WeatherWire::bufferSize(27500,18000)==8192,"old fatal gates cannot choose impossible TLS allocations");
 check(WeatherWire::bufferSize(15000,6000,true)==0&&WeatherWire::bufferSize(16000,6000,true)==4096,"post-TCP gate measured separately");
 check(WeatherWire::splitBufferSize(20275,16998,19000,18000)==16384,"reported 19.8 KiB DRAM with healthy secondary heap admits full TLS RX");
 check(WeatherWire::splitBufferSize(20275,16998,16200,15900)==8192,"secondary heap fits 8KiB but not full record");
 check(WeatherWire::splitBufferSize(20275,16998,7000,6000)==4096,"secondary heap chooses smaller bounded record");
 check(!WeatherWire::splitBufferSize(20275,16998,4000,4000),"no secondary buffer capacity refuses without DRAM fallback");
 check(!WeatherWire::splitBufferSize(18203,16998,19000,18000)&&WeatherWire::splitBufferSize(18204,6500,19000,18000)==16384,"full DRAM reserve retained at exact boundary");
 check(!WeatherWire::splitBufferSize(10703,16000,19000,18000,true)&&WeatherWire::splitBufferSize(10704,4500,19000,18000,true)==16384,"separate post-TCP DRAM budget boundary");
 check(!WeatherWire::splitBufferSize(20275,6499,19000,18000)&&!WeatherWire::splitBufferSize(20275,16998,19000,4000),"both heaps fragmentation independently gated");

 // Invalid JSON strings and numeric ranges from a remote peer are not
 // allowed to enter the display/cached weather state.
 auto invalidCity=[](const char* json){JsonDocument d;deserializeJson(d,json);float a=0,b=0;String name;return !WeatherParsing::coordinates(d.as<JsonObjectConst>(),a,b,name);};
 check(invalidCity(R"({"results":[{"latitude":1,"longitude":2,"name":"Bad\u0000Text"}]})"),"embedded NUL city rejected");
 check(invalidCity(R"({"results":[{"latitude":1,"longitude":2,"name":"Bad\nText"}]})"),"control characters in city rejected");
 std::string badName=R"({"results":[{"latitude":1,"longitude":2,"name":")"+std::string(81,'x')+R"("}]})";
 check(invalidCity(badName.c_str()),"oversize city rejected");
 JsonDocument bad;deserializeJson(bad,R"({"current":{"temperature_2m":12,"weather_code":2147483647,"relative_humidity_2m":50}})");
 WeatherData invalid;check(!WeatherParsing::meteo(bad.as<JsonObjectConst>(),invalid),"remote weather condition out of range denied");
 deserializeJson(bad,R"({"current":{"temperature_2m":12,"weather_code":61,"relative_humidity_2m":50},"daily":{"time":["2026-12-25"],"weather_code":[61],"temperature_2m_max":[15],"temperature_2m_min":[200]}})");
 check(WeatherParsing::meteo(bad.as<JsonObjectConst>(),invalid)&&invalid.forecastCount==0,"invalid forecast minima not rendered");
 check(parse(response,spent),"next valid request recovers without retained transport state");
 std::cout<<total<<" PASS / 0 FAIL\n";
}
