// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/WeatherParsing.h"
#include "app/FlashText.h"
#include <math.h>
namespace WeatherParsing {
namespace {
bool cityText(JsonVariantConst j,String& out){
  if(!j.is<const char*>())return false;
  auto value=j.as<JsonString>();
  if(!value.c_str()||!value.size()||value.size()>80||!Settings::validText(value.c_str(),value.size()))return false;
  out=value.c_str();return out.length()==value.size();
}
bool weatherCode(int c){return c>=-1&&c<=999;}
bool tempRange(float v){return isfinite(v)&&v>=-100&&v<=100;}
bool dateValue(JsonVariantConst j){if(!j.is<const char*>())return false;auto t=j.as<JsonString>();return t.size()==10&&Settings::validDate(t.c_str());}
}

int wmoFromOpenWeather(int code) {
  if(code==800)return 0;
  if(code==801)return 1;
  if(code==802)return 2;
  if(code>=803&&code<=804)return 3;
  if(code>=200&&code<300)return 95;
  if(code>=300&&code<400)return 51;
  if(code==511)return 66;
  if(code>=500&&code<600)return code>=502?65:61;
  if(code>=600&&code<700)return code>=602?75:71;
  if(code>=700&&code<800)return 45;
  return -1;
}
String description(int code){
  if(code==0)return XC_FLASH("Ясно");
  if(code<=2&&code>=1)return XC_FLASH("Переменная облачность");
  if(code==3)return XC_FLASH("Пасмурно");
  if(code>=45&&code<=48)return XC_FLASH("Туман");
  if(code>=51&&code<=57)return XC_FLASH("Морось");
  if(code>=61&&code<=67)return XC_FLASH("Дождь");
  if(code>=71&&code<=77)return XC_FLASH("Снег");
  if(code>=80&&code<=82)return XC_FLASH("Ливень");
  if(code>=85&&code<=86)return XC_FLASH("Снегопад");
  if(code>=95)return XC_FLASH("Гроза");
  return XC_FLASH("Нет данных");
}
static String weekDay(int n){
  switch(n){
    case 0:return XC_FLASH("Вс");case 1:return XC_FLASH("Пн");case 2:return XC_FLASH("Вт");case 3:return XC_FLASH("Ср");case 4:return XC_FLASH("Чт");case 5:return XC_FLASH("Пт");case 6:return XC_FLASH("Сб");default:return "";
  }
}
String dayName(const String& d){
  if(!Settings::validDate(d.c_str()))return "";
  struct tm t{}; t.tm_year=atoi(d.c_str())-1900;t.tm_mon=atoi(d.c_str()+5)-1;t.tm_mday=atoi(d.c_str()+8);
  if(mktime(&t)==(time_t)-1)return "";
  return weekDay(t.tm_wday);
}
bool coordinates(JsonObjectConst root,float& latitude,float& longitude,String& name){
  auto first=root["results"][0];
  if(!first["latitude"].is<float>()||!first["longitude"].is<float>())return false;
  latitude=first["latitude"].as<float>();longitude=first["longitude"].as<float>();
  if(!isfinite(latitude)||!isfinite(longitude)||latitude<-90||latitude>90||longitude<-180||longitude>180)return false;
  return cityText(first["name"],name);
}
bool meteo(JsonObjectConst doc,WeatherData& w){
  auto current=doc["current"];
  if(!current["temperature_2m"].is<float>()||!current["weather_code"].is<int>()||!current["relative_humidity_2m"].is<int>())return false;
  w.temp=current["temperature_2m"].as<float>();w.humidity=current["relative_humidity_2m"].as<int>();
  if(!isfinite(w.temp)||w.temp<-100||w.temp>100||w.humidity<0||w.humidity>100)return false;
  w.code=current["weather_code"].as<int>();if(!weatherCode(w.code))return false;w.description=description(w.code);
  w.forecastCount=0;
  if(doc["utc_offset_seconds"].is<int>()){int offset=doc["utc_offset_seconds"].as<int>()/60;if(offset>=-720&&offset<=840){w.timezoneAvailable=true;w.timezoneMinutes=offset;}}
  for(unsigned i=0;i<3;i++){
    auto day=doc["daily"]["time"][i],temp=doc["daily"]["temperature_2m_max"][i],code=doc["daily"]["weather_code"][i];
    if(!dateValue(day)||!temp.is<float>()||!code.is<int>()||!weatherCode(code.as<int>()))break;
    const float high=temp.as<float>(),low=doc["daily"]["temperature_2m_min"][i]|high;
    if(!tempRange(high)||!tempRange(low)||low>high)break;
    w.forecast[i]={dayName(day.as<const char*>()),high,code.as<int>(),low};w.forecastCount++;
  }
  return true;
}
bool openWeatherCurrent(JsonObjectConst doc,WeatherData& w){
  if(!doc["main"]["temp"].is<float>()||!doc["main"]["humidity"].is<int>()||!doc["weather"][0]["id"].is<int>())return false;
  w.temp=doc["main"]["temp"].as<float>();w.humidity=doc["main"]["humidity"].as<int>();
  if(!isfinite(w.temp)||w.temp<-100||w.temp>100||w.humidity<0||w.humidity>100)return false;
  if(doc["timezone"].is<int>()){int offset=doc["timezone"].as<int>()/60;if(offset>=-720&&offset<=840){w.timezoneAvailable=true;w.timezoneMinutes=offset;}}
  int rawCode=doc["weather"][0]["id"].as<int>();if(!weatherCode(rawCode))return false;
  w.code=wmoFromOpenWeather(rawCode);
  w.description=description(w.code);return cityText(doc["name"],w.city);
}
bool openWeatherForecast(JsonObjectConst doc,WeatherData& w){
    w.forecastCount=0;
    long offset=doc["city"]["timezone"]|0;
    int prev=-1;
    for(auto item:doc["list"].as<JsonArrayConst>()){
      if(!item["dt"].is<time_t>()||offset<-43200||offset>50400)continue;
      int64_t rawStamp=item["dt"].as<time_t>();if(rawStamp<1600000000||rawStamp>2147483647)continue;
      int64_t localStamp=rawStamp+offset;if(localStamp<1600000000||localStamp>2147483647)continue;
      time_t stamp=time_t(localStamp);
      struct tm t{};gmtime_r(&stamp,&t);
      auto temp=item["main"]["temp_max"];auto code=item["weather"][0]["id"];
      if(!temp.is<float>()||!code.is<int>()||!weatherCode(code.as<int>()))continue;
      const float high=temp.as<float>(),low=item["main"]["temp_min"]|high;
      if(!tempRange(high)||!tempRange(low)||low>high)continue;
      if(t.tm_yday!=prev){
        if(w.forecastCount==3)break;
        prev=t.tm_yday;
        w.forecast[w.forecastCount++]={weekDay(t.tm_wday),high,wmoFromOpenWeather(code.as<int>()),low};
      }else{
        auto& current=w.forecast[w.forecastCount-1];
        if(temp.as<float>()>current.temp){current.temp=temp.as<float>();current.code=wmoFromOpenWeather(code.as<int>());}
        if(low<current.minTemp)current.minTemp=low;
      }
    }
  return w.forecastCount>0;
}
}
