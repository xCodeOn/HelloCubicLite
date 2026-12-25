// SPDX-License-Identifier: GPL-3.0-or-later
#include <Arduino.h>
#include <ArduinoJson.h>
#include "web/Webserver.h"
#include "web/Api.h"
#include "web/ScreenApi.h"
#include "web/ScreenListJson.h"
#include "app/Settings.h"
#include "app/App.h"
#include "app/ScreenLibrary.h"
#include "app/WidgetLayoutJson.h"
#include "app/SettingsWrite.h"
#include "app/Integrations.h"
#include "display/MediaManager.h"
#include <new>
namespace {
void replyScreen(Webserver* w,int code,JsonDocument& d){String out;serializeJson(d,out);setCorsHeaders(w);w->raw().send(code,"application/json",out);}
void failScreen(Webserver* w,int code,const __FlashStringHelper* message){JsonDocument d;d["status"]="error";d["message"]=message;replyScreen(w,code,d);}
bool screenMemoryReady(){ESP.resetFreeContStack();return ESP.getFreeHeap()>=12000u&&ESP.getMaxFreeBlockSize()>=4000u&&ESP.getFreeContStack()>=1450u;}
void screenList(Webserver* w){
    // Stream at most six bounded JSON rows; avoid a multi-kilobyte DOM plus
    // duplicate serialized String while GIF playback retains its decoder heap.
    if(ESP.getFreeHeap()<6000||ESP.getMaxFreeBlockSize()<1500){failScreen(w,503,F("Недостаточно памяти: остановите GIF"));return;}
    auto& server=w->raw();setCorsHeaders(w);server.keepAlive(false);server.setContentLength(CONTENT_LENGTH_UNKNOWN);server.send(200,"application/json","");server.sendContent_P(PSTR("{\"status\":\"ok\",\"max\":6,\"screens\":["));
    bool first=true;
    for(uint8_t slot=1;slot<=ScreenLibrary::count&&server.client().connected();++slot){WidgetLayout layout;auto result=ScreenLibrary::read(slot,layout);if(result==ScreenLibrary::Result::missing)continue;char row[ScreenListJson::RowCapacity];
        size_t len=result==ScreenLibrary::Result::ok?ScreenListJson::row(row,sizeof row,first,slot,layout):0;if(!len)len=ScreenListJson::invalidRow(row,sizeof row,first,slot);
        if(len){server.sendContent(row,len);first=false;}yield();}
    if(server.client().connected()){server.sendContent_P(PSTR("]}"));server.chunkedResponseFinalize();}
}
void getScreens(Webserver* w){if(requireLocalRequest(w))screenList(w);}
void postScreen(Webserver* w){
    if(!requireLocalRequest(w))return;
    if(localOtaInProgress()){failScreen(w,409,F("Идёт обновление прошивки"));return;}
    Integrations::update(millis(),false);MediaManager::suspendForTransfer();
    if(!screenMemoryReady()){failScreen(w,503,F("Недостаточно памяти; экраны не изменены"));return;}
    ScreenLibrary::Result result=ScreenLibrary::Result::invalid;uint8_t slot=0;WidgetLayout layout;bool applyRequested=false;
    {const auto body=w->raw().arg("plain");JsonDocument d;
        if(body.length()>768){failScreen(w,400,F("Некорректная команда экрана"));return;}
        const auto parse=deserializeJson(d,body);if(parse==DeserializationError::NoMemory||d.overflowed()){failScreen(w,503,F("Недостаточно памяти; экраны не изменены"));return;}
        if(parse||!d.is<JsonObject>()){failScreen(w,400,F("Некорректная команда экрана"));return;}
        auto o=d.as<JsonObjectConst>();if(!o["slot"].is<uint8_t>()||!ScreenLibrary::validSlot(o["slot"].as<uint8_t>())||!o["action"].is<const char*>()){failScreen(w,400,F("Некорректный слот или действие"));return;}
        slot=o["slot"].as<uint8_t>();auto action=o["action"].as<JsonString>();if(!Settings::validText(action.c_str(),action.size())){failScreen(w,400,F("Некорректное действие"));return;}
        if(action.size()==4&&strcmp(action.c_str(),"save")==0){
            layout=settings.layout;
            if(o.size()!=2){if(o.size()!=5||!o.containsKey("layoutSlots")||!o.containsKey("layoutRects")||!o.containsKey("layoutTitle")||WidgetLayoutJson::apply(o,layout)!=WidgetLayoutJson::Result::ok){failScreen(w,400,F("Некорректная область или наложение виджетов"));return;}}
            if(!layout.title[0]){failScreen(w,400,F("Укажите название экрана"));return;}result=ScreenLibrary::save(slot,layout);
        }else if(action.size()==5&&strcmp(action.c_str(),"apply")==0&&o.size()==2){result=ScreenLibrary::read(slot,layout);applyRequested=true;}
        else if(action.size()==6&&strcmp(action.c_str(),"delete")==0&&o.size()==2)result=ScreenLibrary::remove(slot);
    } // release request JSON and copy of body before candidate/serializer allocation
    if(result==ScreenLibrary::Result::ok&&applyRequested){
        if(!screenMemoryReady()){failScreen(w,503,F("Недостаточно памяти; настройки не изменены"));return;}
        SettingsWrite::Candidate candidate(new(std::nothrow) Settings(settings));
        if(!candidate||!candidate->textMatches(settings)){failScreen(w,503,F("Недостаточно памяти; настройки не изменены"));return;}
        candidate->layout=layout;candidate->theme="widgets";
        if(candidate->theme!="widgets"){failScreen(w,503,F("Недостаточно памяти; настройки не изменены"));return;}
        String error;const auto committed=SettingsWrite::commit(candidate,settings,screenMemoryReady(),MediaManager::validWeatherMedia,error);
        if(committed==SettingsWrite::Result::lowMemory){failScreen(w,503,F("Недостаточно памяти; настройки не изменены"));return;}
        if(committed!=SettingsWrite::Result::ok){failScreen(w,507,F("Не удалось применить экран"));return;}
        App::settingsChanged();
    }
    if(result==ScreenLibrary::Result::ok){screenList(w);return;}
    if(result==ScreenLibrary::Result::missing){failScreen(w,404,F("Экран не найден"));return;}
    if(result==ScreenLibrary::Result::storage){failScreen(w,507,F("Ошибка хранилища экранов"));return;}
    failScreen(w,400,F("Некорректный или повреждённый экран"));
}
}
void registerScreenApi(Webserver* w){
    // @openapi {get} /screens version=v1 group=Appearance summary="List six saved custom LCD screens" requiresAuth=false
    // responses=200:application/json,401:application/json,403:application/json,503:application/json
    w->raw().on(F("/api/v1/screens"),HTTP_GET,[w](){getScreens(w);});
    // @openapi {post} /screens version=v1 group=Appearance summary="Save, apply or delete one custom LCD screen" requiresAuth=false
    // requestBody=application/json responses=200:application/json,400:application/json,401:application/json,403:application/json,404:application/json,507:application/json
    w->raw().on(F("/api/v1/screens"),HTTP_POST,[w](){postScreen(w);});
}
