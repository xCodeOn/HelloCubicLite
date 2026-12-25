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
#include <ESP8266WiFi.h>
#include <ArduinoJson.h>
#include <Logger.h>
#include <Updater.h>

#include "boot/RescueMode.h"
#include "app/OtaSession.h"
#include "app/LocalAccess.h"
#include "app/OptionalAuth.h"
#include "app/RecoveryPage.h"
#include "project_version.h"
#include "config/ConfigManager.h"
#include "display/DisplayManager.h"
#include "display/ClockFace.h"
#include "web/Webserver.h"

extern ConfigManager configManager;

bool RescueMode::_active = false;

// RTC user words 0..31 are reserved for the eboot OTA command.
// Use words 32..33; SDK maps user RTC words to physical offset 64.
static constexpr uint32_t RTC_MAGIC = 0x524D4246;  // "RMBF" – Rescue Mode Boot Flag
static constexpr int RTC_OFFSET = 32;              // after 128-byte eboot command

struct RtcBootData {
    uint32_t magic;
    uint32_t crashCount;
};

static_assert(sizeof(RtcBootData) % 4 == 0, "RTC data must be 4-byte aligned");

extern const char* AP_SSID;
extern const char* AP_PASSWORD;
static constexpr uint16_t RESCUE_PORT = 80;

static constexpr int16_t DBG_PADDING = 5;
static constexpr int16_t DBG_Y_START = 5;
static constexpr int16_t DBG_LINE_HEIGHT = 16;
static constexpr uint8_t DBG_FONT_SIZE = 1;
static constexpr size_t LOG_BUF_SIZE = 96;
static constexpr int RESCUE_AP_DELAY_MS = 100;
static constexpr int REBOOT_DELAY_MS = 500;
static constexpr uint32_t FLASH_KB_DIV = 1024;
static constexpr uint32_t OTA_OFFSET = 0x1000;
static constexpr uint32_t OTA_MASK = 0xFFFFF000;

static Webserver* rescueWebserver = nullptr;
static SafeOta::Session rescueOta;
static bool rescueSeenFile=false,rescueOtaError=false;
static String rescueOtaMessage;
static bool rescueAuthorized(){rescueWebserver->raw().keepAlive(false);return WiFi.getMode()==WIFI_AP && LocalAccess::allowed(rescueWebserver->raw());}
static bool requireRescueAuth(){if(rescueAuthorized())return true;rescueWebserver->raw().send(403,"application/json","{\"status\":\"error\",\"message\":\"Запрос разрешён только из локальной сети устройства\"}");return false;}

/**
 * @brief Read boot data from RTC memory
 * @param data Reference to RtcBootData struct to fill
 *
 * @return true if read was successful, false on error
 */
static auto readRtcBoot(RtcBootData& data) -> bool {
    return ESP.rtcUserMemoryRead(  // NOLINT(readability-static-accessed-through-instance)
        RTC_OFFSET, reinterpret_cast<uint32_t*>(&data), sizeof(data));
}

/**
 * @brief Write boot data to RTC memory
 * @param data Reference to RtcBootData struct to write
 *
 * @return true if write was successful, false on error
 */
static auto writeRtcBoot(const RtcBootData& data) -> bool {
    return ESP.rtcUserMemoryWrite(RTC_OFFSET,  // NOLINT(readability-static-accessed-through-instance)
                                  const_cast<uint32_t*>(reinterpret_cast<const uint32_t*>(&data)), sizeof(data));
}

/**
 * @brief Inspect RTC memory and increment crash counter.
 *        Returns true if boot loop is detected.
 */
auto RescueMode::checkBootLoop() -> bool {
    RtcBootData data{};

    bool readOk = readRtcBoot(data);
    std::array<char, LOG_BUF_SIZE> logBuf{};
    snprintf(logBuf.data(), logBuf.size(), "RTC read ok=%s magic=0x%08X crashCount=%u", readOk ? "true" : "false",
             data.magic, data.crashCount);
    Logger::info(logBuf.data(), "RescueMode");

    String persistentStr = configManager.secure.get("rescue_persistent_crash_count", "0");
    auto persistentCount = static_cast<uint32_t>(persistentStr.toInt());

    persistentCount++;
    bool putOk = configManager.secure.put("rescue_persistent_crash_count", String(persistentCount).c_str());
    if (!putOk) {
        Logger::warn("Failed to persist rescue_persistent_crash_count", "RescueMode");
    } else {
        Logger::info((String("Persistent boot counter incremented to ") + String(persistentCount)).c_str(),
                     "RescueMode");
    }

    configManager.secure.put("rescue_last_boot_clean", "0");

    if (!readOk || data.magic != RTC_MAGIC) {
        data.magic = RTC_MAGIC;
        data.crashCount = 1;
        writeRtcBoot(data);

        Logger::info("RTC initialized, crashCount=1", "RescueMode");
    } else {
        data.crashCount++;
        writeRtcBoot(data);

        snprintf(logBuf.data(), logBuf.size(), "Crash counter incremented to %u (threshold=%u)", data.crashCount,
                 BOOT_LOOP_THRESHOLD);
        Logger::info(logBuf.data(), "RescueMode");
    }

    if (data.crashCount >= BOOT_LOOP_THRESHOLD) {
        _active = true;
        Logger::warn("Boot loop detected (RTC), entering rescue mode", "RescueMode");

        return true;
    }

    if (persistentCount >= BOOT_LOOP_THRESHOLD) {
        _active = true;
        Logger::warn("Boot loop detected (persistent counter), entering rescue mode", "RescueMode");

        return true;
    }

    return false;
}

/**
 * @brief Called once the device has been running stably for BOOT_STABLE_MS.
 *        Resets the crash counter so the device won't enter rescue mode next reboot.
 */
auto RescueMode::markBootStable() -> void {
    RtcBootData data{};
    data.magic = RTC_MAGIC;
    data.crashCount = 0;
    writeRtcBoot(data);

    configManager.secure.put("rescue_persistent_crash_count", "0");
    configManager.secure.put("rescue_last_boot_clean", "1");

    Logger::info("Boot stable, crash counter reset (RTC + persistent)", "RescueMode");
}

/**
 * @brief Check if rescue mode is active
 *
 * @return true if rescue mode is active, false otherwise
 */
auto RescueMode::isActive() -> bool { return _active; }

/**
 * @brief Start rescue mode: AP + debug screen + minimal API isolated to the local AP network
 */
auto RescueMode::run() -> void {
    _active = true;

    DisplayManager::begin();

    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    delay(RESCUE_AP_DELAY_MS);

    IPAddress rescueApIp = WiFi.softAPIP();
    Logger::warn((String("Rescue AP started, IP: ") + rescueApIp.toString()).c_str(), "RescueMode");

    drawDebugScreen();

    rescueWebserver = new Webserver(RESCUE_PORT);
    rescueWebserver->begin();

    registerRescueApi();

    Logger::info("Rescue mode ready", "RescueMode");
}

/**
 * @brief Rescue mode main loop – handles web requests only
 */
auto RescueMode::loop() -> void {
    if (rescueWebserver != nullptr) {
        rescueWebserver->handleClient();
        // Leftover state after synchronous parser means multipart was abandoned.
        // Stay in recovery AP and allow a fresh image; no reboot on failure.
        if(rescueSeenFile){
            rescueOta.abort();rescueOta.clear();rescueSeenFile=false;rescueOtaError=true;
            rescueOtaMessage=F("Передача прервана; повторите в режиме восстановления");
        }
    }

    ESP.wdtFeed();  // NOLINT(readability-static-accessed-through-instance)
}

/**
 * @brief Draw rescue mode debug screen with system info
 */
auto RescueMode::drawDebugScreen() -> void {
    // Same localized, readable screen and exact credentials as setup mode.
    ClockFace::drawSetup(WiFi.softAPIP().toString(), AP_SSID, AP_PASSWORD);
}

/**
 * @brief Set CORS headers for rescue API responses
 */
static void rescueHeaders() {
    // Local console only. No Access-Control-Allow-Origin / wildcard or preflight grants.
    rescueWebserver->raw().sendHeader("Cache-Control", "no-store");
    rescueWebserver->raw().sendHeader("X-Content-Type-Options", "nosniff");
    rescueWebserver->raw().sendHeader("X-Frame-Options", "DENY");
}

/**
 * @brief Handle GET /api/v1/rescue/status – return JSON with system info
 */
static void handleRescueStatus() {
    if(!requireRescueAuth())return;
    JsonDocument doc;

    doc["status"] = "rescue";
    doc["firmware"] = PROJECT_VER_STR;
    doc["free_heap"] = ESP.getFreeHeap();                    // NOLINT(readability-static-accessed-through-instance)
    doc["heap_fragmentation"] = ESP.getHeapFragmentation();  // NOLINT(readability-static-accessed-through-instance)
    doc["cpu_mhz"] = ESP.getCpuFreqMHz();                    // NOLINT(readability-static-accessed-through-instance)

    auto* gfx = DisplayManager::getGfx();

    if (gfx != nullptr) {
        doc["screen_width"] = gfx->width();
        doc["screen_height"] = gfx->height();
    }

    doc["flash_size"] = ESP.getFlashChipRealSize();  // NOLINT(readability-static-accessed-through-instance)
    doc["reset_reason"] = ESP.getResetReason();      // NOLINT(readability-static-accessed-through-instance)

    RtcBootData data{};
    const uint32_t rtcBootCounter = (readRtcBoot(data) && data.magic == RTC_MAGIC) ? data.crashCount : 0;
    doc["boot_counter_rtc"] = rtcBootCounter;

    String persistentStr = configManager.secure.get("rescue_persistent_crash_count", "0");
    doc["boot_counter_persistent"] = persistentStr.toInt();
    doc["last_boot_clean"] = configManager.secure.get("rescue_last_boot_clean", "1");

    String json;
    serializeJson(doc, json);

    rescueHeaders();
    rescueWebserver->raw().send(HTTP_CODE_OK, "application/json", json);
}

/**
 * @brief Handle POST /api/v1/rescue/reboot – reboot device immediately
 */
static void handleRescueReboot() {
    if(!requireRescueAuth())return;
    JsonDocument doc;

    doc["status"] = "ok";
    doc["message"] = "Перезагрузка…";

    String json;
    serializeJson(doc, json);

    RescueMode::markBootStable();

    rescueHeaders();
    rescueWebserver->raw().send(HTTP_CODE_OK, "application/json", json);

    delay(REBOOT_DELAY_MS);
    ESP.restart();  // NOLINT(readability-static-accessed-through-instance)
}

/**
 * @brief Handle POST /api/v1/rescue/ota – firmware upload
 *        Expects multipart/form-data with file field "firmware"
 */
static void handleRescueOtaUpload() {
    auto& server=rescueWebserver->raw();auto& upload=server.upload();
    switch(upload.status){
    case UPLOAD_FILE_START: {
        if(rescueSeenFile){rescueOtaError=true;rescueOtaMessage="Допускается один файл за запрос";rescueOta.abort();break;}
        rescueSeenFile=true;rescueOtaError=false;rescueOtaMessage="";rescueOta.clear();
        if(!rescueAuthorized()){rescueOtaError=true;rescueOtaMessage="Запрос запрещён: проверьте локальное подключение";break;}
        const String mode=server.arg("mode");
        if(mode!="fw"&&mode!="fs"){rescueOtaError=true;rescueOtaMessage="Неверный тип обновления";break;}
        if(!rescueOta.begin(mode=="fs",server.arg("size").c_str(),server.arg("crc32").c_str())){rescueOtaError=true;rescueOtaMessage=rescueOta.error;}
        break;
    }
    case UPLOAD_FILE_WRITE:
        if(!rescueOtaError&&!rescueOta.feed(upload.buf,upload.currentSize)){rescueOtaError=true;rescueOtaMessage=rescueOta.error;}
        break;
    case UPLOAD_FILE_END:
        if(!rescueOtaError&&!rescueOta.finishFile()){rescueOtaError=true;rescueOtaMessage=rescueOta.error;}
        break;
    case UPLOAD_FILE_ABORTED:
        rescueOta.abort();rescueOta.clear();rescueSeenFile=false;rescueOtaError=true;rescueOtaMessage="Загрузка прервана. Повторите в режиме восстановления";break;
    default:break;
    }
}
static void handleRescueOtaFinished() {
    bool auth=rescueAuthorized(),success=false;
    if(auth&&rescueSeenFile&&!rescueOtaError)success=rescueOta.commit();
    if(!success){if(!auth)rescueOtaMessage="Запрос запрещён: проверьте локальное подключение";else if(rescueOtaMessage.isEmpty())rescueOtaMessage=rescueOta.error.isEmpty()?String("Нет полного проверенного образа"):rescueOta.error;rescueOta.abort();}
    else rescueOtaMessage="Образ проверен. Перезагрузка";
    rescueOta.clear();rescueSeenFile=false;rescueOtaError=!success;
    JsonDocument doc;doc["status"]=success?"ok":"error";doc["message"]=rescueOtaMessage;
    String response;serializeJson(doc,response);rescueHeaders();
    rescueWebserver->raw().send(!auth?403:success?200:400,"application/json",response);
    if(success){RescueMode::markBootStable();delay(REBOOT_DELAY_MS);ESP.restart();}
}

/**
 * @brief Handle POST /api/v1/rescue/reset – reset rescue counters (RTC + persistent)
 */
static void handleRescueReset() {
    if(!requireRescueAuth())return;
    JsonDocument doc;

    // Reset RTC
    RtcBootData data{};
    data.magic = RTC_MAGIC;
    data.crashCount = 0;
    writeRtcBoot(data);

    // Reset persistent storage
    configManager.secure.put("rescue_persistent_crash_count", "0");
    configManager.secure.put("rescue_last_boot_clean", "1");

    doc["status"] = "ok";
    doc["message"] = "Счётчики восстановления сброшены";

    String json;
    serializeJson(doc, json);

    rescueHeaders();
    rescueWebserver->raw().send(HTTP_CODE_OK, "application/json", json);

    Logger::info("Rescue counters reset via rescue API", "RescueMode");
}

// Explicit physical recovery action. The backup AP uses the user-selected factory WPA2 credentials;
// no token is needed here, otherwise a forgotten token would deadlock recovery.
static void handleRescueSecurityReset(){
    if(!requireRescueAuth())return;
    rescueHeaders();
    if(!OptionalAuth::resetProtection()){
        rescueWebserver->raw().send(507,"application/json","{\"status\":\"error\",\"message\":\"Не удалось отключить защиту\"}");
        return;
    }
    rescueWebserver->raw().send(200,"application/json","{\"status\":\"ok\",\"message\":\"Защита отключена\"}");
}

/**
 * @brief Register rescue API endpoints isolated to the local AP network
 */
auto RescueMode::registerRescueApi() -> void {
    rescueWebserver->raw().on("/",HTTP_GET,[](){if(!requireRescueAuth())return;rescueWebserver->raw().sendHeader("Location","/rescue");rescueWebserver->raw().send(302,"text/plain","");});
    rescueWebserver->raw().on("/rescue",HTTP_GET,[](){SafeOta::serveRecovery(rescueWebserver->raw());});
    // GET /api/v1/rescue/status — debug info (local AP guard)
    rescueWebserver->raw().on("/api/v1/rescue/status", HTTP_GET, handleRescueStatus);

    rescueWebserver->raw().on("/api/v1/rescue/security/reset",HTTP_POST,handleRescueSecurityReset);

    // POST /api/v1/rescue/reboot — reboot device (local AP guard)
    rescueWebserver->raw().on("/api/v1/rescue/reboot", HTTP_POST, handleRescueReboot);

    // POST /api/v1/rescue/reset — reset rescue counters (local AP guard)
    rescueWebserver->raw().on("/api/v1/rescue/reset", HTTP_POST, handleRescueReset);

    // POST /api/v1/rescue/ota — firmware upload (local AP guard)
    rescueWebserver->raw().on("/api/v1/rescue/ota", HTTP_POST, handleRescueOtaFinished, handleRescueOtaUpload);

    // CORS preflight
    rescueWebserver->raw().onNotFound([]() {
        rescueWebserver->raw().keepAlive(false);
        if (rescueWebserver->raw().method() == HTTP_OPTIONS) {
            rescueHeaders();
            rescueWebserver->raw().send(403,"text/plain; charset=utf-8","Межсайтовые запросы запрещены");
        } else {
            rescueWebserver->raw().send(HTTP_CODE_NOT_FOUND, "text/plain", "Not found");
        }
    });

    Logger::info("Rescue API endpoints registered", "RescueMode");
}
