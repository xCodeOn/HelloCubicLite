// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/WeatherCache.h"
#include "app/FlashText.h"
#include "app/WeatherParsing.h"
#include <stddef.h>
#include <string.h>
#include <math.h>
namespace WeatherCache {
namespace {
constexpr uint32_t magic=0x31574358; // XCW1
uint32_t checksum(const Record& r){const auto* p=reinterpret_cast<const uint8_t*>(&r);uint32_t h=2166136261u;for(size_t i=0;i<offsetof(Record,checksum);i++){h^=p[i];h*=16777619u;}return h;}
bool copy(char* dst,size_t cap,const String& v){if(v.length()>=cap||!Settings::validText(v.c_str(),v.length()))return false;memcpy(dst,v.c_str(),v.length()+1);return true;}
bool validText(const char* p,size_t cap){size_t n=0;while(n<cap&&p[n])n++;return n<cap&&Settings::validText(p,n);}
bool temp(float f){return isfinite(f)&&f>=-100&&f<=100;}
bool code(int c){return c>=-1&&c<=999;}
bool extras(const WeatherExtras& e){if((e.windTenths!=65535&&e.windTenths>5000)||(e.pressureTenths!=65535&&(e.pressureTenths<2000||e.pressureTenths>12500))||(e.uvTenths!=255&&e.uvTenths>250)||(e.sunrise!=65535&&e.sunrise>=1440)||(e.sunset!=65535&&e.sunset>=1440)||e.precipCount>12||(e.precipCount&&e.precipStartHour>=24))return false;for(unsigned i=0;i<e.precipCount;i++)if(e.precip[i]>100)return false;return true;}
}
bool valid(const Record& r){
  if(r.magic!=magic||r.updated<1600000000u||r.updated>2147483647u||r.keyed>1||r.forecastCount>3||r.humidity<0||r.humidity>100||!temp(r.temp)||!code(r.code)||!validText(r.requestedCity,sizeof r.requestedCity)||!validText(r.country,sizeof r.country)||!validText(r.displayCity,sizeof r.displayCity)||!extras(r.extra)||r.checksum!=checksum(r))return false;
  for(unsigned i=0;i<r.forecastCount;i++){const auto& d=r.day[i];if(!validText(d.name,sizeof d.name)||!temp(d.temp)||!temp(d.minTemp)||d.minTemp>d.temp||!code(d.code))return false;}
  return true;
}
bool pack(const Settings& s,const WeatherData& w,Record& r){
  // Record is zeroed including compiler padding before hashing.
  memset(&r,0,sizeof r);if(!w.available||w.stale||w.updated<1600000000ll||w.updated>2147483647ll||w.forecastCount>3||!temp(w.temp)||w.humidity<0||w.humidity>100||!code(w.code))return false;
  r.magic=magic;r.updated=uint32_t(w.updated);r.keyed=!s.weatherKey.isEmpty();r.cityId=s.cityId;r.temp=w.temp;r.humidity=w.humidity;r.code=w.code;r.forecastCount=w.forecastCount;
  if(!copy(r.requestedCity,sizeof r.requestedCity,s.city)||!copy(r.country,sizeof r.country,s.country)||!copy(r.displayCity,sizeof r.displayCity,w.city))return false;
  for(unsigned i=0;i<w.forecastCount;i++){auto& d=r.day[i];auto& f=w.forecast[i];if(!copy(d.name,sizeof d.name,f.day)||!code(f.code))return false;d.temp=f.temp;d.minTemp=f.minTemp;d.code=f.code;}
  // Non-current hourly/daily extended readings aren't safe to show after restart.
  r.extra=WeatherExtras{};r.checksum=checksum(r);return valid(r);
}
bool decode(const Record& r,const Settings& s,uint32_t now,WeatherData& out){
  if(!valid(r)||r.keyed!=!s.weatherKey.isEmpty()||r.cityId!=s.cityId||s.city!=r.requestedCity||s.country!=r.country)return false;
  if(now>=1600000000u&&(now<r.updated||now-r.updated>7*86400u))return false;
  WeatherData w;w.available=true;w.stale=true;w.generation=out.generation+1;w.updated=r.updated;w.temp=r.temp;w.humidity=r.humidity;w.code=r.code;w.description=WeatherParsing::description(r.code);w.city=r.displayCity;w.status=XC_FLASH("Сохранённая погода");
  // A stale local timezone may be wrong after DST, and previous forecast
  // day labels are misleading. Restore only last known conditions.
  out=w;return true;
}
}
