// SPDX-License-Identifier: GPL-3.0-or-later
#include <Arduino.h>
#include "web/Webserver.h"
#include "web/Api.h"
#include "web/ScreenApi.h"
#include "app/Settings.h"
#include "app/App.h"
#include "app/Integrations.h"
#include "display/MediaManager.h"
#include "app/ScreenLibrary.h"
#include <LittleFS.h>
#include <cassert>
#include <iostream>
// Real ScreenApi handlers, SettingsWrite and screen binary storage. Fake only
// network/heap, filesystem HAL and the external durable Settings::save edge.
Settings settings,durable;bool failSave=false,allowed=true,ota=false;int notifications=0,releaseMedia=0,releaseIntegrations=0,settingsWrites=0;
bool Settings::save()const{++settingsWrites;if(failSave)return false;durable=*this;return true;}
void App::settingsChanged(){++notifications;}
void MediaManager::suspendForTransfer(){++releaseMedia;}
bool MediaManager::validWeatherMedia(const String&){return true;}
void Integrations::update(uint32_t,bool net){assert(!net);++releaseIntegrations;}
void setCorsHeaders(Webserver*){}
bool localOtaInProgress(){return ota;}
bool requireLocalRequest(Webserver* w){if(!allowed)w->raw().send(403,"application/json",String("{}"));return allowed;}
int main(){Webserver w;registerScreenApi(&w);auto& raw=w.raw();const char* save=R"({"action":"save","slot":1,"layoutTitle":"Мой экран","layoutSlots":["clock","weather","empty","empty"],"layoutRects":[[0,0,4,2],[0,2,4,2],[0,0,2,2],[0,0,2,2]]})";const char* apply=R"({"action":"apply","slot":1})";const char* remove=R"({"action":"delete","slot":1})";int passes=0;
auto check=[&](bool ok,const char* label){if(!ok){std::cerr<<"FAIL "<<label<<" status="<<raw.status<<" response="<<raw.response<<std::endl;abort();}++passes;std::cout<<"PASS "<<label<<"\n";};
raw.request(HTTP_GET);check(raw.status==200&&raw.response.find("\"screens\":[]")!=std::string::npos,"GET empty");raw.request(HTTP_POST,save);check(raw.status==200&&raw.response.find("Мой экран")!=std::string::npos,"POST actual save+stream");check(settings.theme=="weather"&&settingsWrites==0,"save does not switch theme");
ESP.heap=11000;raw.request(HTTP_POST,apply);check(raw.status==503&&settings.theme=="weather"&&settingsWrites==0,"low heap rejects apply without mutation");ESP.heap=30000;ESP.block=3999;raw.request(HTTP_POST,apply);check(raw.status==503&&settingsWrites==0,"fragmented heap rejects apply");ESP.block=16000;ESP.stack=1449;raw.request(HTTP_POST,apply);check(raw.status==503&&settingsWrites==0,"low current stack rejects apply");ESP.stack=2800;
failSave=true;raw.request(HTTP_POST,apply);check(raw.status==507&&settings.theme=="weather"&&notifications==0,"durable save failure leaves previous global");failSave=false;
settings.city="Симферополь";settings.country="RU";settings.weatherKey="fixture-key-not-secret";raw.request(HTTP_POST,apply);check(raw.status==200&&settings.theme=="widgets"&&durable.theme=="widgets"&&notifications==1,"apply commits and defers one update");check(settings.city=="Симферополь"&&settings.weatherKey=="fixture-key-not-secret"&&settings.layout.rect(0).w==4,"other settings survive layout apply");
ota=true;const int oldRelease=releaseMedia;raw.request(HTTP_POST,remove);check(raw.status==409&&releaseMedia==oldRelease&&LittleFS.exists("/screen1.dat"),"OTA guard before resource pause");ota=false;allowed=false;raw.request(HTTP_POST,remove);check(raw.status==403&&LittleFS.exists("/screen1.dat"),"auth guard before mutation");allowed=true;
raw.request(HTTP_POST,remove);check(raw.status==200&&!LittleFS.exists("/screen1.dat"),"delete persisted slot");raw.request(HTTP_POST,apply);check(raw.status==404&&notifications==1,"missing screen does not mutate live state");check(releaseMedia==releaseIntegrations,"GIF/TCP release paired for writes");std::cout<<passes<<" PASS / 0 FAIL\n";}
