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

#include <ArduinoJson.h>
#include <LittleFS.h>

#include <Logger.h>
#include "config/ConfigManager.h"
#include "config/SecureStorage.h"

ConfigManager::ConfigManager(const char* filename) : filename(filename), secure() {}

/**
 * @brief Loads the configuration from a file stored in SPIFFS
 *
 * @return true if the configuration was successfully loaded and parsed false otherwise
 */
auto ConfigManager::load(bool allowFilesystem) -> bool {
    // Credentials survive filesystem OTA; load them even if the config file is absent.
    String savedSsid,savedPassword;
    if(!secure.getChecked("wifi_ssid",savedSsid)||!secure.getChecked("wifi_password",savedPassword))return false;
    if(savedSsid.length()<=32&&savedPassword.length()<=64){
        this->ssid=savedSsid.c_str();this->password=savedPassword.c_str();
    }
    // RC3 uses trusted local-network access. Ignore and remove obsolete RC1 token.
    if(!secure.get("api_token","").isEmpty())secure.remove("api_token");
    if (!allowFilesystem || !LittleFS.begin()) return false;
    File file = LittleFS.open(filename.c_str(), "r");
    if (!file || file.size()>4096 || file.size()==0) return false;
    JsonDocument doc;
    if (deserializeJson(doc,file)||doc.overflowed()||!doc.is<JsonObject>()) { file.close(); return false; }
    file.close();
    const auto rotation=doc["lcd_rotation"]|LCD_ROTATION;
    if(rotation>=0 && rotation<=7) lcd_rotation=rotation;
    this->ntp_server=(doc["ntp_server"]|"");
    bool migrate=false;
    if(this->ssid.empty() && doc["wifi_ssid"].is<const char*>()){
      const char* legacySsid=doc["wifi_ssid"]|"";
      const char* legacyPassword=doc["wifi_password"]|"";
      if(*legacySsid){
          if(!saveWiFi(legacySsid,legacyPassword))return false;
          migrate=true;
      }
    }
    if(doc.containsKey("api_token"))migrate=true; // sanitize legacy config; do not ingest token
    if(migrate) ConfigManager::save();

    return true;
}

/**
 * @brief Retrieves the current Wi-Fi SSID
 *
 * @return The SSID as a c style string
 */
auto ConfigManager::getSSID() const -> const char* { return ssid.c_str(); }

/**
 * @brief Retrieves the current Wi-Fi password
 *
 * @return The password as a c style string
 */
auto ConfigManager::getPassword() const -> const char* { return password.c_str(); }

/**
 * @brief Retrieves the LCD rotation setting
 *
 * @return The rotation of the LCD
 */
auto ConfigManager::getLCDRotation() const -> uint8_t { return lcd_rotation; }

/**
 * @brief Set LCD rotation in memory
 *
 * @param newRotation Rotation value in range [0, 7]
 *
 * @return void
 */
auto ConfigManager::setLCDRotation(uint8_t newRotation) -> void { lcd_rotation = newRotation; }

/**
 * @brief Set WiFi credentials in memory
 * @param newSsid The SSID
 * @param newPassword The password
 *
 * @return void
 */
auto ConfigManager::saveWiFi(const char* newSsid,const char* newPassword) -> bool {
    if(!newSsid||!*newSsid||strlen(newSsid)>32||!newPassword||strlen(newPassword)>64)return false;
    // Persist the confirmed pair independently of unrelated filesystem settings.
    if(!secure.putCredentials(newSsid,newPassword))return false;
    ssid=newSsid;password=newPassword;
    return true;
}
/**
 * @brief Save the current configuration to the file
 *
 * @param clearWifiCreds If true wifi credentials will be cleared from json config
 *
 * @return true if the configuration was successfully saved false otherwise
 */
auto ConfigManager::save() -> bool {
    if(!LittleFS.begin()) return false;
    File file=LittleFS.open("/config.tmp","w");
    if(!file) return false;
    JsonDocument doc;
    doc["lcd_rotation"]=lcd_rotation;
    if(!ntp_server.empty())doc["ntp_server"]=ntp_server.c_str();
    if(doc.overflowed()){file.close();LittleFS.remove("/config.tmp");return false;}
    auto expected=measureJson(doc);auto count=serializeJson(doc,file);file.close();
    if(count!=expected){LittleFS.remove("/config.tmp");return false;}
    if(!LittleFS.rename("/config.tmp",filename.c_str())){
      LittleFS.remove("/config.tmp");return false;
    }
    return true;
}
