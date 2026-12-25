#include "app/WeatherParsing.h"
#include <iostream>
#include <cassert>
int total=0;
void check(bool value,const char* name){++total;if(!value){std::cerr<<"FAIL "<<name<<"\n";std::exit(1);}std::cout<<"PASS "<<name<<"\n";}
int main(){
 JsonDocument d;WeatherData w;float lat,lon;String city;
 assert(!deserializeJson(d,R"({"results":[{"latitude":55.75,"longitude":37.62,"name":"Москва"}]})"));
 check(WeatherParsing::coordinates(d.as<JsonObjectConst>(),lat,lon,city),"valid city geocode");
 check(city=="Москва"&&lat>55&&lon>37,"Cyrillic and coordinates preserved");
 assert(!deserializeJson(d,R"({"results":[{"latitude":999,"longitude":37,"name":"bad"}]})"));
 check(!WeatherParsing::coordinates(d.as<JsonObjectConst>(),lat,lon,city),"invalid coordinates rejected");
 assert(!deserializeJson(d,R"({"utc_offset_seconds":10800,"current":{"temperature_2m":-7.5,"relative_humidity_2m":80,"weather_code":71},"daily":{"time":["2026-12-25","2026-12-26","2026-12-27"],"temperature_2m_max":[-3,-2,0],"temperature_2m_min":[-9,-8,-4],"weather_code":[71,3,1]}})"));
 check(WeatherParsing::meteo(d.as<JsonObjectConst>(),w),"valid Open-Meteo sample");
 check(w.temp==-7.5&&w.humidity==80&&w.description=="Снег","negative temperature and Russian weather");
 check(w.forecastCount==3&&w.forecast[0].minTemp==-9&&w.forecast[2].temp==0,"3-day min/max accepts integer");
 check(w.forecast[0].day=="Пт"&&w.forecast[2].day=="Вс","Russian days accurate");
 check(w.timezoneAvailable&&w.timezoneMinutes==180,"automatic UTC+3");
 d["current"]["relative_humidity_2m"]=150;
 check(!WeatherParsing::meteo(d.as<JsonObjectConst>(),w),"reject humidity outside range");
 d.clear();assert(!deserializeJson(d,R"({"name":"Москва","timezone":10800,"main":{"temp":-12,"humidity":77},"weather":[{"id":601}]})"));
 check(WeatherParsing::openWeatherCurrent(d.as<JsonObjectConst>(),w),"valid keyed weather");
 check(w.temp==-12&&w.code==71&&w.city=="Москва","keyed values converted to WMO");
 d["main"].remove("temp");
 check(!WeatherParsing::openWeatherCurrent(d.as<JsonObjectConst>(),w),"reject missing keyed temperature");
 d.clear();assert(!deserializeJson(d,R"({"city":{"timezone":0},"list":[{"dt":1798156800,"main":{"temp_min":-7,"temp_max":-2},"weather":[{"id":601}]},{"dt":1798167600,"main":{"temp_min":-8,"temp_max":0},"weather":[{"id":800}]},{"dt":1798243200,"main":{"temp_min":-3,"temp_max":3},"weather":[{"id":800}]},{"dt":1798329600,"main":{"temp_min":3,"temp_max":6},"weather":[{"id":802}]}]})"));
 check(WeatherParsing::openWeatherForecast(d.as<JsonObjectConst>(),w),"valid keyed forecast");
 check(w.forecastCount==3&&w.forecast[0].minTemp==-8&&w.forecast[0].temp==0,"aggregate daily minima/maxima");
 check(WeatherParsing::wmoFromOpenWeather(511)==66&&WeatherParsing::wmoFromOpenWeather(211)==95,"ice/thunder WMO mapping");
 std::cout<<total<<" PASS\n";
}
