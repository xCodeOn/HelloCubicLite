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
#include <LittleFS.h>
#include <Arduino_GFX_Library.h>
#include <SPI.h>
#include "app/RecoveryPage.h"
#include "boot/BootFilesystem.h"

#include <Logger.h>
#include "project_version.h"
#include "config/ConfigManager.h"
#include "wireless/WiFiManager.h"
#include "display/DisplayManager.h"
#include "display/MediaManager.h"
#include "web/Webserver.h"
#include "web/Api.h"
#include "ntp/NTPClient.h"
#include "boot/RescueMode.h"
#include "dashboard/DashboardManager.h"
#include "app/Settings.h"
#include "app/OptionalAuth.h"
#include "app/App.h"
#include "app/FactoryNetwork.h"
#include <array>

#ifndef METRICS_URL
#define METRICS_URL ""
#endif

ConfigManager configManager;
const char* AP_SSID = FactoryNetwork::Ssid;
const char* AP_PASSWORD = FactoryNetwork::Password;
WiFiManager* wifiManager = nullptr;
static constexpr const char* KV_SALT_STR = "GeekMagicOpenFirmwareIsAwesome";

static constexpr uint32_t SERIAL_BAUD_RATE = 115200;
static constexpr uint32_t BOOT_DELAY_MS = 200;
static constexpr int LOADING_BAR_TEXT_X = 50;
static constexpr int LOADING_BAR_TEXT_Y = 80;
static constexpr int LOADING_BAR_Y = 110;
static constexpr int LOADING_DELAY_MS = 1000;
static constexpr const char* METRICS_ENDPOINT = METRICS_URL;

bool recoveryFilesystemOnly=false;
Webserver* webserver = nullptr;
NTPClient* ntpClient = nullptr;

static BootFilesystem::State bootFilesystem=BootFilesystem::State::StorageUnavailable;
static const __FlashStringHelper* recoveryReason(){
    switch(bootFilesystem){
        case BootFilesystem::State::StorageUnavailable:return F("Не удалось прочитать защищённые настройки (NVS). Не стирайте память.");
        case BootFilesystem::State::InterruptedWrite:return F("Незавершённое обновление файловой системы. Сначала сохраните резервную копию.");
        case BootFilesystem::State::MountFailed:return F("Файловая система не монтируется. Не форматируйте без полной резервной копии.");
        case BootFilesystem::State::UnknownSchema:return F("Не распознана схема файловой системы. Не перепрошивайте её без полной резервной копии.");
        default:return F("Файловая система доступна.");
    }
}
/**
 * @brief Initializes the system
 *
 */
void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    delay(BOOT_DELAY_MS);
    Serial.println("");
    Logger::info(("xCodeOn " + String(PROJECT_VER_STR)).c_str());

    constexpr int TOTAL_STEPS = 5;
    int step = 0;
    SecureStorage::setSalt(KV_SALT_STR);
    bool secureReady=configManager.secure.begin();
    if(!secureReady){delay(100);secureReady=configManager.secure.begin();}
    if (secureReady) {
        Logger::info("SecureStorage initialized successfully", "ConfigManager");
    }

    // Durable marker is independent of the filesystem being replaced.
    // After any interrupted write, do not trust a surviving old FS marker,
    // mount/modify partial media, or connect to a saved STA network.
    String pendingFlag;
    if(secureReady&&!configManager.secure.getChecked("fs_update_pending",pendingFlag))secureReady=false;
    const bool fsUpdatePending=!pendingFlag.isEmpty();
    LittleFSConfig fsConfig(false);
    LittleFS.setConfig(fsConfig);
    bootFilesystem=BootFilesystem::evaluate(secureReady,fsUpdatePending,LittleFS,[](){delay(100);});
    const bool littleFsReadyForStatic=BootFilesystem::usable(bootFilesystem);
    if(!littleFsReadyForStatic)Logger::warn(String(recoveryReason()).c_str(),"Boot");
    if (secureReady&&configManager.load(littleFsReadyForStatic)) {
        Logger::info("Configuration loaded successfully");
    }

    // RC3 uses explicit factory AP defaults. Do not read the generated
    // RC1/RC2 ap_password entry (retained for rollback). Router credentials
    // and optional API protection are loaded independently and unchanged.
    OptionalAuth::begin();
    recoveryFilesystemOnly=!littleFsReadyForStatic;
    if(littleFsReadyForStatic)settings.load();

    if (RescueMode::checkBootLoop()) {
        RescueMode::run();
        EspClass::wdtEnable(WDTO_2S);

        return;
    }

    step += 2;

    DisplayManager::begin();

    DisplayManager::drawLoadingBar((float)step / TOTAL_STEPS, LOADING_BAR_Y);

    step++;

    DisplayManager::drawTextWrapped(LOADING_BAR_TEXT_X, LOADING_BAR_TEXT_Y, "xCodeOn", 2, LCD_WHITE, LCD_BLACK,
                                    true);
    DisplayManager::drawLoadingBar((float)step / TOTAL_STEPS, LOADING_BAR_Y);
    step++;

    wifiManager = new WiFiManager(configManager.getSSID(), configManager.getPassword(), AP_SSID, AP_PASSWORD);
    if(littleFsReadyForStatic) wifiManager->begin();
    else wifiManager->startAccessPointMode();

    ntpClient = new NTPClient();
    ntpClient->begin();

    DisplayManager::drawLoadingBar((float)step / TOTAL_STEPS, LOADING_BAR_Y);

    step++;

    webserver = new Webserver();
    webserver->begin();

    DisplayManager::drawLoadingBar((float)step / TOTAL_STEPS, LOADING_BAR_Y);

    registerApiEndpoints(webserver);

    if (!littleFsReadyForStatic) {
        webserver->raw().on("/api/v1/recovery/reason",HTTP_GET,[](){
            auto& srv=webserver->raw();srv.keepAlive(false);
            if(!LocalAccess::allowed(srv)){srv.send(403,"text/plain","Forbidden");return;}
            srv.sendHeader(F("Cache-Control"),F("no-store"));srv.send(200,"text/plain; charset=utf-8",String(recoveryReason()));
        });
        webserver->raw().on("/legacyupdate",HTTP_GET,[](){SafeOta::serveRecovery(webserver->raw());});
        webserver->raw().on("/",HTTP_GET,[](){SafeOta::serveRecovery(webserver->raw());});
        Logger::warn("Enabled legacy OTA route because LittleFS is unavailable or empty", "Global");
    } else {
        webserver->serveStaticC("/", "/web/index.html", "text/html");
        webserver->registerGenericStaticFallback("/web", true);
    }

    DisplayManager::drawLoadingBar(1.0F, LOADING_BAR_Y);

    delay(LOADING_DELAY_MS);

    App::begin();
    App::update();

    if (METRICS_ENDPOINT[0] != '\0' && WiFiManager::isConnected() && !wifiManager->isApMode()) {
        DashboardManager::begin(METRICS_ENDPOINT);
    }

    // enable watchdog before going to loop()
    // 2 seconds should be way more than the main loop needs to do stuff
    EspClass::wdtEnable(WDTO_2S);
}

void loop() {
    if (RescueMode::isActive()) {
        RescueMode::loop();
        return;
    }

    static bool bootStableMarked = false;
    if (!bootStableMarked && millis() >= BOOT_STABLE_MS) {
        RescueMode::markBootStable();
        bootStableMarked = true;
    }

    if (webserver != nullptr) {
        auto& server=webserver->raw();
        if(server.getServer().hasClient()||server.client().available()>0)MediaManager::suspendForNetworkPressure();
        webserver->handleClient();
        settleOtaUpload();
        settleMediaUpload();
    }

    if (ntpClient != nullptr) {
        ntpClient->loop();
    }

    // Close setup AP after the HTTP connection response has drained.
    static uint32_t staSince=0;
    if(wifiManager)wifiManager->loop();
    if(wifiManager && !wifiManager->isApMode() && WiFiManager::isConnected()){
      if(!staSince)staSince=millis();
      if(WiFi.getMode()==WIFI_AP_STA && millis()-staSince>10000){WiFi.softAPdisconnect(true);WiFi.mode(WIFI_STA);}
    }else staSince=0;
    const bool networkWorkAllowed=!localOtaInProgress()&&(!webserver||(!webserver->recentRequest(350u)&&!webserver->networkBusy()))&&(!wifiManager||!wifiManager->networkWorkBusy());
    if (METRICS_ENDPOINT[0] == '\0') App::update(networkWorkAllowed);

    if (METRICS_ENDPOINT[0] != '\0' && wifiManager != nullptr && WiFiManager::isConnected() &&
        !wifiManager->isApMode()) {
        DashboardManager::update();
    }

    EspClass::wdtFeed();  // kick watchdog
    yield();
}
