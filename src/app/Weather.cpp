// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/Weather.h"
#include "app/FlashText.h"
#include "app/WeatherParsing.h"
#include "app/WeatherCache.h"
#include "app/WeatherTrust.h"
#include "app/WeatherWire.h"
#include <LittleFS.h>
#include <ESP8266WiFi.h>
#include <WiFiClientSecureBearSSL.h>
#include <math.h>
#include <memory>
#include <new>
#ifdef ESP8266
#include <cont.h>
#include <umm_malloc/umm_heap_select.h>
#endif

namespace {
WeatherData weather;
uint32_t due=0;
String storedCity,storedCountry,storedKey;
uint32_t storedId=0;
float latitude=0,longitude=0;
bool haveCoords=false;
bool refreshing=true;
bool forecastPending=false;
String fetchError;
uint8_t failures=0;
bool memoryPressure=false;
uint32_t lastAttempt=0;
bool attempted=false;
void retry(){due=millis()+WeatherWire::retryDelay(failures,memoryPressure);if(!memoryPressure&&failures<4)++failures;}
void success(uint32_t delay){failures=0;due=millis()+delay;}
uint32_t lastCacheWrite=0;
__attribute__((noinline)) void restoreWeather(const Settings& s){
  auto f=LittleFS.open("/weather.cache","r");if(!f||f.size()!=sizeof(WeatherCache::Record))return;
  WeatherCache::Record record{};if(f.read(reinterpret_cast<uint8_t*>(&record),sizeof record)!=sizeof record||!WeatherCache::valid(record))return;
  lastCacheWrite=record.updated;const time_t now=time(nullptr);
  WeatherCache::decode(record,s,now>=1600000000?uint32_t(now):0u,weather);
}
__attribute__((noinline)) void cacheWeather(const Settings& s){
  if(weather.updated<1600000000||weather.updated>2147483647ll)return;uint32_t utc=uint32_t(weather.updated);
  // One write/hour maximum, including across restart/location changes.
  if(lastCacheWrite&&(utc<lastCacheWrite||utc-lastCacheWrite<3600u))return;
  lastCacheWrite=utc; // also throttle retries on filesystem failures
  WeatherCache::Record record{};if(!WeatherCache::pack(s,weather,record))return;
  auto f=LittleFS.open("/weather.tmp","w");if(!f)return;
  auto n=f.write(reinterpret_cast<const uint8_t*>(&record),sizeof record);f.close();
  if(n!=sizeof record||!LittleFS.rename("/weather.tmp","/weather.cache"))LittleFS.remove("/weather.tmp");
}
String urlEncode(const String& s){
  String out;
  const char* hex="0123456789ABCDEF";
  for(unsigned i=0;i<s.length();i++){
    uint8_t c=s[i];
    if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.')out+=(char)c;
    else {out+='%';out+=hex[c>>4];out+=hex[c&15];}
  }
  return out;
}
// Stack high-water is historical, not available bytes right now. Check
// live CONT stack pointer on ESP8266 without repainting diagnostics.
static __attribute__((noinline)) uint32_t availableStack(){
#ifdef ESP8266
  volatile uint8_t mark=0;
  uintptr_t here=reinterpret_cast<uintptr_t>(&mark);
  if(!g_pcont)return 0;
  uintptr_t low=reinterpret_cast<uintptr_t>(&g_pcont->stack[0]);
  uintptr_t high=reinterpret_cast<uintptr_t>(g_pcont->stack_end);
  return here>=low&&here<high?uint32_t(here-low):0;
#else
  return ESP.getFreeContStack(); // simulated by the host runtime harness
#endif
}
// Heap selectors restore the normal DRAM heap before any other operation.
// On the secondary-heap release, BearSSL record buffers are IRAM-only.
static unsigned tlsBuffer(bool thunkAllocated=false){
  const uint32_t heap=ESP.getFreeHeap(), largest=ESP.getMaxFreeBlockSize();
#if defined(ESP8266) && defined(XCODEON_TLS_IRAM_ONLY)
#ifndef UMM_HEAP_IRAM
#error "TLS split budget requires the actual SDK secondary heap"
#endif
  uint32_t sec=0,secLargest=0;
  { HeapSelectIram select; sec=ESP.getFreeHeap(); secLargest=ESP.getMaxFreeBlockSize(); }
  return WeatherWire::splitBufferSize(heap,largest,sec,secLargest,thunkAllocated);
#elif defined(XCODEON_TEST_SPLIT_HEAP)
  return WeatherWire::splitBufferSize(heap,largest,ESP.iram,ESP.iramLargest,thunkAllocated);
#else
  return WeatherWire::bufferSize(heap,largest,thunkAllocated);
#endif
}
bool pressure(const String& status){memoryPressure=true;fetchError=status;return false;}
static bool failure(const String& status){fetchError=status;return false;}
static bool codeFailure(const char* label,int code){
  char message[64];snprintf(message,sizeof message,"%s%d",label,code);return failure(String(message));
}

// Use the pinned SDK context directly. WiFiClientSecure's inherited
// Stream::setTimeout affects the wrapper rather than the TLS context.
// Explicit-IP TCP resolves DNS once, while _connectSSL(host) preserves
// both SNI and X.509 hostname verification.
class WeatherTls : public BearSSL::WiFiClientSecureCtx {
public:
  bool open(IPAddress ip,const char* host){
    setTimeout(WeatherWire::tcpMs);
    if(!WiFiClient::connect(ip,443))return failure(XC_FLASH("TCP: порт 443 недоступен"));
    // The TCP connect can allocate and yield. Recheck actual remaining
    // DRAM before the SDK's potentially fatal context allocations.
    const unsigned buffer=tlsBuffer(true);
    if(!buffer||availableStack()<1900){
      return pressure(XC_FLASH("Недостаточно памяти для HTTPS, повтор через 30 сек"));
    }
    setBufferSizes(buffer,512);
    setTimeout(WeatherWire::tlsMs);
    // Set validated wall time explicitly, not an insecure fallback. Default
    // BearSSL timeout on ESP8266 is 15s; 2.6s was too aggressive on slow
    // crypto/Wi-Fi. SDK handshake yields cooperatively and remains bounded.
    setX509Time(time(nullptr));
    const uint32_t started=millis();
    if(_connectSSL(host))return true;
    int err=getLastSSLError();
    if(err==-1000)return pressure(XC_FLASH("TLS: память, повтор через 30 сек"));
    if(!err&&WeatherWire::elapsed(millis(),started,WeatherWire::tlsMs))return failure(XC_FLASH("TLS: тайм-аут соединения"));
    return codeFailure("TLS: код ",err);
  }
  ~WeatherTls(){setTimeout(100);stop(100);}
};
struct WeatherClock {
  uint32_t now(){return millis();}
  bool online(){return WiFi.status()==WL_CONNECTED;}
  void idle(){delay(1);}
};
__attribute__((noinline)) bool fetch(const String& url,JsonDocument& result,JsonDocument& filter){
  memoryPressure=false;
  unsigned hostIndex=url.startsWith(XC_FLASH("https://geocoding-api.open-meteo.com/"))?0:
    url.startsWith(XC_FLASH("https://api.open-meteo.com/"))?1:
    url.startsWith(XC_FLASH("https://api.openweathermap.org/"))?2:3;
  if(hostIndex==3||url.length()>1024||filter.overflowed())return false;
  // ArduinoJson v7 starts with a full slot pool even for small filters.
  // Shrink the filter before sampling the critical TLS heap.
  filter.shrinkToFit();
  if(availableStack()<2400)return pressure(XC_FLASH("Недостаточно стека для HTTPS, повтор через 30 сек"));
  if(!tlsBuffer())
    return pressure(XC_FLASH("Недостаточно памяти для HTTPS, повтор через 30 сек"));
  const String host=hostIndex==0?XC_FLASH("geocoding-api.open-meteo.com"):hostIndex==1?XC_FLASH("api.open-meteo.com"):XC_FLASH("api.openweathermap.org");
  IPAddress ip;
  // No separate probeMaxFragmentLength() (it has its own 10s DNS and
  // default network timeouts). BearSSL fails closed if records exceed cap.
  if(!WiFi.hostByName(host.c_str(),ip,WeatherWire::dnsMs)){
    fetchError=XC_FLASH("DNS недоступен");return false;}
  if(WiFi.status()!=WL_CONNECTED)return false;
  // Checked allocation of the chosen-CA scratch, before entering the SDK.
  // The trust callback itself only reads immutable flash; no FS or heap.
  std::unique_ptr<WeatherTrust> trust(new(std::nothrow) WeatherTrust);
  if(!trust||!tlsBuffer()||availableStack()<2300)
    return pressure(XC_FLASH("Недостаточно памяти для HTTPS, повтор через 30 сек"));
  fetchError=XC_FLASH("Ошибка HTTPS");
  WeatherTls client;
  client.setCertStore(trust.get());
  if(!client.open(ip,host.c_str()))return false;
  // _connectSSL resets the context timeout to 5s after a successful
  // handshake; restore a short write bound before any application traffic.
  client.setTimeout(1500);
  String request;const unsigned path=8+host.length();
  if(!request.reserve(url.length()+100))return pressure(XC_FLASH("Недостаточно памяти для запроса"));
  request=XC_FLASH("GET ");request+=url.substring(path);request+=XC_FLASH(" HTTP/1.1\r\nHost: ");request+=host;
  request+=XC_FLASH("\r\nAccept: application/json\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n");
  if(request.length()!=url.length()-path+host.length()+97)return pressure(XC_FLASH("Недостаточно памяти для запроса"));
  if(client.write(reinterpret_cast<const uint8_t*>(request.c_str()),request.length())!=request.length())return failure(XC_FLASH("HTTPS: ошибка отправки"));
  request=String{}; // release request before JSON parsing
  WeatherClock clock;
  WeatherWire::Reader<WeatherTls,WeatherClock> body(client,clock);
  WeatherWire::Response response;
  {
    std::unique_ptr<char[]> line(new(std::nothrow) char[WeatherWire::maxLine+1]);
    if(!line)return pressure(XC_FLASH("Недостаточно памяти для HTTPS, повтор через 30 сек"));
    if(!WeatherWire::headers(body,response,line.get()))return failure(body.failed()?XC_FLASH("HTTP: тайм-аут заголовков"):XC_FLASH("HTTP: некорректный заголовок"));
  }
  if(response.status==401||response.status==403)fetchError=XC_FLASH("Проверьте ключ погоды");
  else if(response.status==404)fetchError=XC_FLASH("Город не найден");
  else if(response.status==429)fetchError=XC_FLASH("Лимит запросов");
  if(response.status!=200){if(response.status!=401&&response.status!=403&&response.status!=404&&response.status!=429)return codeFailure("HTTP: код ",response.status);return false;}
  if(response.length==0)return failure(XC_FLASH("HTTP: пустой ответ"));
  body.beginBody(response.length,response.chunked);
  if(ESP.getFreeHeap()<3000||ESP.getMaxFreeBlockSize()<768||availableStack()<1800)
    return pressure(XC_FLASH("Недостаточно памяти для погоды, повтор через 30 сек"));
  const auto err=deserializeJson(result,body,DeserializationOption::Filter(filter),DeserializationOption::NestingLimit(8));
  if(err==DeserializationError::NoMemory||result.overflowed())return pressure(XC_FLASH("JSON: мало памяти, повтор через 30 сек"));
  if(err)return failure(XC_FLASH("JSON: неполный или неверный ответ"));
  if(!body.finish())return failure(XC_FLASH("HTTP: неполное тело ответа"));
  return true;
}
__attribute__((noinline)) bool geocode(const Settings& s){
  JsonDocument filter,doc;
  filter["results"][0]["latitude"]=true;filter["results"][0]["longitude"]=true;
  filter["results"][0]["name"]=true;filter["results"][0]["country_code"]=true;
  String url=XC_FLASH("https://geocoding-api.open-meteo.com/v1/search?count=1&language=ru&format=json&name=")+urlEncode(s.city);
  if(s.country.length())url+=XC_FLASH("&countryCode=")+urlEncode(s.country);
  if(!fetch(url,doc,filter))return false;
  String name;
  if(!WeatherParsing::coordinates(doc.as<JsonObjectConst>(),latitude,longitude,name)){fetchError=XC_FLASH("Город не найден");return false;}
  weather.city=name;return haveCoords=true;
}
__attribute__((noinline)) bool meteo(const Settings& s,WeatherData& w){
  // Extra forecast arrays are optional. If memory is tight or the previous
  // extended attempt failed, do the original compact request this cycle.
  static bool extendedRetry=false;
  const bool extended=!extendedRetry&&ESP.getFreeHeap()>=24000&&ESP.getMaxFreeBlockSize()>=9500;
  JsonDocument filter,doc;
  filter["current"]["temperature_2m"]=true;filter["current"]["relative_humidity_2m"]=true;filter["current"]["weather_code"]=true;
  filter["daily"]["time"]=true;filter["daily"]["temperature_2m_max"]=true;filter["daily"]["temperature_2m_min"]=true;filter["utc_offset_seconds"]=true;filter["daily"]["weather_code"]=true;
  String url=XC_FLASH("https://api.open-meteo.com/v1/forecast?latitude=")+String(latitude,4)+XC_FLASH("&longitude=")+String(longitude,4)+XC_FLASH("&current=temperature_2m,relative_humidity_2m,weather_code");
  if(extended){filter["current"]["wind_speed_10m"]=true;filter["current"]["pressure_msl"]=true;url+=XC_FLASH(",wind_speed_10m,pressure_msl");}
  url+=XC_FLASH("&daily=weather_code,temperature_2m_max,temperature_2m_min");
  if(extended){filter["daily"]["sunrise"]=true;filter["daily"]["sunset"]=true;filter["daily"]["uv_index_max"]=true;filter["hourly"]["time"]=true;filter["hourly"]["precipitation_probability"]=true;url+=XC_FLASH(",sunrise,sunset,uv_index_max&hourly=precipitation_probability&forecast_hours=12");}
  url+=XC_FLASH("&timezone=auto&forecast_days=3");
  if(!fetch(url,doc,filter)||!WeatherParsing::meteo(doc.as<JsonObjectConst>(),w)){extendedRetry=extended;return false;}
  extendedRetry=false;
  if(extended)WeatherExtrasRules::parse(doc.as<JsonObjectConst>(),w.extra);
  w.city=weather.city.isEmpty()?s.city:weather.city;return true;
}
__attribute__((noinline)) bool owmCurrent(const Settings& s,WeatherData& w){
  String location=s.cityId?"id="+String(s.cityId):"q="+urlEncode(s.city+(s.country.isEmpty()?"":","+s.country));
  String suffix=XC_FLASH("?units=metric&lang=ru&")+location+XC_FLASH("&appid=")+urlEncode(s.weatherKey);
  JsonDocument filter,doc;
  filter["name"]=true;filter["timezone"]=true;filter["coord"]["lat"]=true;filter["coord"]["lon"]=true;filter["main"]["temp"]=true;filter["main"]["humidity"]=true;filter["weather"][0]["id"]=true;
  if(!fetch(XC_FLASH("https://api.openweathermap.org/data/2.5/weather")+suffix,doc,filter))return false;
  if(!WeatherParsing::openWeatherCurrent(doc.as<JsonObjectConst>(),w))return false;
  haveCoords=false;
  // Official-style three-day forecast is small and available without the
  // OpenWeather key: use the resolved coordinates, preserving keyed current data.
  if(doc["coord"]["lat"].is<float>()&&doc["coord"]["lon"].is<float>()){
    float lat=doc["coord"]["lat"].as<float>(),lon=doc["coord"]["lon"].as<float>();
    if(isfinite(lat)&&isfinite(lon)&&lat>=-90&&lat<=90&&lon>=-180&&lon<=180){latitude=lat;longitude=lon;haveCoords=true;}
  }
  return true;
}
__attribute__((noinline)) bool owmForecast(const Settings& s,WeatherData& w){
  String location=s.cityId?"id="+String(s.cityId):"q="+urlEncode(s.city+(s.country.isEmpty()?"":","+s.country));
  String suffix=XC_FLASH("?units=metric&lang=ru&")+location+XC_FLASH("&appid=")+urlEncode(s.weatherKey);
  JsonDocument filter,doc;
  // 3-hour forecast filtered to three upcoming daily slots. Today's peak and condition are aggregated.
  filter["list"][0]["dt"]=true;filter["list"][0]["main"]["temp_max"]=true;filter["list"][0]["main"]["temp_min"]=true;filter["list"][0]["weather"][0]["id"]=true;filter["city"]["timezone"]=true;
  if(fetch(XC_FLASH("https://api.openweathermap.org/data/2.5/forecast")+suffix+XC_FLASH("&cnt=24"),doc,filter)){
    return WeatherParsing::openWeatherForecast(doc.as<JsonObjectConst>(),w);
  }
  return false;
}
}

void Weather::refresh(){refreshing=true;}
bool Weather::needsFetch(const Settings& s){
  return WiFi.status()==WL_CONNECTED && time(nullptr)>=1600000000 &&
    (!s.city.isEmpty() || (s.cityId&&!s.weatherKey.isEmpty())) &&
    (refreshing || s.city!=storedCity || s.country!=storedCountry || s.weatherKey!=storedKey || s.cityId!=storedId || (int32_t)(millis()-due)>=0);
}
const WeatherData& Weather::data(){return weather;}
void Weather::extendedJson(JsonObject out){WeatherExtrasRules::toJson(weather.extra,out);out["stale"]=weather.stale;}
void Weather::update(const Settings& s){
  const bool locationChanged=s.city!=storedCity||s.country!=storedCountry||s.weatherKey!=storedKey||s.cityId!=storedId;
  if(locationChanged||refreshing){
    storedCity=s.city;storedCountry=s.country;storedKey=s.weatherKey;storedId=s.cityId;refreshing=false;const uint32_t now=millis();
    uint32_t delay=2000u;
    if(!locationChanged&&attempted&&!WeatherWire::elapsed(now,lastAttempt,15000u))
      delay=std::max(delay,15000u-uint32_t(now-lastAttempt));
    due=now+delay;forecastPending=false;failures=0;
    if(locationChanged){haveCoords=false;uint32_t prev=weather.generation;weather=WeatherData{};weather.generation=prev+1;restoreWeather(s);}
    weather.status=weather.stale?XC_FLASH("Сохранённая погода"):XC_FLASH("Ожидание погоды");
    return; // configuration commit/readback is separate from network allocation
  }
  if(s.city.isEmpty()&&(!s.cityId||s.weatherKey.isEmpty())){weather.status=XC_FLASH("Укажите город");return;}
  if(WiFi.status()!=WL_CONNECTED || time(nullptr)<1600000000){if(weather.available){if(!weather.stale){weather.stale=true;weather.generation++;}weather.status=XC_FLASH("Сохранённая погода");}else weather.status=XC_FLASH("Ожидание сети и времени");return;}
  const uint32_t now=millis();
  if(!WeatherWire::due(now,due))return;
  attempted=true;lastAttempt=now;memoryPressure=false;
  // No auth secret transmitted over HTTP; endpoints are HTTPS with trust anchors.
  if(s.weatherKey.isEmpty()&&!haveCoords){
    if(geocode(s)){success(1000);return;}
    weather.status=fetchError.isEmpty()?XC_FLASH("Город не найден"):fetchError;retry();weather.generation++;return;
  }
  std::unique_ptr<WeatherData> candidate(new(std::nothrow) WeatherData);
  if(!candidate){pressure(XC_FLASH("Недостаточно памяти для погоды, повтор через 30 сек"));weather.status=fetchError;if(weather.available)weather.stale=true;weather.generation++;retry();return;}
  if(forecastPending){
    bool valid=haveCoords?meteo(s,*candidate):owmForecast(s,*candidate);
    if(valid&&candidate->forecastCount>0){
      weather.forecastCount=candidate->forecastCount;weather.extra=candidate->extra;
      for(unsigned i=0;i<weather.forecastCount;i++)weather.forecast[i]=std::move(candidate->forecast[i]);
      candidate.reset();forecastPending=false;weather.status=weather.stale?XC_FLASH("Сохранённая погода"):XC_FLASH("Обновлено");weather.generation++;cacheWeather(s);success(uint32_t(s.weatherInterval)*60000UL);
    }else {weather.status=memoryPressure?fetchError:XC_FLASH("Прогноз не обновлён");weather.generation++;retry();}
    return;
  }
  auto& next=*candidate;
  bool ok=s.weatherKey.isEmpty()?meteo(s,next):owmCurrent(s,next);
  if(ok&&isfinite(next.temp)&&next.temp>=-100&&next.temp<=100&&next.humidity>=0&&next.humidity<=100){
    next.available=true;next.status=XC_FLASH("Обновлено");next.generation=weather.generation+1;next.updated=time(nullptr);
    if(!s.weatherKey.isEmpty()){
      next.forecastCount=weather.forecastCount;
      for(unsigned i=0;i<next.forecastCount;i++)next.forecast[i]=weather.forecast[i];
      forecastPending=true;
    }
    weather=std::move(next);candidate.reset();if(!forecastPending)cacheWeather(s);success(forecastPending?1000:uint32_t(s.weatherInterval)*60000UL);
  }else{
    weather.status=fetchError.isEmpty()?XC_FLASH("Погода недоступна"):fetchError;
    if(weather.available)weather.stale=true;
    weather.generation++;retry();
  }
}
