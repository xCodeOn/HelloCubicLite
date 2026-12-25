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

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <ESP8266WiFi.h>
#include <Arduino.h>
#include <ArduinoJson.h>
#include "wireless/RecoveryPolicy.h"

class WiFiManager {
   public:
    WiFiManager(const char* staSsid, const char* staPass, const char* apSsid, const char* apPass);
    void begin();
    void loop();
    bool startStationMode();
    bool startAccessPointMode();
    bool isApMode() const;
    const String& connectionState() const { return _connectionState; }
    const String& connectionError() const { return _connectionError; }
    IPAddress getIP() const;
    enum class ScanState:uint8_t { Ready, Running, Busy, LowMemory, Failed };
    ScanState scanNetworks(JsonArray out);
    bool networkWorkBusy() const{return _connecting||(_scanPending&&!_scanAbandoned)||_scanRestoreAp;}
    bool connectToNetwork(const char* ssid, const char* pass, uint32_t timeoutMs = 10000);
    static bool isConnected();
    static String getConnectedSSID();

   private:
    String _staSsid;
    String _staPass;
    const char* _apSsid;
    const char* _apPass;
    bool _apMode = false;
    bool _recovering=false;
    WifiRecovery::Policy _recovery;
    bool _stationWanted=false;
    bool _scanPending=false,_scanAbandoned=false,_scanRestoreAp=false,_scanWasApOnly=false,_scanWasOfflineSta=false;
    uint32_t _scanStartedAt=0,_scanRestoreAt=0,_apRetryAt=0;
    bool startFallback();
    void restoreSavedStation();
    void clearScan();
    void serviceScan(uint32_t now);
    String _pendingSsid,_pendingPass,_connectionState="idle",_connectionError;
    uint32_t _queuedAt=0,_connectStartedAt=0,_connectTimeout=15000;
    bool _connecting=false,_connectStarted=false;
};

#endif  // WIFI_MANAGER_H
