// SPDX-License-Identifier: GPL-3.0-or-later
// Browser and native snapshot bridge: builds the ACTUAL firmware clock renderer.
#include "preview_fields.h"
#include "app/SmartTools.h"
#include "../../src/display/ClockFace.cpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <limits>
namespace {
Arduino_GFX surface;
Settings cfg;
WeatherData observed;
struct tm local{};
bool synced=false;
String deviceIp;
SmartTools::Snapshot tools;
IntegrationView integration;
char scratch[256];
int bounded(double x,int lo,int hi){if(!std::isfinite(x))return lo;return static_cast<int>(std::max(double(lo),std::min(double(hi),x)));}
String svalue(int n){return String(std::string(scratch,scratch+std::max(0,std::min(n,255))));}
}
Arduino_GFX* DisplayManager::getGfx(){return &surface;}
namespace SmartTools { Snapshot snapshot(uint32_t){return tools;} }
const IntegrationView& Integrations::view(uint32_t){return integration;}
bool Settings::validDate(const char* d){int y=0,m=0,day=0;if(!d||strlen(d)!=10||sscanf(d,"%d-%d-%d",&y,&m,&day)!=3||m<1||m>12||day<1||y<1970||y>2099)return false;const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};return day<=days[m-1]+(m==2&&y%4==0&&(y%100!=0||y%400==0));}
extern "C" {
void preview_reset(){cfg=Settings{};observed=WeatherData{};local={};synced=false;deviceIp="";tools=SmartTools::Snapshot{};tools.seconds=tools.durationSeconds=25*60;integration=IntegrationView{};}
char* preview_buffer(){return scratch;}
void preview_text(int k,int length){String v=svalue(length);switch(k){
case T_THEME:cfg.theme=v;break;case T_ACCENT:cfg.accent=v;break;case T_HOURCOLOR:cfg.hourColor=v;break;case T_MINUTECOLOR:cfg.minuteColor=v;break;case T_SECONDCOLOR:cfg.secondColor=v;break;case T_DATEFORMAT:cfg.dateFormat=v;break;case T_CLOCKFONT:cfg.clockFont=v;break;case T_CLOCKTITLE:cfg.clockTitle=v;break;case T_PALETTE:cfg.palette=v;break;case T_CARDSTYLE:cfg.cardStyle=v;break;case T_WEATHERLOOK:cfg.weatherLook=v;break;case T_COUNTDOWNDATE:cfg.countdownDate=v;break;case T_COUNTDOWNLABEL:cfg.countdownLabel=v;break;case T_CITY:cfg.city=v;break;case T_COUNTRY:cfg.country=v;break;case T_WEATHERMEDIA:cfg.weatherMedia=v;break;case T_WCITY:observed.city=v;break;case T_WDESC:observed.description=v;break;case T_WSTATUS:observed.status=v;break;case T_DAY0:case T_DAY1:case T_DAY2:observed.forecast[k-T_DAY0].day=v;break;case T_IP:deviceIp=v;break;case T_WORLDLABEL:cfg.worldLabel=v;break;case T_LAYOUTTITLE:cfg.layout.setTitle(v.c_str(),v.size());break;case T_NOTIFY:snprintf(integration.notification,sizeof integration.notification,"%s",v.c_str());break;case T_METRICLABEL:snprintf(integration.metricLabel,sizeof integration.metricLabel,"%s",v.c_str());break;case T_METRICVALUE:snprintf(integration.metricValue,sizeof integration.metricValue,"%s",v.c_str());break;case T_EVENTTITLE:snprintf(integration.eventTitle,sizeof integration.eventTitle,"%s",v.c_str());break;case T_ALERTLABEL:snprintf(tools.alertLabel,sizeof tools.alertLabel,"%s",v.c_str());break;default:break;}}
void preview_number(int k,double x){if(!std::isfinite(x))return;const bool b=x!=0;switch(k){
case N_HOUR24:cfg.hour24=b;break;case N_CELSIUS:cfg.celsius=b;break;case N_SHOWSECONDS:cfg.showSeconds=b;break;case N_SHOWDATE:cfg.showDate=b;break;case N_SHOWFORECAST:cfg.showForecast=b;break;case N_SHOWHUMIDITY:cfg.showHumidity=b;break;case N_SHOWWEATHERICON:cfg.showWeatherIcon=b;break;case N_ANIMATIONENABLED:cfg.animationEnabled=b;break;case N_ANIMATIONSPEED:cfg.animationSpeed=bounded(x,1,3);break;case N_BLINKCOLON:cfg.blinkColon=b;break;case N_CLOCKSCALE:cfg.clockScale=bounded(x,85,110);break;case N_SCREENSLEEP:cfg.screenSleep=b;break;case N_TIMERMIN:cfg.timerMin=bounded(x,1,180);break;case N_TIMEZONE:cfg.timezone=bounded(x,-720,840);break;case N_TIMEZONEAUTO:cfg.timezoneAuto=b;break;case N_WORLD_OFFSET:cfg.worldOffset=bounded(x,-720,840);break;case N_BRIGHTNESS:cfg.brightness=bounded(x,0,100);break;
case N_AVAILABLE:observed.available=b;break;case N_TEMP:observed.temp=static_cast<float>(std::max(-999.,std::min(999.,x)));break;case N_HUMIDITY:observed.humidity=bounded(x,0,100);break;case N_CODE:observed.code=bounded(x,-1,999);break;case N_FORECASTCOUNT:observed.forecastCount=bounded(x,0,3);break;
case N_F0TEMP:case N_F1TEMP:case N_F2TEMP:observed.forecast[(k-N_F0TEMP)/3].temp=static_cast<float>(x);break;case N_F0MIN:case N_F1MIN:case N_F2MIN:observed.forecast[(k-N_F0MIN)/3].minTemp=static_cast<float>(x);break;case N_F0CODE:case N_F1CODE:case N_F2CODE:observed.forecast[(k-N_F0CODE)/3].code=bounded(x,-1,999);break;
case N_YEAR:local.tm_year=bounded(x,1900,2199)-1900;break;case N_MONTH:local.tm_mon=bounded(x,1,12)-1;break;case N_DAY:local.tm_mday=bounded(x,1,31);break;case N_HOUR:local.tm_hour=bounded(x,0,23);break;case N_MINUTE:local.tm_min=bounded(x,0,59);break;case N_SECOND:local.tm_sec=bounded(x,0,59);break;case N_WEEKDAY:local.tm_wday=bounded(x,0,6);break;case N_YDAY:local.tm_yday=bounded(x,0,365);break;case N_SYNCED:synced=b;break;
case N_TOOL_MODE:tools.mode=static_cast<SmartTools::Mode>(bounded(x,0,2));break;case N_TOOL_STATE:tools.state=static_cast<CountdownTimer::State>(bounded(x,0,3));break;case N_TOOL_PHASE:tools.phase=static_cast<SmartTools::Phase>(bounded(x,0,1));break;case N_TOOL_SECONDS:tools.seconds=bounded(x,0,359999);break;case N_TOOL_DURATION:tools.durationSeconds=bounded(x,0,10800);break;case N_ALERT_ACTIVE:tools.alertActive=b;break;
case N_SLOT0:case N_SLOT1:case N_SLOT2:case N_SLOT3:cfg.layout.slots[k-N_SLOT0]=static_cast<WidgetKind>(bounded(x,0,17));break;case N_EVENTAT:integration.eventAt=static_cast<uint32_t>(std::max(0.,std::min(4294967295.,x)));break;case N_GENERATION:integration.generation=static_cast<uint32_t>(std::max(0.,std::min(4294967295.,x)));break;
case N_WIND:observed.extra.windTenths=bounded(x,0,65535);break;case N_PRESSURE:observed.extra.pressureTenths=bounded(x,0,65535);break;case N_UV:observed.extra.uvTenths=bounded(x,0,255);break;case N_SUNRISE:observed.extra.sunrise=bounded(x,0,65535);break;case N_SUNSET:observed.extra.sunset=bounded(x,0,65535);break;
case N_WEATHER_TZ_AVAILABLE:observed.timezoneAvailable=b;break;case N_WEATHER_TZ_MINUTES:observed.timezoneMinutes=bounded(x,-720,840);break;case N_STALE:observed.stale=b;break;case N_WEATHER_GENERATION:observed.generation=static_cast<uint32_t>(std::max(0.,std::min(4294967295.,x)));break;case N_PRECIP_START:observed.extra.precipStartHour=bounded(x,0,255);break;case N_PRECIP_COUNT:observed.extra.precipCount=bounded(x,0,12);break;
case N_PRECIP0:case N_PRECIP1:case N_PRECIP2:case N_PRECIP3:case N_PRECIP4:case N_PRECIP5:case N_PRECIP6:case N_PRECIP7:case N_PRECIP8:case N_PRECIP9:case N_PRECIP10:case N_PRECIP11:observed.extra.precip[k-N_PRECIP0]=bounded(x,0,100);break;case N_RECT0:case N_RECT1:case N_RECT2:case N_RECT3:cfg.layout.geometry[k-N_RECT0]=bounded(x,0,255);break;default:break;}}
uint16_t* preview_render(uint32_t now,uint32_t animate,uint32_t fraction){hostMillis=now; // Match snapshot time, not browser wall clock.
    if(cfg.screenSleep){surface.fillScreen(0);return surface.image.data();}
    const bool incremental=animate&2u;ClockFace::draw(cfg,local,synced,observed,deviceIp,!incremental);
    if(animate&1u){if(!incremental){glintLast=now-1000;animSecond=local.tm_sec;animEpoch=now-std::min(999u,fraction);
      // For a fixed snapshot within the first half-second of a minute, reconstruct the prior flap.
      if(cfg.theme=="flip"&&cfg.animationEnabled&&synced&&local.tm_sec==0&&fraction<500){struct tm prior=local;prior.tm_min=(local.tm_min+59)%60;if(local.tm_min==0)prior.tm_hour=(local.tm_hour+23)%24;twoDigit(flipOldHour,hourValue(cfg,prior),true);twoDigit(flipOldMinute,prior.tm_min,true);flipStarted=now-fraction;flipAnimating=true;}}
      ClockFace::animate(cfg,observed,now);}
    return surface.image.data();
}
uint32_t preview_pixels(){return 240u*240u;}
}
// Native comparison emits exactly the same RGB565 frame; no JavaScript/CSS text.
#ifndef XCODEON_WASM
int main(int argc,char** argv){if(argc<2)return 2;preview_reset();char line[512];while(fgets(line,sizeof line,stdin)){
    char mode=0;int id=0,n=0;double num=0;unsigned now=0,anim=0,fraction=0;
    if(sscanf(line,"%c %d %n",&mode,&id,&n)>=2&&mode=='T'){size_t len=strcspn(line+n,"\r\n");len=std::min(len,sizeof scratch-1);memcpy(scratch,line+n,len);preview_text(id,static_cast<int>(len));}
    else if(sscanf(line,"N %d %lf",&id,&num)==2)preview_number(id,num);
    else if(sscanf(line,"R %u %u %u",&now,&anim,&fraction)==3)preview_render(now,anim,fraction);
}
 surface.save(argv[1]);return 0;}
#endif
