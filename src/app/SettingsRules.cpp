// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/Settings.h"
#include "app/WidgetLayoutJson.h"
#include <cstring>
const char* const Settings::themes[Settings::themeCount] = {"weather","album","clock1","clock2","clock3","countdown","simple","orbit","minimal","dynamic","timer","flip","world","widgets","calendar"};

uint8_t Settings::themeIndex(const String& key) {
  for (uint8_t i=0;i<themeCount;i++) if (key == themes[i]) return i;
  return 255;
}

static bool colorValid(const String& v) {
  if(v.length()!=7 || v[0]!='#') return false;
  for(unsigned i=1;i<7;i++) {
    auto c=v[i]; if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F'))) return false;
  }
  return true;
}

bool Settings::validDate(const char* d) {
  if(!d || strlen(d)!=10 || d[4]!='-' || d[7]!='-') return false;
  for(size_t i=0;i<10;i++) if(i!=4&&i!=7&&(d[i]<'0'||d[i]>'9')) return false;
  const int year=atoi(d), month=atoi(d+5), day=atoi(d+8);
  if(year<1970 || year>2099 || month<1 || month>12) return false;
  const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
  return day>=1 && day<=days[month-1]+(month==2 && (year%4==0 && (year%100!=0 || year%400==0)));
}

bool Settings::validText(const char* raw,size_t n){
  if(!raw) return false;
  // UTF-8 scalar values only; no embedded NUL or C0 controls.
  for(size_t i=0;i<n;){
    const uint8_t c=raw[i++];
    if(c<0x20||c==0x7f)return false;
    if(c<0x80)continue;
    int count=0;uint32_t cp=0,minValue=0;
    if(c>=0xc2&&c<=0xdf){count=1;cp=c&0x1f;minValue=0x80;}
    else if(c>=0xe0&&c<=0xef){count=2;cp=c&0x0f;minValue=0x800;}
    else if(c>=0xf0&&c<=0xf4){count=3;cp=c&0x07;minValue=0x10000;}
    else return false;
    if(i+count>n)return false;
    while(count--){uint8_t v=raw[i++];if((v&0xc0)!=0x80)return false;cp=(cp<<6)|(v&0x3f);}
    if(cp<minValue||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return false;
  }
  return true;
}
bool Settings::textMatches(const Settings& o) const {
  return theme==o.theme&&city==o.city&&country==o.country&&weatherKey==o.weatherKey&&
    countdownDate==o.countdownDate&&countdownLabel==o.countdownLabel&&accent==o.accent&&
    hourColor==o.hourColor&&minuteColor==o.minuteColor&&secondColor==o.secondColor&&
    dateFormat==o.dateFormat&&clockFont==o.clockFont&&palette==o.palette&&cardStyle==o.cardStyle&&
    weatherLook==o.weatherLook&&clockTitle==o.clockTitle&&weatherMedia==o.weatherMedia&&
    worldLabel==o.worldLabel&&photoTransition==o.photoTransition;
}
bool Settings::apply(JsonObjectConst o, String& err) {
  auto bad=[&](const char* k){err=String("Некорректная настройка: ")+k;return false;};
  auto str=[&](const char* k,String& x,size_t maxlen){
    if(!o.containsKey(k)) return true;
    if(!o[k].is<const char*>()) return false;
    const auto j=o[k].as<JsonString>();
    if(j.size()>maxlen||!validText(j.c_str(),j.size()))return false;
    x=j.c_str(); return x.length()==j.size()&&strcmp(x.c_str(),j.c_str())==0;
  };
  auto num=[&](const char* k,auto& x,long lo,long hi){
    if(!o.containsKey(k)) return true;
    if(!o[k].is<long>()) return false;
    long n=o[k].as<long>(); if(n<lo||n>hi) return false; x=n;return true;
  };
  auto flag=[&](const char* k,bool& x) {
    if(!o.containsKey(k))return true;
    if(!o[k].is<bool>())return false;
    x=o[k].as<bool>(); return true;
  };
  if(!str("theme",theme,16)||themeIndex(theme)==255)return bad("theme");
  if(!num("brightness",brightness,0,100))return bad("brightness");
  if(!num("timezone",timezone,-720,840))return bad("timezone");
  if(!flag("timezoneAuto",timezoneAuto))return bad("timezoneAuto");
  if(!flag("hour24",hour24))return bad("hour24");
  if(!flag("celsius",celsius))return bad("celsius");
  if(!str("city",city,80))return bad("city");
  if(!str("country",country,2)||(country.length()!=0&&country.length()!=2))return bad("country");
  country.toUpperCase();
  for(unsigned i=0;i<country.length();i++) if(country[i]<'A'||country[i]>'Z')return bad("country");
  if(!num("cityId",cityId,0,999999999))return bad("cityId");
  if(!str("weatherKey",weatherKey,96))return bad("weatherKey");
  for(unsigned i=0;i<weatherKey.length();i++) {
    char c=weatherKey[i]; if(!isAlphaNumeric(c)&&c!='-'&&c!='_')return bad("weatherKey");
  }
  if(!str("countdownDate",countdownDate,10)||!validDate(countdownDate.c_str()))return bad("countdownDate");
  if(!str("countdownLabel",countdownLabel,28))return bad("countdownLabel");
  if(!flag("autoSwitch",autoSwitch))return bad("autoSwitch");
  if(!num("photoSeconds",photoSeconds,1,3600))return bad("photoSeconds");
  if(!flag("nightEnabled",nightEnabled))return bad("nightEnabled");
  if(!num("nightStart",nightStart,0,1439))return bad("nightStart");
  if(!num("nightEnd",nightEnd,0,1439))return bad("nightEnd");
  if(!num("nightBrightness",nightBrightness,0,100))return bad("nightBrightness");
  if(!str("accent",accent,7)||!colorValid(accent))return bad("accent");
  if(!str("hourColor",hourColor,7)||!colorValid(hourColor))return bad("hourColor");
  if(!str("minuteColor",minuteColor,7)||!colorValid(minuteColor))return bad("minuteColor");
  if(!str("secondColor",secondColor,7)||!colorValid(secondColor))return bad("secondColor");
  if(!str("dateFormat",dateFormat,3)||(dateFormat!="DMY"&&dateFormat!="MDY"&&dateFormat!="ISO"))return bad("dateFormat");
  if(!flag("blinkColon",blinkColon))return bad("blinkColon");
  if(!str("clockFont",clockFont,12)||(clockFont!="modern"&&clockFont!="digital"&&clockFont!="thin"&&clockFont!="bold"))return bad("clockFont");
  if(!flag("themeAutoSwitch",themeAutoSwitch))return bad("themeAutoSwitch");
  if(!num("themeInterval",themeInterval,5,3600))return bad("themeInterval");
  if(!flag("animationEnabled",animationEnabled))return bad("animationEnabled");
  if(!num("animationSpeed",animationSpeed,1,3))return bad("animationSpeed");
  if(!flag("showSeconds",showSeconds))return bad("showSeconds");
  if(!flag("showDate",showDate))return bad("showDate");
  if(!flag("showForecast",showForecast))return bad("showForecast");
  if(!str("palette",palette,8)||(palette!="graphite"&&palette!="black"&&palette!="navy"&&palette!="warm"))return bad("palette");
  if(!str("cardStyle",cardStyle,7)||(cardStyle!="rounded"&&cardStyle!="square"&&cardStyle!="outline"))return bad("cardStyle");
  if(!str("weatherLook",weatherLook,7)||(weatherLook!="outline"&&weatherLook!="filled"))return bad("weatherLook");
  if(!num("clockScale",clockScale,85,110))return bad("clockScale");
  if(!flag("showHumidity",showHumidity))return bad("showHumidity");
  if(!flag("showWeatherIcon",showWeatherIcon))return bad("showWeatherIcon");
  if(!str("clockTitle",clockTitle,24))return bad("clockTitle");
  if(!num("weatherInterval",weatherInterval,20,180))return bad("weatherInterval");
  if(!flag("screenSleep",screenSleep))return bad("screenSleep");
  if(!num("timerMin",timerMin,1,180))return bad("timerMin");
  if(o.containsKey("themeSequence")) {
    if(!o["themeSequence"].is<JsonArrayConst>())return bad("themeSequence");
    uint16_t mask=0;uint8_t count=0;
    for(auto val:o["themeSequence"].as<JsonArrayConst>()){
      if(!val.is<const char*>()||count>=themeCount)return bad("themeSequence");
      auto key=val.as<JsonString>();if(!validText(key.c_str(),key.size()))return bad("themeSequence");
      uint8_t i=themeIndex(key.c_str());
      if(i==255)return bad("themeSequence");
      if(mask&(1<<i))return bad("themeSequence");
      themeOrder[count++]=i;mask|=1<<i;
    }
    if(!mask)return bad("themeSequence");
    themeMask=mask;themeOrderCount=count;
  }
  if(!num("worldOffset",worldOffset,-720,840))return bad("worldOffset");
  if(!str("worldLabel",worldLabel,24))return bad("worldLabel");
  if(!str("photoTransition",photoTransition,4)||(photoTransition!="cut"&&photoTransition!="wipe"))return bad("photoTransition");
  switch(WidgetLayoutJson::apply(o,layout)){
    case WidgetLayoutJson::Result::slots:return bad("layoutSlots");
    case WidgetLayoutJson::Result::title:return bad("layoutTitle");
    case WidgetLayoutJson::Result::rects:return bad("layoutRects");
    default:break;
  }
  if(!str("weatherMedia",weatherMedia,25))return bad("weatherMedia");
  if(weatherMedia.indexOf('/')>=0||weatherMedia.indexOf('\\')>=0||weatherMedia=="."||weatherMedia=="..")return bad("weatherMedia");
  return true;
}

void Settings::json(JsonObject o) const {
  o["theme"]=theme.c_str();o["brightness"]=brightness;o["timezone"]=timezone;o["timezoneAuto"]=timezoneAuto;o["hour24"]=hour24;o["celsius"]=celsius;
  o["city"]=city.c_str();o["country"]=country.c_str();o["cityId"]=cityId;o["weatherKeySet"]=weatherKey.length()!=0;
  o["countdownDate"]=countdownDate.c_str();o["countdownLabel"]=countdownLabel.c_str();o["autoSwitch"]=autoSwitch;o["photoSeconds"]=photoSeconds;
  o["nightEnabled"]=nightEnabled;o["nightStart"]=nightStart;o["nightEnd"]=nightEnd;o["nightBrightness"]=nightBrightness;
  o["accent"]=accent.c_str();o["hourColor"]=hourColor.c_str();o["minuteColor"]=minuteColor.c_str();o["secondColor"]=secondColor.c_str();
  o["dateFormat"]=dateFormat.c_str();o["blinkColon"]=blinkColon;o["clockFont"]=clockFont.c_str();
  o["themeAutoSwitch"]=themeAutoSwitch;o["themeInterval"]=themeInterval;o["weatherMedia"]=weatherMedia.c_str();
  o["animationEnabled"]=animationEnabled;o["animationSpeed"]=animationSpeed;o["showSeconds"]=showSeconds;
  o["showDate"]=showDate;o["showForecast"]=showForecast;o["clockTitle"]=clockTitle.c_str();
  o["palette"]=palette.c_str();o["cardStyle"]=cardStyle.c_str();o["weatherLook"]=weatherLook.c_str();
  o["clockScale"]=clockScale;o["showHumidity"]=showHumidity;o["showWeatherIcon"]=showWeatherIcon;
  o["worldOffset"]=worldOffset;o["worldLabel"]=worldLabel.c_str();o["photoTransition"]=photoTransition.c_str();
  WidgetLayoutJson::write(layout,o);
  o["weatherInterval"]=weatherInterval;o["screenSleep"]=screenSleep;o["timerMin"]=timerMin;
  auto list=o["themeSequence"].to<JsonArray>();
  for(unsigned i=0;i<themeOrderCount;i++)if(themeOrder[i]<themeCount)list.add(themes[themeOrder[i]]);
}

uint8_t Settings::effectiveBrightness(const struct tm& t,bool synced) const {
  if(screenSleep)return 0;
  if(!nightEnabled||!synced||nightStart==nightEnd)return brightness;
  int m=t.tm_hour*60+t.tm_min;
  bool night=nightStart<nightEnd?m>=nightStart&&m<nightEnd:m>=nightStart||m<nightEnd;
  return night?nightBrightness:brightness;
}
