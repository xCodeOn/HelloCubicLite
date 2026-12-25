// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/App.h"
#include "app/Settings.h"
#include "app/Weather.h"
#include "app/Timer.h"
#include "app/SmartTools.h"
#include "app/SmartAutomation.h"
#include "app/Integrations.h"
#include "display/ClockFace.h"
#include "display/MediaManager.h"
#include "display/DisplayManager.h"
#include "wireless/WiFiManager.h"
#include "config/ConfigManager.h"
#include <ESP8266WiFi.h>
#include <time.h>
#include <memory>
#include <new>
#include <utility>
extern ConfigManager configManager;
extern WiFiManager* wifiManager;
extern const char* AP_SSID;
extern const char* AP_PASSWORD;
extern bool recoveryFilesystemOnly;
namespace {
Settings effective;
uint32_t switchedAt=0, startupAt=0;
bool dirty=true,wasMedia=false,lastAp=false,showStartup=true,alerting=false,scheduled=false,settingsPending=false;
uint32_t settingsRetryAt=0;
String beforeAlert;
uint32_t toolsGeneration=0,integrationsGeneration=0;
uint8_t lastBrightness=255;
int lastSecond=-1;
uint32_t lastWeatherGeneration=0;
String lastIp;
uint32_t lastNetworkSample=0;
String sampledIp;
void brightness(uint8_t level){
  if(level==lastBrightness)return;
  lastBrightness=level;
  pinMode(LCD_BACKLIGHT_GPIO,OUTPUT);
  // GPIO5 backlight is active-low on HelloCubic-Lite.
  unsigned duty=(unsigned)(LCD_BACKLIGHT_ACTIVE_LOW?100-level:level)*1023/100;
  analogWriteRange(1023);
  analogWriteFreq(1000);
  analogWrite(LCD_BACKLIGHT_GPIO,duty);
}
}
void App::begin(){
  effective=settings;switchedAt=millis();startupAt=switchedAt;
  MediaManager::begin();
  if(!recoveryFilesystemOnly){SmartAutomation::load();Integrations::begin();}
  countdownTimer.setDuration(uint32_t(settings.timerMin)*60);dirty=true;
}
void App::invalidate(){dirty=true;ClockFace::invalidate();}
void App::settingsChanged(){settingsPending=true;settingsRetryAt=millis();}
static bool applyPendingSettings(uint32_t now){
  if(!settingsPending)return true;
  if(int32_t(now-settingsRetryAt)<0)return false;
  // This executes after the full HTTP request/response lifecycle. Release
  // decoders/broker before copying. Keep the prior complete effective settings
  // if any String copy failed instead of rendering a corrupted partial state.
  MediaManager::stop();MediaManager::resetAlbum();MediaManager::stopWeather();
  Integrations::update(now,false);
  std::unique_ptr<Settings> next(new(std::nothrow) Settings(settings));
  if(!next||!next->textMatches(settings)){settingsRetryAt=now+1000u;return false;}
  const bool weatherChanged=effective.city!=next->city||effective.country!=next->country||effective.weatherKey!=next->weatherKey||effective.cityId!=next->cityId||effective.celsius!=next->celsius||effective.weatherInterval!=next->weatherInterval;
  effective=std::move(*next);if(weatherChanged)Weather::refresh();settingsPending=false;switchedAt=now;alerting=false;scheduled=false;
  if(SmartTools::snapshot(now).mode==SmartTools::Mode::Timer)countdownTimer.setDuration(uint32_t(settings.timerMin)*60);
  showStartup=false;dirty=true;ClockFace::invalidate();return true;
}
void App::update(bool networkWorkAllowed){
  const uint32_t now=millis();
  if(!applyPendingSettings(now))networkWorkAllowed=false;
  SmartTools::update(now);
  if(toolsGeneration!=SmartTools::generation()){toolsGeneration=SmartTools::generation();dirty=true;ClockFace::invalidate();}
  if(!wifiManager)return;
  const bool ap=wifiManager->isApMode();
  if(sampledIp.isEmpty()||ap!=lastAp||now-lastNetworkSample>=250){sampledIp=wifiManager->getIP().toString();lastNetworkSample=now;}
  const String& ip=sampledIp;
  if(ip!=lastIp||ap!=lastAp){lastAp=ap;lastIp=ip;dirty=true;}
  const time_t utc=time(nullptr);
  const bool synced=utc>=1600000000;
  const auto& wt=Weather::data();
  int16_t offset=settings.timezoneAuto&&wt.timezoneAvailable?wt.timezoneMinutes:settings.timezone;
  time_t local=utc+(int32_t)offset*60;
  struct tm t{};gmtime_r(&local,&t);
  if(ap || (showStartup&&now-startupAt<3500)){
    if(!recoveryFilesystemOnly)Integrations::update(now,false);
    brightness(100);
    if(dirty){MediaManager::stop(); if(ap)ClockFace::drawSetup(ip,AP_SSID,AP_PASSWORD);else ClockFace::drawWelcome(ip);dirty=false;}
    return;
  }
  if(showStartup){showStartup=false;dirty=true;}
  if(!recoveryFilesystemOnly){
    auto action=SmartAutomation::tick(t,synced);
    if(action.changed){
      MediaManager::stop();MediaManager::resetAlbum();
      if(alerting)beforeAlert=Settings::themes[action.theme];else effective.theme=Settings::themes[action.theme];
      effective.brightness=action.brightness;effective.screenSleep=action.brightness==0;scheduled=true;dirty=true;ClockFace::invalidate();
    }
    if(action.alertLabel)SmartTools::alert(action.alertLabel,now);
  }
  bool alertActive=SmartTools::snapshot(now).alertActive;
  if(alertActive&&!alerting){
    beforeAlert=effective.theme;effective.theme="timer";alerting=true;
    MediaManager::stop();MediaManager::resetAlbum();dirty=true;ClockFace::invalidate();
  }else if(!alertActive&&alerting){
    effective.theme=beforeAlert;alerting=false;dirty=true;ClockFace::invalidate();switchedAt=now;
  }
  brightness(alertActive?100:scheduled?effective.brightness:effective.effectiveBrightness(t,synced));
  if(effective.screenSleep&&!alertActive){
    if(wasMedia||MediaManager::active())MediaManager::stop();
    wasMedia=false;
    MediaManager::stopWeather();
    if(networkWorkAllowed&&!recoveryFilesystemOnly){Integrations::update(now,WiFiManager::isConnected()&&!Weather::needsFetch(effective));Weather::update(effective);}
    return;
  }
  if(!alerting&&!scheduled&&settings.themeAutoSwitch && !MediaManager::manualActive() && now-switchedAt>=uint32_t(settings.themeInterval)*1000){
    uint8_t active=Settings::themeIndex(effective.theme);
    unsigned position=effective.themeOrderCount;
    for(unsigned i=0;i<effective.themeOrderCount;i++)if(effective.themeOrder[i]==active){position=i;break;}
    unsigned nextPosition=position==effective.themeOrderCount?0:(position+1)%effective.themeOrderCount;
    unsigned next=effective.themeOrder[nextPosition];
    if(next<Settings::themeCount&&effective.theme!=Settings::themes[next]){
      MediaManager::stop();MediaManager::resetAlbum();effective.theme=Settings::themes[next];dirty=true;ClockFace::invalidate();
    }
    switchedAt=now;
  }
  if(!recoveryFilesystemOnly){
    const bool mayOpenGif=effective.theme=="album"||(effective.theme=="weather"&&effective.showWeatherIcon&&!effective.weatherMedia.isEmpty());
    const bool needsWeather=networkWorkAllowed&&Weather::needsFetch(effective);
    if(mayOpenGif||MediaManager::active()||!WiFiManager::isConnected()||needsWeather)Integrations::update(now,false);
    else if(networkWorkAllowed)Integrations::update(now,true);
    if(integrationsGeneration!=Integrations::generation()){integrationsGeneration=Integrations::generation();dirty=true;ClockFace::invalidate();}
  }
  // Release the GIF heap before a scheduled weather request; weather fetching occurs only
  // on weather faces to keep album frames uninterrupted. Repeated updates are interval-gated.
  bool mediaBefore=MediaManager::active();
  if(!alerting)MediaManager::update(effective);
  bool media=MediaManager::active();
  if(media){wasMedia=true;return;}
  if(wasMedia||mediaBefore){dirty=true;ClockFace::invalidate();wasMedia=false;}
  // Keep the web weather dashboard current on non-media faces too.
  // Active full-screen GIF/album is the only intentional memory-priority deferral.
  if(networkWorkAllowed&&!alerting&&Weather::needsFetch(effective)){MediaManager::stopWeather();dirty=true;}
  if(networkWorkAllowed&&!alerting)Weather::update(effective);
  auto& weather=Weather::data();
  bool full=dirty||lastWeatherGeneration!=weather.generation;
  if(full||lastSecond!=t.tm_sec){
    ClockFace::draw(effective,t,synced,weather,ip,full);
    dirty=false;lastSecond=t.tm_sec;lastWeatherGeneration=weather.generation;
  }
  if(!alerting)MediaManager::updateWeather(effective,full);
  if(effective.animationEnabled)ClockFace::animate(effective,weather,now);
}

const String& App::activeTheme(){return effective.theme;}

uint8_t App::actualBrightness(){return lastBrightness==255?0:lastBrightness;}

const Settings& App::effectiveSettings(){return effective;}
