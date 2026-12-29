// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * GeekMagic Open Firmware
 * Copyright (C) 2026 Times-Z
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <Arduino.h>
#include <Logger.h>
#include <ArduinoJson.h>
#include <Updater.h>
#include <user_interface.h>
#include <new>
#include <utility>
#include <umm_malloc/umm_heap_select.h>

#include "web/Webserver.h"
#include "web/Api.h"
#include "web/ScreenApi.h"
#include "display/DisplayManager.h"
#include "display/MediaSettingsCommit.h"
#include "display/MediaManager.h"
#include "display/Gif.h"
#include "display/MediaListJson.h"
#include "display/MediaTransfer.h"
#include "display/MediaRuntimePolicy.h"
#include "display/MediaUploadState.h"

#include "config/ConfigManager.h"
#include "wireless/WiFiManager.h"
#include "ntp/NTPClient.h"
#include "app/Settings.h"
#include "app/SettingsWrite.h"
#include "app/AppearanceProfiles.h"
#include "app/Weather.h"
#include "app/App.h"
#include "app/OtaSession.h"
#include "app/Timer.h"
#include "app/SmartTools.h"
#include "app/SettingsBackup.h"
#include "app/SmartAutomation.h"
#include "app/Integrations.h"
#include "app/LocalAccess.h"
#include "app/OptionalAuth.h"
#include "app/OptionalAuthPolicy.h"
#include "project_version.h"

extern ConfigManager configManager;
extern WiFiManager* wifiManager;
extern NTPClient* ntpClient;
extern bool recoveryFilesystemOnly;

static SafeOta::Session otaSession;
static bool otaSeenFile=false;
static bool otaError = false;
static size_t otaSize = 0;
static String otaStatus;
static volatile bool otaInProgress = false;
static volatile bool otaCancelRequested = false;
static size_t otaTotal = 0;

bool requireLocalRequest(Webserver*);
static void handleAuthStatus(Webserver*);
static void handleAuthSettings(Webserver*);
static bool settingsWriteReady();
static void releaseForSettingsWrite();
static void handleAuthVerify(Webserver*);
static void handleSettingsGet(Webserver*);
static void handleSettingsSet(Webserver*);
static void handleDevice(Webserver*);
static void handlePreview(Webserver*);
static void handleBackupGet(Webserver*);
static void handleBackupSet(Webserver*);
static void handleAutomationGet(Webserver*);
static void handleAutomationSet(Webserver*);
static void handleToolsGet(Webserver*);
static void handleToolsSet(Webserver*);
static void handleIntegrationsGet(Webserver*);
static void handleIntegrationsSet(Webserver*);
static void handleProfilesGet(Webserver*);
static void handleProfilesSet(Webserver*);
static void handleWeatherRefresh(Webserver*);
static void handleTimerGet(Webserver*);
static void handleTimerSet(Webserver*);

static constexpr int OTA_TEXT_X_OFFSET = 50;
static constexpr int OTA_TEXT_Y_OFFSET = 80;
static constexpr int OTA_LOADING_Y_OFFSET = 110;

void handleDeleteGif(Webserver* webserver);
static void handleMediaUploadFinished(Webserver* webserver);
static void handleMediaClear(Webserver* webserver);
static void handleMediaFile(Webserver* webserver);
static void handleMediaRename(Webserver* webserver);

static constexpr int WIFI_CONNECT_TIMEOUT_MS = 15000;
static constexpr size_t NTP_CONFIG_DOC_SIZE = 512;


/**
 * @brief Register API endpoints for the webserver
 * @param webserver Pointer to the Webserver instance
 *
 * @return void
 */
void registerApiEndpoints(Webserver* webserver) {
    Logger::info("Registering API endpoints", "API");
    registerScreenApi(webserver);

    webserver->raw().on(F("/api/v1/auth/status"),HTTP_GET,[webserver](){handleAuthStatus(webserver);});
    webserver->raw().on(F("/api/v1/auth/settings"),HTTP_POST,[webserver](){handleAuthSettings(webserver);});
    webserver->raw().on(F("/api/v1/auth/verify"),HTTP_POST,[webserver](){handleAuthVerify(webserver);});
    webserver->raw().on(F("/api/v1/settings"),HTTP_GET,[webserver](){handleSettingsGet(webserver);});
    webserver->raw().on(F("/api/v1/settings"),HTTP_POST,[webserver](){handleSettingsSet(webserver);});
    // @openapi {get} /profiles version=v1 group=Appearance summary="List saved appearance profiles" requiresAuth=false
    // responses=200:application/json,401:application/json,403:application/json
    webserver->raw().on(F("/api/v1/profiles"),HTTP_GET,[webserver](){handleProfilesGet(webserver);});
    // @openapi {post} /profiles version=v1 group=Appearance summary="Save, apply or delete one appearance profile" requiresAuth=false
    // requestBody=application/json responses=200:application/json,400:application/json,401:application/json,403:application/json,404:application/json,507:application/json
    webserver->raw().on(F("/api/v1/profiles"),HTTP_POST,[webserver](){handleProfilesSet(webserver);});
    webserver->raw().on(F("/api/v1/device"),HTTP_GET,[webserver](){handleDevice(webserver);});
    webserver->raw().on(F("/api/v1/preview"),HTTP_GET,[webserver](){handlePreview(webserver);});
    webserver->raw().on(F("/api/v1/backup"),HTTP_GET,[webserver](){handleBackupGet(webserver);});
    webserver->raw().on(F("/api/v1/backup"),HTTP_POST,[webserver](){handleBackupSet(webserver);});
    webserver->raw().on(F("/api/v1/automation"),HTTP_GET,[webserver](){handleAutomationGet(webserver);});
    webserver->raw().on(F("/api/v1/automation"),HTTP_POST,[webserver](){handleAutomationSet(webserver);});
    webserver->raw().on(F("/api/v1/tools"),HTTP_GET,[webserver](){handleToolsGet(webserver);});
    webserver->raw().on(F("/api/v1/tools"),HTTP_POST,[webserver](){handleToolsSet(webserver);});
    webserver->raw().on(F("/api/v1/integrations"),HTTP_GET,[webserver](){handleIntegrationsGet(webserver);});
    webserver->raw().on(F("/api/v1/integrations"),HTTP_POST,[webserver](){handleIntegrationsSet(webserver);});
    webserver->raw().on(F("/api/v1/weather/refresh"),HTTP_POST,[webserver](){handleWeatherRefresh(webserver);});
    webserver->raw().on(F("/api/v1/timer"),HTTP_GET,[webserver](){handleTimerGet(webserver);});
    webserver->raw().on(F("/api/v1/timer"),HTTP_POST,[webserver](){handleTimerSet(webserver);});
    // @openapi {get} /wifi/scan version=v1 group=WiFi summary="Scan available WiFi networks" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/wifi/scan"), HTTP_GET, [webserver]() { handleWifiScan(webserver); });

    // @openapi {post} /wifi/connect version=v1 group=WiFi summary="Connect to a WiFi network" requiresAuth=false
    // requestBody=application/json requestBodySchema=ssid:string,password:string
    // example={"ssid":"MyNetwork","password":"password123"}
    // responses=200:application/json,400:application/json,403:application/json
    webserver->raw().on(F("/api/v1/wifi/connect"), HTTP_POST, [webserver]() { handleWifiConnect(webserver); });

    // @openapi {get} /wifi/status version=v1 group=WiFi summary="Get WiFi connection status" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/wifi/status"), HTTP_GET, [webserver]() { handleWifiStatus(webserver); });

    // @openapi {post} /ntp/sync version=v1 group=NTP summary="Trigger NTP sync" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/ntp/sync"), HTTP_POST, [webserver]() { handleNtpSync(webserver); });

    // @openapi {get} /ntp/status version=v1 group=NTP summary="Get NTP status" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/ntp/status"), HTTP_GET, [webserver]() { handleNtpStatus(webserver); });

    // @openapi {get} /ntp/config version=v1 group=NTP summary="Get NTP configuration" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/ntp/config"), HTTP_GET, [webserver]() { handleNtpConfigGet(webserver); });

    // @openapi {post} /ntp/config version=v1 group=NTP summary="Set NTP configuration" requiresAuth=false
    // requestBody=application/json requestBodySchema=ntp_server:string example={"ntp_server":"pool.ntp.org"}
    // responses=200:application/json,400:application/json,403:application/json
    webserver->raw().on(F("/api/v1/ntp/config"), HTTP_POST, [webserver]() { handleNtpConfigSet(webserver); });

    // @openapi {get} /display/rotation version=v1 group=Display summary="Get display rotation" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/display/rotation"), HTTP_GET, [webserver]() { handleDisplayRotationGet(webserver); });

    // @openapi {post} /display/rotation version=v1 group=Display summary="Set display rotation" requiresAuth=false
    // requestBody=application/json requestBodySchema=rotation:integer example={"rotation":4}
    // responses=200:application/json,400:application/json,403:application/json
    webserver->raw().on(F("/api/v1/display/rotation"), HTTP_POST, [webserver]() { handleDisplayRotationSet(webserver); });

    // @openapi {post} /reboot version=v1 group=System summary="Reboot the device" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/reboot"), HTTP_POST, [webserver]() { handleReboot(webserver); });

    // @openapi {post} /ota/fw version=v1 group=OTA summary="Upload firmware (OTA)" requiresAuth=false
    // requestBody=multipart/form-data responses=200:application/json,403:application/json
    webserver->raw().on(
        F("/api/v1/ota/fw"), HTTP_POST, [webserver]() { handleOtaFinished(webserver); },
        [webserver]() { handleOtaUpload(webserver, U_FLASH); });

    // @openapi {post} /ota/fs version=v1 group=OTA summary="Upload filesystem (OTA)" requiresAuth=false
    // requestBody=multipart/form-data responses=200:application/json,403:application/json
    webserver->raw().on(
        F("/api/v1/ota/fs"), HTTP_POST, [webserver]() { handleOtaFinished(webserver); },
        [webserver]() { handleOtaUpload(webserver, U_FS); });

    // @openapi {get} /ota/status version=v1 group=OTA summary="Get OTA status" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/ota/status"), HTTP_GET, [webserver]() { handleOtaStatus(webserver); });

    // @openapi {post} /ota/cancel version=v1 group=OTA summary="Cancel OTA" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/ota/cancel"), HTTP_POST, [webserver]() { handleOtaCancel(webserver); });

    // @openapi {post} /gif version=v1 group=GIF summary="Upload a GIF" requiresAuth=false
    // requestBody=multipart/form-data responses=200:application/json,403:application/json
    webserver->raw().on(
        F("/api/v1/gif"), HTTP_POST, [webserver]() { handleMediaUploadFinished(webserver); },
        [webserver]() { handleGifUpload(webserver); });

    // @openapi {post} /gif/play version=v1 group=GIF summary="Play a GIF by name" requiresAuth=false
    // requestBody=application/json requestBodySchema=name:string example={"name":"animation.gif"}
    // responses=200:application/json,400:application/json,403:application/json,404:application/json
    webserver->raw().on(F("/api/v1/gif/play"), HTTP_POST, [webserver]() { handlePlayGif(webserver); });

    // @openapi {post} /gif/stop version=v1 group=GIF summary="Stop GIF playback" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/gif/stop"), HTTP_POST, [webserver]() { handleStopGif(webserver); });

    // @openapi {delete} /gif version=v1 group=GIF summary="Delete a GIF by name" requiresAuth=false
    // requestBody=application/json requestBodySchema=name:string example={"name":"animation.gif"}
    // responses=200:application/json,400:application/json,403:application/json,404:application/json
    webserver->raw().on(F("/api/v1/gif"), HTTP_DELETE, [webserver]() { handleDeleteGif(webserver); });

    // @openapi {get} /gif version=v1 group=GIF summary="List GIFs" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/gif"), HTTP_GET, [webserver]() { handleListGifs(webserver); });
    // /gif remains a backwards-compatible alias for JPG and GIF album media.
    webserver->raw().on(F("/api/v1/media"), HTTP_GET, [webserver]() { handleListGifs(webserver); });
    webserver->raw().on(F("/api/v1/media"), HTTP_POST, [webserver]() { handleMediaUploadFinished(webserver); },
                       [webserver]() { handleGifUpload(webserver); });
    webserver->raw().on(F("/api/v1/media"), HTTP_DELETE, [webserver]() { handleDeleteGif(webserver); });
    webserver->raw().on(F("/api/v1/media/play"), HTTP_POST, [webserver]() { handlePlayGif(webserver); });
    webserver->raw().on(F("/api/v1/media/stop"), HTTP_POST, [webserver]() { handleStopGif(webserver); });
    webserver->raw().on(F("/api/v1/media/clear"), HTTP_POST, [webserver]() { handleMediaClear(webserver); });
    webserver->raw().on(F("/api/v1/media/file"), HTTP_GET, [webserver]() { handleMediaFile(webserver); });
    webserver->raw().on(F("/api/v1/media/rename"), HTTP_POST, [webserver]() { handleMediaRename(webserver); });


    // @openapi {get} /logs version=v1 group=System summary="Get recent logs" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/logs"), HTTP_GET, [webserver]() { handleLogsGet(webserver); });

    // @openapi {get} /logs/download version=v1 group=System summary="Download logs as text file" requiresAuth=false
    // responses=200:text/plain,403:application/json
    webserver->raw().on(F("/api/v1/logs/download"), HTTP_GET, [webserver]() { handleLogsDownload(webserver); });

    // @openapi {post} /logs/clear version=v1 group=System summary="Clear log buffer" requiresAuth=false
    // responses=200:application/json,403:application/json
    webserver->raw().on(F("/api/v1/logs/clear"), HTTP_POST, [webserver]() { handleLogsClear(webserver); });

    webserver->raw().onNotFound([webserver]() {
        webserver->raw().keepAlive(false);
        if (webserver->raw().method() == HTTP_OPTIONS) {
            webserver->raw().send(403,"text/plain",F("Локальный доступ"));
        } else webserver->raw().send(HTTP_CODE_NOT_FOUND,"text/plain",F("Не найдено"));
    });
}

/**
 * @brief Set CORS headers for API responses
 * @param webserver Pointer to the Webserver instance
 *
 * @return void
 */
void setCorsHeaders(Webserver* webserver) {
    webserver->raw().keepAlive(false);
    // No CORS grant. Prevent cached confidential local-network state.
    webserver->raw().sendHeader("Cache-Control","no-store");
}

// The local-network/CSRF gate always applies. Optional user protection
// adds bearer verification, disabled by default.
static bool localAllowed(Webserver* w){w->raw().keepAlive(false);return LocalAccess::allowed(w->raw());}
static bool recoveryFsUpload(Webserver* w){
    return recoveryFilesystemOnly && WiFi.getMode()==WIFI_AP && w->raw().uri().equals(F("/api/v1/ota/fs"));
}
static bool recoveryRouteAllowed(Webserver* w){
    if(!recoveryFilesystemOnly)return true;
    const String& uri=w->raw().uri();
    return uri.equals(F("/api/v1/ota/fs"))||uri.equals(F("/api/v1/ota/fw"))||uri.equals(F("/api/v1/ota/status"))||
           uri.equals(F("/api/v1/ota/cancel"))||uri.equals(F("/api/v1/auth/verify"))||uri.equals(F("/api/v1/device"));
}
static bool validateLocalRequest(Webserver* w){
    return localAllowed(w)&&recoveryRouteAllowed(w)&&(recoveryFsUpload(w)||OptionalAuth::permits(w->raw()));
}
static int accessFailureCode(Webserver* w){
    if(!localAllowed(w))return 403;
    return recoveryRouteAllowed(w)?401:409;
}
static const __FlashStringHelper* accessFailureMessage(Webserver* w){
    int code=accessFailureCode(w);
    if(code==403){
        switch(LocalAccess::decision(w->raw())){
            case LocalAccess::Decision::method:return F("Метод локального API запрещён");
            case LocalAccess::Decision::subnet:return F("Подключитесь к той же локальной сети, что и куб");
            case LocalAccess::Decision::host:return F("Откройте веб-панель по числовому IP куба");
            case LocalAccess::Decision::origin:return F("Источник запроса не совпадает с адресом куба");
            case LocalAccess::Decision::site:return F("Запрос с другой страницы заблокирован");
            case LocalAccess::Decision::marker:return F("Отсутствует заголовок локального запроса. Обновите страницу панели");
            default:return F("Доступ разрешён только из локальной сети");
        }
    }
    return code==409?F("Сначала восстановите файловую систему"):F("Неверный или отсутствующий токен");
}
bool requireLocalRequest(Webserver* w){
    if(validateLocalRequest(w))return true;
    JsonDocument d;d["status"]="error";d["message"]=accessFailureMessage(w);
    String json;serializeJson(d,json);w->raw().send(accessFailureCode(w),"application/json",json);return false;
}

namespace {
void reply(Webserver* w,int code,JsonDocument& d){
    String out;
    const auto expected=measureJson(d);
    if(d.overflowed()||!expected||!out.reserve(expected)||serializeJson(d,out)!=expected||out.length()!=expected){
        setCorsHeaders(w);w->raw().send(503,"application/json",F("{\"status\":\"error\",\"message\":\"Недостаточно памяти\"}"));return;
    }
    setCorsHeaders(w);w->raw().send(code,"application/json",out);
}
void fail(Webserver* w,int code,const __FlashStringHelper* message){
    JsonDocument d;d["status"]="error";d["message"]=message;reply(w,code,d);
}
void fail(Webserver* w,int code,const String& message){
    JsonDocument d;d["status"]="error";d["message"]=message;reply(w,code,d);
}
}
static void authResult(Webserver* w,bool authenticated){
    JsonDocument d;d["enabled"]=OptionalAuth::enabled();d["authenticated"]=authenticated;
    reply(w,200,d);
}
static void handleAuthStatus(Webserver* w){
    if(!localAllowed(w)){fail(w,403,accessFailureMessage(w));return;}
    authResult(w,OptionalAuth::permits(w->raw()));
}
static void handleAuthVerify(Webserver* w){
    if(!requireLocalRequest(w))return;
    authResult(w,true);
}
static void handleAuthSettings(Webserver* w){
    if(!requireLocalRequest(w))return;
    if(recoveryFilesystemOnly||otaInProgress){fail(w,409,F("Сначала завершите восстановление или обновление"));return;}
    releaseForSettingsWrite();if(!settingsWriteReady()){fail(w,503,F("Недостаточно памяти"));return;}
    const auto body=w->raw().arg("plain");JsonDocument d;
    if(body.length()>512||deserializeJson(d,body)||d.overflowed()||!d["enabled"].is<bool>()){fail(w,400,F("Некорректная настройка токена"));return;}
    bool enable=d["enabled"].as<bool>();String token;
    if(d.containsKey("token")){
        const auto text=d["token"].as<JsonString>();
        if(!d["token"].is<const char*>()||!OptionalAuthPolicy::validSecret(text.c_str(),text.size())){fail(w,400,F("Токен: от 12 до 64 печатных ASCII символов без пробелов"));return;}
        token=text.c_str();
    }
    if(enable&&!OptionalAuth::enabled()&&token.isEmpty()){fail(w,400,F("Введите новый токен"));return;}
    d.clear();
    if(!OptionalAuth::configureFromRequest(w->raw(),enable,token)){fail(w,507,F("Не удалось сохранить защиту"));return;}
    authResult(w,true);
}

static bool settingsWriteReady(){
    // Reset high-water painting only here, then check current stack headroom.
    // The historic low-water mark alone would permanently reject later saves.
    ESP.resetFreeContStack();
    return ESP.getFreeHeap()>=12000u&&ESP.getMaxFreeBlockSize()>=4000u&&ESP.getFreeContStack()>=1450u;
}
static void releaseForSettingsWrite(){
    Integrations::update(millis(),false);
    MediaManager::suspendForTransfer();
}
static bool reconcileSettingsForApi(Webserver* w){
    if(!configManager.secure.weatherPending())return true;
    releaseForSettingsWrite();
    if(!settingsWriteReady()){fail(w,503,F("Недостаточно памяти для восстановления настроек"));return false;}
    if(settings.load()){App::settingsChanged();return true;}
    if(configManager.secure.weatherPending()){
        fail(w,507,F("Не завершено сохранение погодного ключа. Повторите после восстановления"));return false;
    }
    if(LittleFS.exists("/settings.json")){fail(w,507,F("Не удалось прочитать сохранённые настройки"));return false;}
    return true;
}
static void handleSettingsGet(Webserver* w){
    if(!requireLocalRequest(w)||!reconcileSettingsForApi(w))return;
    if(ESP.getFreeHeap()<5500u){fail(w,503,F("Недостаточно памяти для настроек"));return;}
    JsonDocument d;settings.json(d.to<JsonObject>());if(d.overflowed()){fail(w,503,F("Недостаточно памяти"));return;}reply(w,200,d);
}
static void handleSettingsSet(Webserver* w){
    if(!requireLocalRequest(w)||!reconcileSettingsForApi(w))return;
    if(otaInProgress){fail(w,409,F("Идёт обновление прошивки"));return;}
    releaseForSettingsWrite();
    if(!settingsWriteReady()){fail(w,503,F("Недостаточно памяти для сохранения; настройки не изменены"));return;}
    SettingsWrite::Candidate candidate;String error;SettingsWrite::Result result;
    {
        const auto body=w->raw().arg("plain");
        result=SettingsWrite::prepare(body,settings,candidate,error);
    } // request copy and parse doc released before serializer/NVS commit
    if(result==SettingsWrite::Result::ok)result=SettingsWrite::commit(candidate,settings,settingsWriteReady(),MediaManager::validWeatherMedia,error);
    if(result==SettingsWrite::Result::lowMemory){fail(w,503,F("Недостаточно памяти для сохранения; настройки не изменены"));return;}
    if(result==SettingsWrite::Result::storage){if(configManager.secure.weatherPending())fail(w,507,F("Не завершено сохранение погодного ключа; повторите позже"));else fail(w,507,F("Не удалось сохранить настройки"));return;}
    if(result!=SettingsWrite::Result::ok){if(error.isEmpty())fail(w,400,F("Некорректный JSON настроек"));else fail(w,400,error);return;}
    App::settingsChanged();
    // Durable commit acknowledged without allocating a second full settings
    // JSON while the SDK is still retaining the request. GET /settings is authoritative.
    setCorsHeaders(w);w->raw().send(200,"application/json",F("{\"status\":\"ok\"}"));
}
static void profilesReply(Webserver* w){
    if(ESP.getFreeHeap()<8500u){fail(w,503,F("Недостаточно памяти"));return;}
    JsonDocument d;d["status"]="ok";auto list=d["profiles"].to<JsonArray>();
    for(uint8_t slot=1;slot<=AppearanceProfiles::count;slot++){
        Settings candidate=settings;String name,error;
        auto result=AppearanceProfiles::read(slot,candidate,name,error);
        if(result==AppearanceProfiles::Result::missing)continue;
        auto item=list.add<JsonObject>();item["slot"]=slot;
        if(result==AppearanceProfiles::Result::ok){item["name"]=name;item["theme"]=candidate.theme;}
        else{item["name"]=F("Повреждённый профиль");item["invalid"]=true;}
    }
    reply(w,200,d);
}
static void handleProfilesGet(Webserver* w){if(requireLocalRequest(w))profilesReply(w);}
static void handleProfilesSet(Webserver* w){
    if(!requireLocalRequest(w)||!reconcileSettingsForApi(w))return;
    releaseForSettingsWrite();if(!settingsWriteReady()){fail(w,503,F("Недостаточно памяти"));return;}
    if(otaInProgress){fail(w,409,F("Идёт обновление прошивки"));return;}
    const auto body=w->raw().arg("plain");JsonDocument d;
    if(body.length()>512||deserializeJson(d,body)||d.overflowed()||!d.is<JsonObject>()){
        fail(w,400,F("Некорректная команда профиля"));return;
    }
    uint8_t slot=0;
    const auto action=AppearanceProfiles::parseRequest(d.as<JsonObjectConst>(),slot);
    AppearanceProfiles::Result result=AppearanceProfiles::Result::invalid;
    if(action==AppearanceProfiles::Action::save){
        result=AppearanceProfiles::save(slot,d["name"].as<const char*>(),settings);
    }else if(action==AppearanceProfiles::Action::remove){
        result=AppearanceProfiles::remove(slot);
    }else if(action==AppearanceProfiles::Action::apply){
        SettingsWrite::Candidate candidate(new(std::nothrow) Settings(settings));String name,error;
        if(!candidate||!candidate->textMatches(settings)){fail(w,503,F("Недостаточно памяти"));return;}
        result=AppearanceProfiles::read(slot,*candidate,name,error);
        if(result==AppearanceProfiles::Result::ok){
            d.clear();
            auto commit=SettingsWrite::commit(candidate,settings,settingsWriteReady(),MediaManager::validWeatherMedia,error);
            if(commit!=SettingsWrite::Result::ok){fail(w,commit==SettingsWrite::Result::lowMemory?503:507,F("Не удалось сохранить оформление"));return;}
            App::settingsChanged();
        }
    }
    if(result==AppearanceProfiles::Result::ok){profilesReply(w);return;}
    if(result==AppearanceProfiles::Result::missing){fail(w,404,F("Профиль не найден"));return;}
    if(result==AppearanceProfiles::Result::storage){fail(w,507,F("Не удалось сохранить профиль"));return;}
    fail(w,400,F("Некорректный или повреждённый профиль"));
}
static void weatherJson(JsonObject obj){
    auto& weather=Weather::data();
    obj["available"]=weather.available;obj["temp"]=weather.temp;obj["humidity"]=weather.humidity;
    obj["description"]=weather.description;obj["city"]=weather.city;obj["code"]=weather.code;obj["status"]=weather.status;
    obj["updated"]=weather.updated;obj["timezoneAvailable"]=weather.timezoneAvailable;obj["timezoneMinutes"]=weather.timezoneMinutes;
    auto list=obj["forecast"].to<JsonArray>();
    for(unsigned i=0;i<weather.forecastCount;i++){
        auto item=list.add<JsonObject>();item["day"]=weather.forecast[i].day;item["temp"]=weather.forecast[i].temp;item["minTemp"]=weather.forecast[i].minTemp;item["code"]=weather.forecast[i].code;
    }
    Weather::extendedJson(obj);
}
static void toolsJson(JsonObject o,uint32_t now){
    auto state=SmartTools::snapshot(now);
    o["mode"]=SmartTools::modeName(state.mode);o["state"]=SmartTools::stateName(state.state);
    o["seconds"]=state.seconds;o["durationSeconds"]=state.durationSeconds;o["phase"]=state.phase==SmartTools::Phase::Work?"work":"break";
    o["alertActive"]=state.alertActive;o["alertLabel"]=state.alertLabel;
}
static void previewTimerJson(JsonObject o,uint32_t now){
    o["state"]=countdownTimer.stateName();o["remainingSeconds"]=countdownTimer.remainingSeconds(now);o["durationSeconds"]=countdownTimer.durationSeconds();
}
static void handlePreview(Webserver* w){
    if(!requireLocalRequest(w))return;
    if(ESP.getFreeHeap()<12000||ESP.getMaxFreeBlockSize()<3500){fail(w,503,F("Недостаточно памяти для предпросмотра; остановите GIF"));return;}
    JsonDocument d;auto now=millis();const auto utc=time(nullptr);const auto& wt=Weather::data();
    const auto& active=App::effectiveSettings();int offset=active.timezoneAuto&&wt.timezoneAvailable?wt.timezoneMinutes:active.timezone;
    auto local=utc+offset*60;struct tm t{};gmtime_r(&local,&t);
    active.json(d["settings"].to<JsonObject>());
    d["activeTheme"]=active.theme;d["utc"]=utc;d["ip"]=wifiManager?wifiManager->getIP().toString():"";d["now"]=now;d["actualBrightness"]=App::actualBrightness();d["rotation"]=configManager.getLCDRotationSafe();
    auto tm=d["time"].to<JsonObject>();tm["year"]=t.tm_year+1900;tm["month"]=t.tm_mon+1;tm["day"]=t.tm_mday;tm["hour"]=t.tm_hour;tm["minute"]=t.tm_min;tm["second"]=t.tm_sec;tm["weekday"]=t.tm_wday;tm["yday"]=t.tm_yday;tm["synced"]=utc>=1600000000;
    weatherJson(d["weather"].to<JsonObject>());previewTimerJson(d["timer"].to<JsonObject>(),now);toolsJson(d["tools"].to<JsonObject>(),now);
    auto media=d["activeMedia"].to<JsonObject>();const auto overlay=MediaManager::currentWeather();media["name"]=MediaManager::active()?MediaManager::current():overlay;media["overlay"]=!overlay.isEmpty();
    Integrations::json(d["integrations"].to<JsonObject>(),now);
    if(d.overflowed()){fail(w,503,F("Недостаточно памяти для предпросмотра"));return;}
    reply(w,200,d);
}
static void backupReply(Webserver* w){
    if(ESP.getFreeHeap()<8000){fail(w,503,F("Недостаточно памяти для резервной копии"));return;}
    JsonDocument d;if(!SettingsBackup::snapshot(settings,d.to<JsonObject>())||d.overflowed()){fail(w,503,F("Недостаточно памяти"));return;}
    reply(w,200,d);
}
static void handleBackupGet(Webserver* w){if(requireLocalRequest(w))backupReply(w);}
static void handleBackupSet(Webserver* w){
    if(!requireLocalRequest(w)||!reconcileSettingsForApi(w))return;
    if(otaInProgress){fail(w,409,F("Идёт обновление прошивки"));return;}
    releaseForSettingsWrite();if(!settingsWriteReady()){fail(w,503,F("Недостаточно памяти"));return;}
    SettingsWrite::Candidate candidate(new(std::nothrow) Settings(settings));String error;
    if(!candidate||!candidate->textMatches(settings)){fail(w,503,F("Недостаточно памяти"));return;}
    {
        JsonDocument d;const auto body=w->raw().arg("plain");
        if(body.length()>4096||deserializeJson(d,body)||d.overflowed()||!d.is<JsonObject>()){fail(w,400,F("Некорректная копия настроек"));return;}
        if(!SettingsBackup::restore(d.as<JsonObjectConst>(),*candidate,error)){fail(w,400,error);return;}
    }
    auto result=SettingsWrite::commit(candidate,settings,settingsWriteReady(),MediaManager::validWeatherMedia,error);
    if(result!=SettingsWrite::Result::ok){fail(w,result==SettingsWrite::Result::lowMemory?503:507,F("Не удалось сохранить копию"));return;}
    App::settingsChanged();backupReply(w);
}
static void automationReply(Webserver* w){JsonDocument d;SmartAutomation::json(SmartAutomation::config(),d.to<JsonObject>());reply(w,200,d);}
static void handleAutomationGet(Webserver* w){if(requireLocalRequest(w))automationReply(w);}
static void handleAutomationSet(Webserver* w){
    if(!requireLocalRequest(w))return;
    if(otaInProgress){fail(w,409,F("Идёт обновление прошивки"));return;}
    if(ESP.getFreeHeap()<7000){fail(w,503,F("Недостаточно памяти: остановите GIF"));return;}
    JsonDocument d;auto body=w->raw().arg("plain");SmartAutomation::Config candidate;String error;
    if(body.length()>2048||deserializeJson(d,body)||d.overflowed()||!SmartAutomation::parse(d.as<JsonObjectConst>(),candidate,error)){fail(w,400,F("Некорректное расписание"));return;}
    if(!SmartAutomation::save(candidate)){fail(w,507,F("Не удалось сохранить расписание"));return;}
    SmartAutomation::assign(candidate);App::settingsChanged();automationReply(w);
}
static void toolsReply(Webserver* w){JsonDocument d;toolsJson(d.to<JsonObject>(),millis());reply(w,200,d);}
static void handleToolsGet(Webserver* w){if(requireLocalRequest(w))toolsReply(w);}
static void handleToolsSet(Webserver* w){
    if(!requireLocalRequest(w))return;
    if(otaInProgress){fail(w,409,F("Идёт обновление прошивки"));return;}
    JsonDocument d;auto body=w->raw().arg("plain");auto now=millis();
    if(body.length()>512||deserializeJson(d,body)||!d["action"].is<const char*>()){fail(w,400,F("Некорректная команда"));return;}
    const auto a=d["action"].as<JsonString>();if(!Settings::validText(a.c_str(),a.size())){fail(w,400,F("Некорректная команда"));return;}
    String action=a.c_str();bool ok=false;
    if(action=="start"&&d["mode"].is<const char*>()){
      auto mode=d["mode"].as<JsonString>();if(!Settings::validText(mode.c_str(),mode.size())){fail(w,400,F("Некорректный режим"));return;}
      String m=mode.c_str();uint32_t duration=1500,rest=300;
      bool keysOk=true;
      for(auto item:d.as<JsonObjectConst>()){
          auto k=item.key();if(!Settings::validText(k.c_str(),k.size())){keysOk=false;break;}
          String key=k.c_str();if(key!="action"&&key!="mode"&&!(m=="timer"&&key=="durationSeconds")&&!(m=="pomodoro"&&(key=="workSeconds"||key=="breakSeconds"))){keysOk=false;break;}
      }
      if(!keysOk){fail(w,400,F("Лишние параметры команды"));return;}
      auto validNumber=[&](const char* key,uint32_t& v){if(!d.containsKey(key))return true;if(!d[key].is<uint32_t>())return false;v=d[key].as<uint32_t>();return true;};
      if(m=="timer"){duration=uint32_t(settings.timerMin)*60;ok=validNumber("durationSeconds",duration)&&SmartTools::start(SmartTools::Mode::Timer,now,duration);}
      else if(m=="pomodoro")ok=validNumber("workSeconds",duration)&&validNumber("breakSeconds",rest)&&SmartTools::start(SmartTools::Mode::Pomodoro,now,duration,rest);
      else if(m=="stopwatch")ok=SmartTools::start(SmartTools::Mode::Stopwatch,now);
    }else if(d.size()==1&&action=="pause")ok=SmartTools::pause(now);
    else if(d.size()==1&&action=="resume")ok=SmartTools::resume(now);
    else if(d.size()==1&&action=="reset"){SmartTools::reset();ok=true;}
    else if(d.size()==1&&action=="dismiss"){SmartTools::dismiss();ok=true;}
    if(!ok){fail(w,400,F("Команда недоступна или длительность вне диапазона"));return;}
    App::invalidate();toolsReply(w);
}
static void integrationsReply(Webserver* w){JsonDocument d;Integrations::json(d.to<JsonObject>(),millis());reply(w,200,d);}
static void handleIntegrationsGet(Webserver* w){if(requireLocalRequest(w))integrationsReply(w);}
static void handleIntegrationsSet(Webserver* w){
    if(!requireLocalRequest(w))return;
    if(otaInProgress){fail(w,409,F("Идёт обновление прошивки"));return;}
    if(ESP.getFreeHeap()<6000){fail(w,503,F("Недостаточно памяти: остановите GIF"));return;}
    JsonDocument d;const auto body=w->raw().arg("plain");String error;
    if(body.length()>1024||deserializeJson(d,body)||!d.is<JsonObject>()){fail(w,400,F("Некорректные данные интеграции"));return;}
    if(!Integrations::apply(d.as<JsonObjectConst>(),millis(),error)){fail(w,400,error);return;}
    App::invalidate();integrationsReply(w);
}
static void handleDevice(Webserver* w){
    if(!requireLocalRequest(w))return;
    JsonDocument d;
    d["version"]=PROJECT_VER_STR;d["activeTheme"]=App::activeTheme();
    d["ip"]=wifiManager?wifiManager->getIP().toString():"";
    d["heap"]=ESP.getFreeHeap();d["wifi"]=WiFiManager::isConnected()?WiFiManager::getConnectedSSID():"";
    d["utc"]=time(nullptr);d["connected"]=WiFiManager::isConnected();
    d["uptimeSeconds"]=millis()/1000U;d["heapMaxBlock"]=ESP.getMaxFreeBlockSize();
    uint32_t iramFree,iramLargest;
    {HeapSelectIram select;iramFree=ESP.getFreeHeap();iramLargest=ESP.getMaxFreeBlockSize();}
    d["iramHeap"]=iramFree;d["iramMaxBlock"]=iramLargest;
    if(MediaManager::gifActive()){
        const auto& g=MediaManager::gifMetrics();
        d["gifFps10"]=g.fps10();d["gifTargetFps10"]=g.targetFps10();
        d["gifRenderMs"]=g.renderMs();d["gifSuspensions"]=g.suspensions;
    }
    d["actualBrightness"]=App::actualBrightness();d["resetReason"]=ESP.getResetReason();d["resetCode"]=ESP.getResetInfoPtr()?ESP.getResetInfoPtr()->reason:255;d["settingsStoragePending"]=configManager.secure.weatherPending();d["stackFreeMin"]=ESP.getFreeContStack();
    FSInfo stats{};if(!recoveryFilesystemOnly&&LittleFS.info(stats)&&stats.totalBytes>=stats.usedBytes)d["flashFree"]=stats.totalBytes-stats.usedBytes;
    if(WiFiManager::isConnected())d["rssi"]=WiFi.RSSI();else d["rssi"]=nullptr;
    weatherJson(d["weather"].to<JsonObject>());
    reply(w,200,d);
}
static void handleWeatherRefresh(Webserver* w){
    if(!requireLocalRequest(w))return;
    Weather::refresh();JsonDocument d;d["status"]="queued";reply(w,202,d);
}

static void timerJson(Webserver* w){
    JsonDocument d;auto now=millis();
    countdownTimer.update(now);
    d["state"]=countdownTimer.stateName();d["durationSeconds"]=countdownTimer.durationSeconds();
    d["remainingSeconds"]=countdownTimer.remainingSeconds(now);d["remainingMs"]=countdownTimer.remainingMs(now);
    d["generation"]=countdownTimer.generation();d["completed"]=countdownTimer.completed();
    reply(w,200,d);
}
static void handleTimerGet(Webserver* w){if(requireLocalRequest(w))timerJson(w);}
static void handleTimerSet(Webserver* w){
    if(!requireLocalRequest(w))return;
    JsonDocument d;const auto body=w->raw().arg("plain");
    if(body.length()>256||deserializeJson(d,body)||!d["action"].is<const char*>()){fail(w,400,F("Некорректная команда таймера"));return;}
    String action=d["action"].as<const char*>();auto now=millis();bool ok=false;
    if(action=="start"){
        if(d.containsKey("durationSeconds")&&!d["durationSeconds"].is<uint32_t>()){fail(w,400,F("Недопустимое время таймера"));return;}
        uint32_t n=d["durationSeconds"]|uint32_t(settings.timerMin)*60;
        ok=SmartTools::start(SmartTools::Mode::Timer,now,n);
    }else if(action=="pause"&&SmartTools::snapshot(now).mode==SmartTools::Mode::Timer)ok=SmartTools::pause(now);
    else if(action=="resume"&&SmartTools::snapshot(now).mode==SmartTools::Mode::Timer)ok=SmartTools::resume(now);
    else if(action=="reset"){SmartTools::selectTimer();SmartTools::reset();countdownTimer.setDuration(uint32_t(settings.timerMin)*60);ok=true;}
    if(!ok){fail(w,400,F("Команда недоступна для текущего состояния таймера"));return;}
    App::invalidate();timerJson(w);
}

/**
 * @brief OTA status endpoint
 */
void handleOtaStatus(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    JsonDocument doc;
    doc["inProgress"] = otaInProgress;
    doc["bytesWritten"] = otaSize;
    doc["totalBytes"] = otaTotal;
    doc["error"] = otaError;
    doc["message"] = otaStatus;

    String json;
    serializeJson(doc, json);

    setCorsHeaders(webserver);
    webserver->raw().send(HTTP_CODE_OK, "application/json", json);
}

/**
 * @brief OTA cancel endpoint
 */
void handleOtaCancel(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    otaCancelRequested = true;
    otaStatus = F("Запрошена отмена");

    JsonDocument doc;
    doc["status"] = "cancelling";
    doc["message"] = F("Запрос отмены принят");

    String json;
    serializeJson(doc, json);

    setCorsHeaders(webserver);
    webserver->raw().send(HTTP_CODE_OK, "application/json", json);
}

namespace {
using MediaValidation::Kind;
using MediaValidation::ImageInfo;
static constexpr const char* MEDIA_TEMP="/gif/.incoming";
static constexpr size_t MEDIA_RESERVE=16384; // two littlefs blocks for staged rename/metadata compaction
File mediaUpload;
MediaUploadState mediaStage;
String uploadName, uploadError;
int uploadErrorCode=400;
static void mediaJson(Webserver* w,int code,const char* status,const String& message="",const String& name=""){
    JsonDocument doc;
    doc["status"]=status;
    if(!message.isEmpty())doc["message"]=message;
    if(!name.isEmpty()){doc["filename"]=name;doc["file"]=name;}
    String json;serializeJson(doc,json);setCorsHeaders(w);w->raw().send(code,"application/json",json);
}
static void cleanupUpload(){
    if(mediaUpload)mediaUpload.close();
    if(mediaStage.started)LittleFS.remove(MEDIA_TEMP);
    mediaStage.reset();uploadName="";uploadError="";
    uploadErrorCode=400;
}
struct MediaTransferLease {
    bool engaged=false;
    explicit MediaTransferLease(bool start=true){if(start)engage();}
    void engage(){if(!engaged){MediaManager::suspendForTransfer();engaged=true;}}
    ~MediaTransferLease(){if(engaged)MediaManager::suspendForTransfer();}
};
static void failUpload(int code,const String& message){
    if(mediaUpload)mediaUpload.close();
    if(mediaStage.started)LittleFS.remove(MEDIA_TEMP);
    uploadErrorCode=code;uploadError=message;mediaStage.fail();
}
static String mediaName(const String& raw){return raw.substring(raw.lastIndexOf('/')+1);}
static bool readMediaName(Webserver* w,String& name) {
    auto body=w->raw().arg("plain");JsonDocument doc;
    if(body.length()>256||deserializeJson(doc,body)||!doc["name"].is<const char*>()) {
        mediaJson(w,400,"error",F("Укажите имя файла в JSON"));return false;
    }
    const char* raw=doc["name"];
    // Reject embedded NUL via JsonString size, not only strlen.
    if(MediaValidation::filenameKind(raw,doc["name"].as<JsonString>().size())==Kind::Invalid) {
        mediaJson(w,400,"error",F("Недопустимое имя файла JPG/GIF"));return false;
    }
    name=raw;return true;
}
}
// ESP8266WebServer's multipart callbacks and final handler all run inside
// one synchronous handleClient() call. A parser-discarded request may not
// enter the final handler. Remove only abandoned staging state on return.
void settleMediaUpload(){
    if(mediaStage.needsSettlement(bool(mediaUpload),!uploadError.isEmpty())){
        cleanupUpload();
        MediaManager::suspendForTransfer();
    }
}
void handleListGifs(Webserver* w) {
    if(!requireLocalRequest(w))return;
    MediaManager::suspendForNetworkPressure();
    // A large album + retained animated GIF must not allocate a 64-row
    // ArduinoJson document and a duplicate serialized String. Stream bounded
    // validated rows; HTTP/1.1 uses chunked transfer, HTTP/1.0 connection close.
    auto& server=w->raw();
    setCorsHeaders(w);server.keepAlive(false);
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200,"application/json","");
    server.sendContent_P(PSTR("{\"files\":["));
    unsigned n=0;bool truncated=false,disconnected=false;
    for(const char* root:{"/gif","/gifs"}) {
        Dir dir=LittleFS.openDir(root);
        while(dir.next()){
            if(!server.client().connected()){disconnected=true;break;}
            if(dir.isDirectory())continue;
            String name=mediaName(dir.fileName());
            auto kind=MediaValidation::filenameKind(name.c_str(),name.length());
            if(kind==Kind::Invalid)continue;
            String path=String(root)+"/"+name;
            if(MediaManager::pathFor(name)!=path)continue; // canonical /gif takes precedence
            if(n>=MediaValidation::MaxFiles){truncated=true;break;}
            ImageInfo info;
            bool valid=MediaManager::inspect(path,kind,info);
            char row[MediaListJson::RowCapacity];
            const size_t len=MediaListJson::row(row,sizeof(row),n==0,name.c_str(),name.length(),
                                                dir.fileSize(),kind,info.width,info.height,valid);
            if(!len){truncated=true;break;} // never send half a JSON row
            server.sendContent(row,len);
            ++n;yield();
        }
        if(truncated||disconnected)break;
    }
    if(!disconnected&&server.client().connected()){
        FSInfo fs{};LittleFS.info(fs);
        const String current=MediaManager::current();
        char tail[MediaListJson::TailCapacity];
        const size_t len=MediaListJson::tail(tail,sizeof(tail),truncated,fs.totalBytes,fs.usedBytes,
                                           current.c_str(),current.length(),MediaManager::active());
        if(len)server.sendContent(tail,len);
        // Final zero-length chunk (no-op for HTTP/1.0 connection-close body).
        server.chunkedResponseFinalize();
    }
}
void handleGifUpload(Webserver* w) {
    HTTPUpload& u=w->raw().upload();
    switch(u.status){
    case UPLOAD_FILE_START: {
        if(mediaStage.started){failUpload(400,F("Загружайте по одному файлу"));return;}
        cleanupUpload();
        if(!validateLocalRequest(w)){failUpload(accessFailureCode(w),accessFailureMessage(w));return;}
        // Bulk TCP+filesystem activity must not overlap a live GIF workspace.
        MediaManager::suspendForTransfer();
        mediaStage.start();
        uploadName=u.filename; // no path stripping: path separators are rejected
        if(MediaValidation::filenameKind(uploadName.c_str(),uploadName.length())==Kind::Invalid){
            failUpload(400,F("Имя JPG/GIF: кириллица, латиница, цифры и символы + - _ . (); до 25 байт"));return;
        }
        if(MediaManager::pathFor(uploadName).isEmpty()&&MediaManager::count()>=MediaValidation::MaxFiles){
            failUpload(507,F("Достигнут лимит файлов альбома"));return;
        }
        FSInfo fs{};
        if(!LittleFS.info(fs)||fs.totalBytes<=fs.usedBytes+MEDIA_RESERVE){
            failUpload(507,F("Недостаточно места в памяти"));return;
        }
        mediaStage.limit=std::min(MediaValidation::MaxBytes,fs.totalBytes-fs.usedBytes-MEDIA_RESERVE);
        LittleFS.remove(MEDIA_TEMP);
        mediaUpload=LittleFS.open(MEDIA_TEMP,"w");
        if(!mediaUpload){failUpload(507,F("Не удалось создать временный файл"));return;}
        break;
    }
    case UPLOAD_FILE_WRITE:
        if(!mediaStage.started||!mediaUpload||!uploadError.isEmpty())return;
        if(!mediaStage.canWrite(u.currentSize)){failUpload(507,F("Файл слишком большой для доступной памяти"));return;}
        if(!mediaStage.commitWrite(u.currentSize,mediaUpload.write(u.buf,u.currentSize))){failUpload(507,F("Ошибка записи в память"));return;}
        yield();break;
    case UPLOAD_FILE_END:
        if(!mediaStage.started||!mediaUpload||!uploadError.isEmpty())return;
        mediaUpload.close();
        if(!mediaStage.finish(u.totalSize)){failUpload(400,F("Неполный файл"));return;}
        break;
    case UPLOAD_FILE_ABORTED:
        cleanupUpload();failUpload(400,F("Загрузка прервана"));break;
    default:break;
    }
}
static void handleMediaUploadFinished(Webserver* w){
    if(!validateLocalRequest(w)){
        cleanupUpload();mediaJson(w,accessFailureCode(w),"error",accessFailureMessage(w));return;
    }
    if(!mediaStage.started||!mediaStage.complete||!uploadError.isEmpty()){
        const String error=uploadError.isEmpty()?String(F("Выберите один файл для загрузки")):uploadError;
        const int code=uploadErrorCode;cleanupUpload();mediaJson(w,code,"error",error);return;
    }
    MediaTransferLease lease;
    // Confirm committed staging file size before parsing/rename; write/close
    // faults must not publish a shorter but accidentally parseable file.
    {
        File staged=LittleFS.open(MEDIA_TEMP,"r");
        const bool intact=staged&&mediaStage.readyToPublish(staged.size());
        if(staged)staged.close();
        if(!intact){cleanupUpload();mediaJson(w,507,"error",F("Ошибка записи: неполный временный файл"));return;}
    }
    const auto kind=MediaValidation::filenameKind(uploadName.c_str(),uploadName.length());
    ImageInfo info;
    if(!MediaManager::inspect(MEDIA_TEMP,kind,info)){
        cleanupUpload();mediaJson(w,400,"error",F("Неверный формат: обычный JPG или GIF до 240×240; GIF с неподдерживаемой обработкой предыдущего кадра отклоняется"));return;
    }
    if(!MediaManager::validateDecode(MEDIA_TEMP,kind)){
        const bool low=MediaManager::lastMemoryPressure();
        cleanupUpload();mediaJson(w,low?503:400,"error",low?F("Недостаточно оперативной памяти; повторите позже"):F("Неверный или повреждённый JPG"));return;
    }
    const String name=uploadName;
    String dest=MediaManager::pathFor(name);
    if(dest.isEmpty())dest=String(MediaManager::directory())+"/"+name;
    // GIF handle is already closed by the transfer lease; preserve the old
    // logical playback until the single filesystem commit has succeeded.
    // On ambiguous commit error do not blindly retry or remove destination.
    if(!LittleFS.rename(MEDIA_TEMP,dest)){
        cleanupUpload();mediaJson(w,507,"error",F("Не удалось подтвердить сохранение; обновите список файлов"));return;
    }
    MediaManager::beforeRemove(name);
    cleanupUpload();MediaManager::changed();
    // If a weather image is replaced by a larger GIF/JPG, clear only the overlay selection.
    if(settings.weatherMedia==name&&!MediaManager::validWeatherMedia(name)){
        if(!MediaSettingsCommit::clearWeather(settings)){
            App::invalidate();
            mediaJson(w,507,"error",F("Изображение сохранено, но не удалось обновить настройки погоды; отключите прежнюю анимацию в настройках"),name);return;
        }
        App::settingsChanged();
    }
    mediaJson(w,200,"success",F("Изображение загружено"),name);
}
static void handleMediaFile(Webserver* w){
    if(!requireLocalRequest(w))return;
    const String name=w->raw().arg("name");
    String path=MediaManager::pathFor(name);
    if(path.isEmpty()){mediaJson(w,404,"error",F("Файл не найден"));return;}
    // Release heavy GIF workspace before opening another file or transferring
    // TCP data; retain existing pixels with bounded progress deadlines.
    // Tiny previews with sufficient heap need not restart the active GIF.
    // Large/low-heap downloads release the decoder once; the normal 20-second
    // status/preview polling path does not use this lease.
    MediaTransferLease lease(MediaRuntime::bulkTransfer(0,ESP.getFreeHeap()));
    File f=LittleFS.open(path,"r");
    if(!f){mediaJson(w,404,"error",F("Файл не найден"));return;}
    auto& server=w->raw();auto& client=server.client();
    const auto priorTimeout=client.getTimeout();client.setTimeout(1500);
    server.keepAlive(false);setCorsHeaders(w);
    server.sendHeader("Cache-Control","no-store");
    server.sendHeader("X-Content-Type-Options","nosniff");
    const size_t total=f.size();
    if(MediaRuntime::bulkTransfer(total,ESP.getFreeHeap()))lease.engage();
    server.setContentLength(total);
    server.send(200,MediaValidation::filenameKind(name.c_str(),name.length())==Kind::Gif?"image/gif":"image/jpeg","");
    struct Clock { uint32_t now()const{return millis();} void yield()const{::yield();} } clock;
    const auto result=MediaTransfer::run(f,client,clock,total);
    f.close();client.setTimeout(priorTimeout);
    if(result!=MediaTransfer::Result::Complete)client.stop(); // partial body cannot look successful

}
static void handleMediaRename(Webserver* w){
    if(!requireLocalRequest(w))return;
    JsonDocument doc;
    const String body=w->raw().arg("plain");
    if(body.length()>256||deserializeJson(doc,body)||
       !doc["name"].is<const char*>()||!doc["newName"].is<const char*>()){
        mediaJson(w,400,"error",F("Укажите прежнее и новое имя файла"));return;
    }
    const JsonString a=doc["name"].as<JsonString>(),b=doc["newName"].as<JsonString>();
    if(MediaValidation::filenameKind(a.c_str(),a.size())==Kind::Invalid||
       MediaValidation::filenameKind(b.c_str(),b.size())==Kind::Invalid){
        mediaJson(w,400,"error",F("Имя JPG/GIF: кириллица, латиница, цифры и + - _ . (); до 25 байт"));return;
    }
    // Length-aware validation above rejects embedded NUL before String creation.
    const String from=a.c_str(),to=b.c_str();
    using R=MediaRename::Result;
    MediaTransferLease lease;
    switch(MediaManager::rename(from,to,settings.weatherMedia)){
    case R::Success:mediaJson(w,200,"success",F("Файл переименован"),to);break;
    case R::InvalidName:mediaJson(w,400,"error",F("Недопустимое имя файла"));break;
    case R::DifferentType:mediaJson(w,400,"error",F("Нельзя менять тип изображения при переименовании"));break;
    case R::NotFound:mediaJson(w,404,"error",F("Файл не найден"));break;
    case R::Ambiguous:mediaJson(w,409,"error",F("Одно имя найдено в двух папках; файлы не изменены"));break;
    case R::DestinationExists:mediaJson(w,409,"error",F("Файл с новым именем уже существует"));break;
    case R::Playing:mediaJson(w,409,"error",F("Остановите показ этого файла перед переименованием"));break;
    case R::WeatherAssigned:mediaJson(w,409,"error",F("Сначала отключите выбранную анимацию погоды"));break;
    case R::StorageError:mediaJson(w,507,"error",F("Не удалось подтвердить переименование; обновите список файлов"));break;
    }
}
static void handleMediaClear(Webserver* w){
    if(!requireLocalRequest(w))return;
    JsonDocument doc;auto body=w->raw().arg("plain");
    if(body.length()>64||deserializeJson(doc,body)||!doc["confirm"].is<bool>()||!doc["confirm"].as<bool>()){
        mediaJson(w,400,"error",F("Требуется подтверждение очистки альбома"));return;
    }
    bool ok=true;unsigned removed=0;
    MediaTransferLease lease;
    MediaManager::stop(); // do not reopen as files are removed
    for(const char* root:{"/gif","/gifs"}){
        for(;;){
            String selected;
            {
                Dir dir=LittleFS.openDir(root);
                while(dir.next()){
                    auto name=mediaName(dir.fileName());
                    if(!dir.isDirectory()&&MediaValidation::filenameKind(name.c_str(),name.length())!=Kind::Invalid){selected=name;break;}
                    yield();
                }
            }
            if(selected.isEmpty())break;
            if(!LittleFS.remove(String(root)+"/"+selected)){ok=false;break;}
            ++removed;yield();
        }
    }
    if(!settings.weatherMedia.isEmpty()&&MediaManager::pathFor(settings.weatherMedia).isEmpty()){
        if(!MediaSettingsCommit::clearWeather(settings)){
            MediaManager::changed();App::invalidate();
            mediaJson(w,507,"error",F("Файлы удалены, но не удалось обновить настройки погоды; отключите прежнюю анимацию в настройках"));return;
        }
        App::settingsChanged();
    }
    MediaManager::changed();App::invalidate();
    mediaJson(w,ok?200:500,ok?"success":"error",String(F("Удалено файлов: "))+removed+"");
}

/**
 * @brief Reboot endpoint
 * @param webserver Pointer to the Webserver instance
 *
 * @return void
 */
void handleReboot(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    JsonDocument doc;
    int constexpr rebootDelayMs = 1000;

    doc["status"] = "rebooting";
    String json;
    serializeJson(doc, json);

    setCorsHeaders(webserver);
    webserver->raw().send(HTTP_CODE_OK, "application/json", json);

    delay(rebootDelayMs);
    ESP.restart();  // NOLINT(readability-static-accessed-through-instance)
}

/**
 * @brief Manual NTP sync trigger endpoint
 */
void handleNtpSync(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    JsonDocument doc;

    if (ntpClient == nullptr) {
        doc["status"] = "error";
        doc["message"] = F("NTP-клиент не запущен");

        String json;
        serializeJson(doc, json);

        setCorsHeaders(webserver);
        webserver->raw().send(HTTP_CODE_INTERNAL_ERROR, "application/json", json);

        return;
    }

    bool syncOk = ntpClient->syncNow();
    doc["status"] = syncOk ? "queued" : "error";
    doc["lastStatus"] = ntpClient->lastStatus();
    doc["lastSyncTime"] = ntpClient->lastSyncTime();

    String json;
    serializeJson(doc, json);

    setCorsHeaders(webserver);
    webserver->raw().send(HTTP_CODE_OK, "application/json", json);
}

/**
 * @brief Return NTP status
 */
void handleNtpStatus(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    JsonDocument doc;

    if (ntpClient == nullptr) {
        doc["status"] = "error";
        doc["message"] = F("NTP-клиент не запущен");

        String json;
        serializeJson(doc, json);

        setCorsHeaders(webserver);
        webserver->raw().send(HTTP_CODE_INTERNAL_ERROR, "application/json", json);
        return;
    }

    doc["lastOk"] = ntpClient->lastSyncOk();
    doc["lastStatus"] = ntpClient->lastStatus();
    doc["lastSyncTime"] = ntpClient->lastSyncTime();

    String json;
    serializeJson(doc, json);

    setCorsHeaders(webserver);
    webserver->raw().send(HTTP_CODE_OK, "application/json", json);
}

/**
 * @brief Get NTP configuration
 */
void handleNtpConfigGet(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    JsonDocument doc;
    doc["ntp_server"] = configManager.getNtpServer();

    String json;
    serializeJson(doc, json);

    setCorsHeaders(webserver);
    webserver->raw().send(HTTP_CODE_OK, "application/json", json);
}

/**
 * @brief Set NTP configuration
 */
void handleNtpConfigSet(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    if (!webserver->raw().hasArg("plain") || webserver->raw().arg("plain").length() == 0) {
        JsonDocument doc;
        doc["status"] = "error";
        doc["message"] = F("Отсутствуют данные JSON");

        String json;

        serializeJson(doc, json);
        setCorsHeaders(webserver);
        webserver->raw().send(HTTP_CODE_BAD_REQUEST, "application/json", json);

        return;
    }

    String body = webserver->raw().arg("plain");
    JsonDocument ddoc;
    DeserializationError err = deserializeJson(ddoc, body);

    if (err) {
        JsonDocument doc;
        doc["status"] = "error";
        doc["message"] = F("Некорректный JSON");

        String json;
        serializeJson(doc, json);

        setCorsHeaders(webserver);
        webserver->raw().send(HTTP_CODE_BAD_REQUEST, "application/json", json);

        return;
    }

    const char* server = ddoc["ntp_server"] | "";

    if (strlen(server) == 0) {
        JsonDocument doc;
        doc["status"] = "error";
        doc["message"] = F("Укажите NTP-сервер");

        String json;
        serializeJson(doc, json);

        setCorsHeaders(webserver);
        webserver->raw().send(HTTP_CODE_BAD_REQUEST, "application/json", json);

        return;
    }

    if(strlen(server)>253){fail(webserver,400,F("Слишком длинное имя NTP-сервера"));return;}
    for(const char* c=server;*c;c++)if(!isAlphaNumeric(*c)&&*c!='-'&&*c!='.'&&*c!=':'){fail(webserver,400,F("Некорректное имя сервера"));return;}
    const String previousNtp=configManager.getNtpServer();
    configManager.setNtpServer(server);

    if (!configManager.save()) {
        configManager.setNtpServer(previousNtp.c_str());
        JsonDocument doc;
        doc["status"] = "error";
        doc["message"] = F("Не удалось сохранить настройки");

        String json;

        serializeJson(doc, json);

        setCorsHeaders(webserver);
        webserver->raw().send(HTTP_CODE_INTERNAL_ERROR, "application/json", json);

        return;
    }

    // optionally trigger a sync
    if (ntpClient != nullptr) {
        ntpClient->syncNow(previousNtp!=server);
    }

    JsonDocument doc;
    doc["status"] = "ok";
    doc["ntp_server"] = server;
    String json;
    serializeJson(doc, json);

    setCorsHeaders(webserver);
    webserver->raw().send(HTTP_CODE_OK, "application/json", json);
}

/**
 * @brief Get display rotation configuration
 */
void handleDisplayRotationGet(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    JsonDocument doc;
    doc["rotation"] = configManager.getLCDRotationSafe();

    String json;
    serializeJson(doc, json);

    setCorsHeaders(webserver);
    webserver->raw().send(HTTP_CODE_OK, "application/json", json);
}

/**
 * @brief Set display rotation configuration
 */
void handleDisplayRotationSet(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    if (!webserver->raw().hasArg("plain") || webserver->raw().arg("plain").length() == 0) {
        JsonDocument doc;
        doc["status"] = "error";
        doc["message"] = F("Отсутствуют данные JSON");

        String json;
        serializeJson(doc, json);

        setCorsHeaders(webserver);
        webserver->raw().send(HTTP_CODE_BAD_REQUEST, "application/json", json);

        return;
    }

    String body = webserver->raw().arg("plain");
    JsonDocument ddoc;
    DeserializationError err = deserializeJson(ddoc, body);

    if (err || !ddoc["rotation"].is<int>()) {
        JsonDocument doc;
        doc["status"] = "error";
        doc["message"] = F("Некорректный JSON или не указан поворот");

        String json;
        serializeJson(doc, json);

        setCorsHeaders(webserver);
        webserver->raw().send(HTTP_CODE_BAD_REQUEST, "application/json", json);

        return;
    }

    int rotation = ddoc["rotation"].as<int>();
    const int rotation_range_min = 0;
    const int rotation_range_max = 7;

    if (rotation < rotation_range_min || rotation > rotation_range_max) {
        JsonDocument doc;
        doc["status"] = "error";
        doc["message"] =
            String(F("Поворот должен быть от ")) + String(rotation_range_min) + F(" до ") + String(rotation_range_max);

        String json;
        serializeJson(doc, json);

        setCorsHeaders(webserver);
        webserver->raw().send(HTTP_CODE_BAD_REQUEST, "application/json", json);

        return;
    }

    auto newRotation=static_cast<uint8_t>(rotation);
    uint8_t previous=configManager.getLCDRotationSafe();
    configManager.setLCDRotation(newRotation);
    if(!configManager.save()){
        configManager.setLCDRotation(previous);
        fail(webserver,507,F("Не удалось сохранить поворот экрана"));
        return;
    }
    String currentIP=wifiManager?wifiManager->getIP().toString():"";
    MediaManager::stop();
    DisplayManager::setRotation(newRotation,currentIP);
    App::invalidate();

    JsonDocument doc;
    doc["status"] = "ok";
    doc["rotation"] = newRotation;

    String json;
    serializeJson(doc, json);

    setCorsHeaders(webserver);
    webserver->raw().send(HTTP_CODE_OK, "application/json", json);

    Logger::info(("Display rotation updated to " + String(newRotation)).c_str(), "API");
}

/**
 * @brief Handle OTA upload
 * @param webserver Pointer to the Webserver instance
 * @param mode Update mode U_FLASH U_FS
 *
 * @return void
 */
void handleOtaUpload(Webserver* webserver, int mode) {
    auto& server=webserver->raw();auto& upload=server.upload();
    switch(upload.status){
    case UPLOAD_FILE_START: {
        if(otaSeenFile){otaError=true;otaStatus=F("Допускается один файл за обновление");otaSession.abort();break;}
        otaSeenFile=true;otaError=false;otaSession.clear();otaStatus="";
        otaInProgress=true;otaCancelRequested=false;otaSize=0;otaTotal=0;
        if(!validateLocalRequest(webserver)) {otaError=true;otaStatus=accessFailureMessage(webserver);break;}
        if(upload.name!="file" && upload.name!="firmware" && upload.name!="filesystem" && upload.name!="update"){
            otaError=true;otaStatus=F("Неверное поле загрузки");break;
        }
        if(wifiManager&&wifiManager->networkWorkBusy()){otaError=true;otaStatus=F("Дождитесь завершения поиска сети или подключения к Wi-Fi");break;}
        Integrations::update(millis(),false);
        MediaManager::stop();MediaManager::stopWeather();App::invalidate();
        if(!otaSession.begin(mode==U_FS,server.arg("size").c_str(),server.arg("crc32").c_str())){otaError=true;otaStatus=otaSession.error;break;}
        otaTotal=otaSession.expected();
        DisplayManager::clearScreen();
        DisplayManager::drawTextWrapped(OTA_TEXT_X_OFFSET,OTA_TEXT_Y_OFFSET,"xCodeOn",2,LCD_WHITE,LCD_BLACK,true);
        DisplayManager::drawLoadingBar(0.0F,OTA_LOADING_Y_OFFSET);
        break;
    }
    case UPLOAD_FILE_WRITE:
        if(!otaError){
            if(otaCancelRequested||!otaSession.feed(upload.buf,upload.currentSize)){
                otaStatus=otaCancelRequested?String(F("Обновление отменено")):otaSession.error;
                otaError=true;otaSession.abort();break;
            }
            otaSize=otaSession.received();
            if(otaTotal)DisplayManager::drawLoadingBar(float(otaSize)/float(otaTotal),OTA_LOADING_Y_OFFSET);
        }
        break;
    case UPLOAD_FILE_END:
        if(!otaError&&!otaSession.finishFile()){otaError=true;otaStatus=otaSession.error;}
        break;
    case UPLOAD_FILE_ABORTED: {
        otaSession.abort();const bool recovery=otaSession.dirtyFilesystem();
        otaSession.clear();otaSeenFile=false;otaError=true;otaStatus=F("Загрузка прервана");
        otaInProgress=false;otaCancelRequested=false;App::invalidate();
        if(recovery){delay(250);ESP.restart();} // recover missing/partial FS via setup AP
        break;
    }
    default:break;
    }
}

bool localOtaInProgress(){return otaInProgress;}
void settleOtaUpload(){
    // ESP8266WebServer invokes multipart START/WRITE/END and final handler
    // synchronously within one handleClient() call. A surviving state means
    // the parser abandoned the request (e.g. broken terminal boundary).
    if(!otaSeenFile&&!otaInProgress)return;
    otaSession.abort();const bool recovery=otaSession.dirtyFilesystem();
    otaSession.clear();otaSeenFile=false;otaInProgress=false;otaCancelRequested=false;otaError=true;
    otaStatus=F("Передача прервана; повторите обновление");App::invalidate();
    if(recovery){delay(250);ESP.restart();} // one recovery boot only after dirty FS, durable marker already set
}

void handleOtaFinished(Webserver* webserver) {
    const bool authorized=validateLocalRequest(webserver);
    bool success=false;
    if(authorized&&otaSeenFile&&!otaError&&!otaCancelRequested)success=otaSession.commit();
    if(!success){
        if(!authorized)otaStatus=accessFailureMessage(webserver);
        else if(otaStatus.isEmpty())otaStatus=otaSession.error.isEmpty()?String(F("Нет полного проверенного образа")):otaSession.error;
        otaSession.abort();
    } else otaStatus=String(F("Обновление принято ("))+String(otaSize)+F(" байт)");
    bool recovery=otaSession.dirtyFilesystem();otaSession.clear();otaSeenFile=false;
    otaError=!success;otaInProgress=false;otaCancelRequested=false;
    JsonDocument doc;doc["status"]=success?"Upload successful":"Error";doc["message"]=otaStatus;
    String response;serializeJson(doc,response);setCorsHeaders(webserver);
    webserver->raw().send(!authorized?accessFailureCode(webserver):success?200:400,"application/json",response);
    App::invalidate();
    if(success||recovery){delay(1000);ESP.restart();}
}

void handlePlayGif(Webserver* w){
    if(!requireLocalRequest(w))return;
    String name;if(!readMediaName(w,name))return;
    if(MediaManager::pathFor(name).isEmpty()){mediaJson(w,404,"error",F("Файл не найден"));return;}
    Integrations::update(millis(),false);
    bool ok=MediaManager::play(name);
    const bool low=!ok&&MediaManager::lastMemoryPressure();
    mediaJson(w,ok?200:low?503:400,ok?"playing":"error",ok?String():low?String(F("Недостаточно оперативной памяти; повторите позже")):String(F("Не удалось прочитать изображение")),name);
}
void handleStopGif(Webserver* w){
    if(!requireLocalRequest(w))return;
    MediaManager::stop();App::invalidate();mediaJson(w,200,"stopped");
}
void handleDeleteGif(Webserver* w){
    if(!requireLocalRequest(w))return;
    String name;if(!readMediaName(w,name))return;
    String path=MediaManager::pathFor(name);
    if(path.isEmpty()){mediaJson(w,404,"error",F("Файл не найден"));return;}
    // Close the decoder file and reclaim its heap before any filesystem
    // mutation; leave the logical selection intact if removal fails.
    MediaTransferLease lease;
    if(!LittleFS.remove(path)){mediaJson(w,500,"error",F("Не удалось удалить файл"));return;}
    MediaManager::beforeRemove(name);
    if(settings.weatherMedia==name&&MediaManager::pathFor(name).isEmpty()){
        if(!MediaSettingsCommit::clearWeather(settings)){
            MediaManager::changed();App::invalidate();
            mediaJson(w,507,"error",F("Изображение удалено, но не удалось обновить настройки погоды; отключите прежнюю анимацию в настройках"),name);return;
        }
        App::settingsChanged();
    }
    MediaManager::changed();App::invalidate();
    mediaJson(w,200,"success",F("Изображение удалено"),name);
}

/**
 * @brief Handle WiFi scan
 */
void handleWifiScan(Webserver* webserver) {
    if(!requireLocalRequest(webserver))return;
    if(otaInProgress){fail(webserver,409,F("Идёт обновление прошивки"));return;}
    if(!wifiManager){fail(webserver,503,F("Wi-Fi недоступен"));return;}
    Integrations::update(millis(),false);
    JsonDocument doc;auto networks=doc.to<JsonArray>();
    using State=WiFiManager::ScanState;
    auto state=wifiManager->scanNetworks(networks);
    switch(state){
      case State::Ready: {
        if(doc.overflowed()){fail(webserver,503,F("Недостаточно памяти для списка Wi-Fi"));return;}
        String out;serializeJson(doc,out);setCorsHeaders(webserver);webserver->raw().send(200,"application/json",out);return;
      }
      case State::Running:doc.clear();doc["status"]="scanning";doc["retryMs"]=700;reply(webserver,202,doc);return;
      case State::Busy:fail(webserver,409,F("Дождитесь подключения к Wi-Fi"));return;
      case State::LowMemory:fail(webserver,503,F("Недостаточно памяти для поиска сетей; остановите GIF"));return;
      default:fail(webserver,503,F("Поиск сетей прерван; повторите позже"));return;
    }
}

/**
 * @brief Handle WiFi connect request
 */
void handleWifiConnect(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    if(otaInProgress){fail(webserver,409,F("Идёт обновление прошивки"));return;}
    String body=webserver->raw().arg("plain");JsonDocument doc;
    if(body.length()>512||deserializeJson(doc,body)||doc.overflowed()||!doc["ssid"].is<const char*>()||
       (doc.containsKey("password")&&!doc["password"].is<const char*>())){
        fail(webserver,400,F("Некорректный JSON"));return;
    }
    const auto ssidText=doc["ssid"].as<JsonString>();
    const auto passwordText=doc["password"].as<JsonString>();
    const char* ssid=ssidText.c_str();const char* password=passwordText.c_str()?passwordText.c_str():"";
    if(!ssidText.size()||ssidText.size()>32||passwordText.size()>64||
       !Settings::validText(ssid,ssidText.size())||!Settings::validText(password,passwordText.size())){
        fail(webserver,400,F("Недопустимое имя сети или пароль"));return;
    }

    // The boot guard already validated the mounted data schema. A supported
    // legacy image can lack the marker, and uses the immutable embedded UI.
    if(recoveryFilesystemOnly){fail(webserver,409,F("Сначала восстановите файловую систему"));return;}
    bool accepted=wifiManager && wifiManager->connectToNetwork(ssid,password,WIFI_CONNECT_TIMEOUT_MS);
    JsonDocument resp;resp["status"]=accepted?"connecting":"error";resp["ssid"]=ssid;
    if(!accepted)resp["message"]=F("Подключение уже выполняется или параметры неверны");
    reply(webserver,accepted?202:409,resp);
}

/**
 * @brief WiFi status
 */
void handleWifiStatus(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    JsonDocument resp;

    bool connected = (wifiManager != nullptr) && WiFiManager::isConnected();

    resp["connected"] = connected;
    resp["ssid"] = connected ? WiFiManager::getConnectedSSID() : "";
    resp["ip"] = connected ? WiFi.localIP().toString() : "";
    resp["status"]=wifiManager?wifiManager->connectionState():"idle";
    if(wifiManager&&!wifiManager->connectionError().isEmpty())resp["message"]=wifiManager->connectionError();
    resp["ap"]=wifiManager&&wifiManager->isApMode();

    String jsonOut;
    serializeJson(resp, jsonOut);

    setCorsHeaders(webserver);
    webserver->raw().send(HTTP_CODE_OK, "application/json", jsonOut);
}

/**
 * @brief Handle OTA start
 *
 * @param upload Reference to the HTTPUpload object
 * @param mode Update mode U_FLASH or U_FS
 *
 * @return void
 */
void handleLogsGet(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    JsonDocument doc;
    JsonArray logsArray = doc["logs"].to<JsonArray>();

    size_t count = Logger::getLogCount();
    for (size_t i = 0; i < count; i++) {
        const char* entry = Logger::getLogEntry(i);
        if (entry != nullptr) {
            logsArray.add(entry);
        }
    }

    doc["count"] = count;

    String json;
    serializeJson(doc, json);

    setCorsHeaders(webserver);
    webserver->raw().send(HTTP_CODE_OK, "application/json", json);
}

/**
 * @brief Download logs as a text file
 * @param webserver Pointer to the Webserver instance
 */
void handleLogsDownload(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    String logs = Logger::getLogsAsString();

    setCorsHeaders(webserver);
    webserver->raw().sendHeader("Content-Disposition", "attachment; filename=\"logs.log\"");
    webserver->raw().send(HTTP_CODE_OK, "text/plain", logs);
}

/**
 * @brief Clear log buffer
 * @param webserver Pointer to the Webserver instance
 */
void handleLogsClear(Webserver* webserver) {
    if (!requireLocalRequest(webserver)) {
        return;
    }

    Logger::clearLogs();

    JsonDocument doc;
    doc["status"] = "ok";
    doc["message"] = F("Журнал очищен");

    String json;
    serializeJson(doc, json);

    setCorsHeaders(webserver);
    webserver->raw().send(HTTP_CODE_OK, "application/json", json);
}
