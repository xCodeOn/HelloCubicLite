// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/WeatherExtras.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
namespace {
uint16_t clockMinutes(JsonVariantConst j){if(!j.is<const char*>())return 65535;auto s=j.as<JsonString>();auto t=s.c_str();if(!t||s.size()!=16||t[10]!='T'||t[13]!=':'||t[11]<'0'||t[11]>'2'||t[12]<'0'||t[12]>'9'||t[14]<'0'||t[14]>'5'||t[15]<'0'||t[15]>'9')return 65535;int h=(t[11]-'0')*10+t[12]-'0',m=(t[14]-'0')*10+t[15]-'0';return h<24?h*60+m:65535;}
uint16_t tenths(JsonVariantConst j,float lo,float hi){if(!j.is<float>())return 65535;auto v=j.as<float>();if(!isfinite(v)||v<lo||v>hi)return 65535;return uint16_t(v*10+0.5f);}
void clockJson(JsonObject out,const char* key,uint16_t minutes){if(minutes>=1440)return;char t[6];snprintf(t,sizeof t,"%02u:%02u",unsigned(minutes/60),unsigned(minutes%60));out[key]=String(t);}
}
namespace WeatherExtrasRules {
void parse(JsonObjectConst doc,WeatherExtras& e){
  e=WeatherExtras{};auto current=doc["current"];
  e.windTenths=tenths(current["wind_speed_10m"],0,500);e.pressureTenths=tenths(current["pressure_msl"],200,1250);
  auto uv=tenths(doc["daily"]["uv_index_max"][0],0,25);if(uv<255)e.uvTenths=uint8_t(uv);
  e.sunrise=clockMinutes(doc["daily"]["sunrise"][0]);e.sunset=clockMinutes(doc["daily"]["sunset"][0]);
  auto times=doc["hourly"]["time"].as<JsonArrayConst>();auto values=doc["hourly"]["precipitation_probability"].as<JsonArrayConst>();
  uint16_t first=clockMinutes(times[0]);if(first<1440&&first%60==0){e.precipStartHour=first/60;for(unsigned i=0;i<12&&i<values.size()&&i<times.size();i++){
    auto t=clockMinutes(times[i]);auto v=values[i];if(t!=((first+i*60)%1440)||!v.is<int>()||v.as<int>()<0||v.as<int>()>100)break;
    e.precip[e.precipCount++]=uint8_t(v.as<int>());}}
}
void toJson(const WeatherExtras& e,JsonObject o){
  if(e.windTenths!=65535)o["windKph"]=e.windTenths/10.0f;
  if(e.pressureTenths!=65535)o["pressureHpa"]=e.pressureTenths/10.0f;
  if(e.uvTenths!=255)o["uv"]=e.uvTenths/10.0f;
  clockJson(o,"sunrise",e.sunrise);clockJson(o,"sunset",e.sunset);
  if(e.precipCount&&e.precipStartHour<24){
    auto a=o["hourPrecip"].to<JsonArray>();
    for(unsigned i=0;i<e.precipCount&&i<12&&e.precip[i]<=100;i++)a.add(e.precip[i]);
    o["precipStartHour"]=e.precipStartHour;
  }
}
}
