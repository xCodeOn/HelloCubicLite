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

#include <array>
#include <new>
#include <utility>
#include <cstdio>
#include <EEPROM.h>
#include <Logger.h>
#include <ESP8266WiFi.h>
#include <user_interface.h>
#include <BearSSLHelpers.h>

#include "config/SecureStorage.h"

static const std::array<uint8_t, 4> NVS_MAGIC = {{'N', 'V', 'S', '1'}};
static constexpr uint8_t LEN_SHIFT = 8;
static constexpr uint8_t LEN_HIGH_IDX = 4;
static constexpr uint8_t LEN_LOW_IDX = 5;
static constexpr uint8_t LEN_MASK = 0xFF;
static constexpr size_t KEY_LEN = 32;

static String kvSalt;

/**
 * @brief Set the public salt used in key derivation
 *
 * @param salt The public salt string
 */
void SecureStorage::setSalt(const String& salt) { kvSalt = salt; }

/**
 * @brief Derive the obfuscation key from device-unique parameters and public salt
 *
 * @param out32 Output buffer for the 32-byte derived key
 *
 * @returns void
 */
static void deriveKey(uint8_t* out32) {
    uint8_t mac[6]{};WiFi.macAddress(mac);
    // Exact original byte sequence: uppercase STA MAC + decimal chip ID +
    // public salt. No heap concatenation that can silently truncate the key.
    char identity[32];
    snprintf(identity,sizeof(identity),"%02X:%02X:%02X:%02X:%02X:%02X%lu",
        mac[0],mac[1],mac[2],mac[3],mac[4],mac[5],static_cast<unsigned long>(system_get_chip_id()));
    br_sha256_context ctx;
    br_sha256_init(&ctx);
    br_sha256_update(&ctx,identity,strlen(identity));
    br_sha256_update(&ctx,kvSalt.c_str(),kvSalt.length());
    br_sha256_out(&ctx, out32);
}

SecureStorage::SecureStorage(size_t eepromSize) : _eepromSize(eepromSize), _doc() {}

/**
 * @brief Initialize the EEPROM-backed NVS and load any existing data
 *
 *
 * @return true on success false on failure
 */
auto SecureStorage::begin() -> bool {
    Logger::info("EEPROM init start", "SecureStorage");

    if(kvSalt.isEmpty()||ESP.getFreeHeap()<5000u||ESP.getMaxFreeBlockSize()<2500u){_ready=false;return false;}
    EEPROM.begin(static_cast<int>(_eepromSize));
    _preserveExisting=false;

    if (!loadToMemory()) {
        if(_preserveExisting){_ready=false;return false;}
        Logger::warn("No existing NVS data found, initializing new storage", "SecureStorage");
        _doc.clear();_doc.to<JsonObject>();

        if (!flushToEEPROM()) {
            Logger::error("Failed to initialize NVS in EEPROM", "SecureStorage");
            _ready = false;

            return false;
        }
    }

    _ready = true;

    return true;
}

/**
 * @brief Load existing NVS data from EEPROM into the in-memory JSON document
 *
 * The EEPROM layout is:
 *
 * - bytes 0..3: magic ('N','V','S','x'), x represents version
 *
 * - bytes 4..5: payload length (big-endian)
 *
 * - bytes 6..(6+len-1): JSON payload
 *
 * @return true on success false on failure
 */
auto const SecureStorage::loadToMemory() -> bool {
    // 2 bytes length + 4 bytes magic
    const size_t headerSize = 6;

    if (_eepromSize <= headerSize) {
        return false;
    }

    for (size_t i = 0; i < 4; ++i) {
        if (EEPROM.read((int)i) != NVS_MAGIC[i]) {
            Logger::warn("NVS magic not found in EEPROM", "SecureStorage");

            return false;
        }
    }

    _preserveExisting=true; // existing NVS marker: never erase on decode/allocation failure
    uint16_t len = (static_cast<uint16_t>(EEPROM.read(LEN_HIGH_IDX)) << LEN_SHIFT) |
                   static_cast<uint16_t>(EEPROM.read(LEN_LOW_IDX));
    size_t payloadMax = _eepromSize - headerSize;

    if (len == 0 || len > payloadMax) {
        Logger::warn("Invalid NVS length in EEPROM", "SecureStorage");

        return false;
    }

    char* buf = new(std::nothrow) char[len + 1];
    if(!buf)return false;
    for (uint16_t i = 0; i < len; ++i) {
        buf[i] = static_cast<char>(EEPROM.read(static_cast<int>(headerSize + i)));
    }

    buf[len] = '\0';

    // De-obfuscate using derived key
    std::array<uint8_t, KEY_LEN> key;
    deriveKey(key.data());
    for (uint16_t i = 0; i < len; ++i) {
        buf[i] ^= key[static_cast<size_t>(i) % KEY_LEN];
    }

    DeserializationError err = deserializeJson(_doc, buf);

    if (err||_doc.overflowed()||(!_doc.isNull()&&!_doc.is<JsonObject>())) {
        Logger::warn(String("Failed to parse NVS JSON: " + String(err.c_str())).c_str(), "SecureStorage");
        _doc.clear();

        delete[] buf;

        return false;
    }

    delete[] buf;
    // Legacy factory initialization could serialize a null empty document.
    // It held no credentials and is equivalent to an empty object, without
    // another EEPROM write. The next normal mutation writes the object.
    if(_doc.isNull())_doc.to<JsonObject>();

    Logger::info("NVS data loaded from EEPROM", "SecureStorage");

    return true;
}

/**
 * @brief Flush the in-memory JSON document to EEPROM
 *
 * @return true on success false on failure
 */
auto const SecureStorage::flushToEEPROM() -> bool {
    const size_t headerSize = 6;
    size_t payloadMax = _eepromSize - headerSize;

    if(_doc.overflowed()||kvSalt.isEmpty())return false;
    const auto expected=measureJson(_doc);
    if(!expected||expected>payloadMax)return false;
    String out;if(!out.reserve(expected))return false;
    size_t written=serializeJson(_doc,out);
    if(written!=expected||out.length()!=expected){
        Logger::error("Serialized NVS too large for EEPROM", "SecureStorage");

        return false;
    }

    for (size_t i = 0; i < 4; ++i) {
        EEPROM.write(static_cast<int>(i), NVS_MAGIC[i]);
    }

    auto len = static_cast<uint16_t>(written);
    EEPROM.write(LEN_HIGH_IDX, static_cast<uint8_t>((len >> LEN_SHIFT) & LEN_MASK));
    EEPROM.write(LEN_LOW_IDX, static_cast<uint8_t>(len & LEN_MASK));

    // Obfuscate using derived key
    std::array<uint8_t, KEY_LEN> key;
    deriveKey(key.data());
    for (uint16_t i = 0; i < len; ++i) {
        uint8_t obfuscatedString = out.charAt(i) ^ key[static_cast<size_t>(i) % KEY_LEN];
        EEPROM.write(static_cast<int>(headerSize + i), obfuscatedString);
    }

    if (!EEPROM.commit()) {
        Logger::error("EEPROM commit failed", "SecureStorage");

        return false;
    }

    Logger::info(("NVS commit success size " + String(written)).c_str(), "SecureStorage");

    return true;
}

/**
 * @brief Store a key/value pair in the secure NVS
 *
 * @param key The key to set
 * @param value The string value to store
 * @return true on success false otherwise
 */
auto SecureStorage::put(const char* key, const char* value) -> bool {
    if (!_ready) {
        if (!begin()) {
            Logger::error("SecureStorage not initialized", "SecureStorage");
            return false;
        };
    }

    if(!strcmp(_doc[key]|"",value))return true;
    JsonDocument previous=_doc;if(previous.overflowed())return false;
    if(!_doc[key].set(value)||_doc.overflowed()){_doc=std::move(previous);return false;}
    if(flushToEEPROM())return true;
    _doc=std::move(previous);flushToEEPROM();return false;
}

bool SecureStorage::putCredentials(const char* ssid,const char* password){
    if(!_ready&&!begin())return false;
    if(!strcmp(_doc["wifi_ssid"]|"",ssid)&&!strcmp(_doc["wifi_password"]|"",password))return true;
    JsonDocument previous=_doc;if(previous.overflowed())return false;
    if(!_doc["wifi_ssid"].set(ssid)||!_doc["wifi_password"].set(password)||_doc.overflowed()){_doc=std::move(previous);return false;}
    if(flushToEEPROM())return true;
    _doc=std::move(previous);flushToEEPROM();return false;
}

bool SecureStorage::putOptionalAuth(bool enabled,const char* token){
    if(!_ready&&!begin())return false;
    if(enabled&&!strcmp(_doc["auth_enabled"]|"","1")&&!strcmp(_doc["auth_secret"]|"",token))return true;
    if(!enabled&&!(_doc["auth_enabled"]|"")[0]&&!(_doc["auth_secret"]|"")[0])return true;
    JsonDocument previous=_doc;
    if(previous.overflowed())return false;
    if(enabled){if(!_doc["auth_enabled"].set("1")||!_doc["auth_secret"].set(token)){_doc=std::move(previous);return false;}}
    else {_doc.remove("auth_enabled");_doc.remove("auth_secret");}
    if(!_doc.overflowed()&&flushToEEPROM())return true;
    _doc=std::move(previous);flushToEEPROM();return false;
}

/**
 * @brief Remove a key from the NVS store
 *
 * @param key The key to remove
 *
 * @return true on success false otherwise
 */
auto SecureStorage::remove(const char* key) -> bool {
    if (!_ready) {
        if (!begin()) {
            return false;
        }
    }

    JsonDocument previous=_doc;if(previous.overflowed())return false;
    _doc.remove(key);
    if(flushToEEPROM())return true;
    _doc=std::move(previous);flushToEEPROM();return false;
}

/**
 * @brief Retrieve a string value from NVS
 *
 * @param key The key to read
 * @param defaultValue Value to return if key missing (optional)
 *
 * @return String containing the stored value or default
 */
auto SecureStorage::get(const char* key, const char* defaultValue) -> String {
    if (!_ready) {
        if (!begin()) {
            return defaultValue != nullptr ? String(defaultValue) : String();
        }
    }

    if (_doc[key].isNull()) {
        return defaultValue != nullptr ? String(defaultValue) : String();
    }

    const char* valuePtr = _doc[key];

    return valuePtr != nullptr ? String(valuePtr) : (defaultValue != nullptr ? String(defaultValue) : String());
}


bool SecureStorage::getChecked(const char* key,String& value,const char* defaultValue){
    if(!_ready&&!begin())return false;
    const char* raw=_doc[key]|defaultValue;
    if(!raw)raw="";
    value=raw;return value.length()==strlen(raw)&&strcmp(value.c_str(),raw)==0;
}
bool SecureStorage::weatherPending() const{return _ready&&(_doc.containsKey("weather_pending_crc")||_doc.containsKey("weather_previous"));}
bool SecureStorage::beginWeatherKey(const char* key,uint32_t settingsCrc){
    if(!_ready&&!begin())return false;
    if(weatherPending())return false;
    const char* old=_doc["weather_key"]|"";
    if(!strcmp(old,key))return true;
    // Keep an owned rollback document; old key copied from it so JSON slot
    // growth cannot invalidate the source pointer before copying.
    JsonDocument previous=_doc;if(previous.overflowed())return false;
    old=previous["weather_key"]|"";
    char crc[9];snprintf(crc,sizeof(crc),"%08lx",static_cast<unsigned long>(settingsCrc));
    if(!_doc["weather_previous"].set(old)||!_doc["weather_pending_crc"].set(static_cast<const char*>(crc))||
       !_doc["weather_key"].set(key)||_doc.overflowed()){
        _doc=std::move(previous);return false;
    }
    if(flushToEEPROM())return true;
    _doc=std::move(previous);flushToEEPROM();return false;
}
bool SecureStorage::resolveWeatherKey(bool fileExists,uint32_t settingsCrc){
    if(!_ready&&!begin())return false;
    if(!weatherPending())return true;
    auto old=_doc["weather_previous"].as<JsonString>();auto pending=_doc["weather_pending_crc"].as<JsonString>();
    if(!old.c_str()||old.size()>96||!pending.c_str()||pending.size()!=8)return false;
    for(size_t i=0;i<8;i++){const char c=pending.c_str()[i];if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;}
    char crc[9];snprintf(crc,sizeof(crc),"%08lx",static_cast<unsigned long>(settingsCrc));
    const bool committed=fileExists&&!strcmp(crc,pending.c_str());
    JsonDocument previous=_doc;if(previous.overflowed())return false;
    if(!committed){const char* oldKey=previous["weather_previous"]|"";if(!_doc["weather_key"].set(oldKey)||_doc.overflowed()){_doc=std::move(previous);return false;}}
    _doc.remove("weather_previous");_doc.remove("weather_pending_crc");
    if(flushToEEPROM())return true;
    _doc=std::move(previous);flushToEEPROM();return false;
}
