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
#include <Logger.h>
#include <utility>

#include "wireless/WiFiManager.h"
#include "display/DisplayManager.h"
#include "config/ConfigManager.h"
#include "app/App.h"
extern ConfigManager configManager;

/**
 * @brief WifiManager constructor
 *
 * @param staSsid The SSID for the WiFi station mode
 * @param staPass The password for the WiFi station mode
 * @param apSsid The SSID for the WiFi access point mode
 * @param apPass The password for the WiFi access point mode
 */
WiFiManager::WiFiManager(const char* staSsid, const char* staPass, const char* apSsid, const char* apPass)
    : _staSsid(staSsid), _staPass(staPass), _apSsid(apSsid), _apPass(apPass) {}

auto WiFiManager::begin() -> void {
    WiFi.persistent(false);
    if (!startStationMode()) startAccessPointMode();
}

auto WiFiManager::startStationMode() -> bool {
    if(_staSsid.isEmpty())return false;
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(_staSsid.c_str(),_staPass.c_str());
    _stationWanted=true;_apMode=false;_recovering=false;
    _connectionState=F("connecting");_recovery.stationStarted(millis());
    return true; // queued, no blocking boot wait
}

bool WiFiManager::startFallback(){
    const bool hadAp=_apMode&&(WiFi.getMode()==WIFI_AP||WiFi.getMode()==WIFI_AP_STA);
    if(WiFi.getMode()!=WIFI_AP_STA&&!WiFi.mode(WIFI_AP_STA))return false;
    if(!hadAp&&!WiFi.softAP(_apSsid,_apPass))return false;
    _apMode=true;_recovering=true;return true;
}
void WiFiManager::restoreSavedStation(){
    _scanRestoreAp=false;
    if(_staSsid.isEmpty()){startAccessPointMode();return;}
    WiFi.persistent(false);
    // Keep setup AP online while retrying the previous known credentials.
    _stationWanted=true;
    if(!startFallback()){WiFi.mode(WIFI_STA);_apMode=false;_recovering=false;}
    WiFi.disconnect(false,false);WiFi.setAutoReconnect(true);
    WiFi.begin(_staSsid.c_str(),_staPass.c_str());_recovery.stationStarted(millis());
}

void WiFiManager::clearScan(){
    WiFi.scanDelete();_scanPending=false;_scanAbandoned=false;
    if(_scanWasApOnly||_scanWasOfflineSta){_scanRestoreAp=true;_scanRestoreAt=millis();}
    _scanWasApOnly=false;_scanWasOfflineSta=false;
}
void WiFiManager::serviceScan(uint32_t now){
    if(_scanPending&&now-_scanStartedAt>15000u){
        _scanAbandoned=true;
        if(WiFi.scanComplete()!=WIFI_SCAN_RUNNING)clearScan();
    }
    // Restore AP-only after the HTTP reply had time to leave, avoid stale STA
    // left enabled by SDK scan. Never change radio during a queued manual connect.
    if(_scanRestoreAp&&now-_scanRestoreAt>=500u){
        _scanRestoreAp=false;
        if(!_connecting&&_apMode){
            if(!_stationWanted)WiFi.mode(WIFI_AP);
            else if(!isConnected()){WiFi.setAutoReconnect(true);WiFi.begin(_staSsid.c_str(),_staPass.c_str());_recovery.stationStarted(now);}
        }
    }
}
WiFiManager::ScanState WiFiManager::scanNetworks(JsonArray out){
    if(_connecting||(_stationWanted&&!isConnected()&&!_apMode))return ScanState::Busy;
    uint32_t now=millis();
    if(_scanPending){
        int count=WiFi.scanComplete();
        if(count==WIFI_SCAN_RUNNING)return now-_scanStartedAt>15000u?ScanState::Failed:ScanState::Running;
        if(_scanAbandoned||count<0){clearScan();return ScanState::Failed;}
        if(ESP.getFreeHeap()<8500u){clearScan();return ScanState::LowMemory;}
        // Fixed-size strongest 24 indices, no list of copied SSIDs.
        uint8_t best[24];unsigned n=0;
        for(int i=0;i<count;i++){
            int32_t r=WiFi.RSSI(i);unsigned pos=0;
            while(pos<n&&WiFi.RSSI(best[pos])>=r)++pos;
            if(pos>=sizeof(best))continue;
            if(n<sizeof(best))++n;
            for(unsigned k=n-1;k>pos;--k)best[k]=best[k-1];
            best[pos]=uint8_t(i);
        }
        for(unsigned j=0;j<n;j++){
            auto i=best[j];auto item=out.add<JsonObject>();
            item["ssid"]=WiFi.SSID(i);item["channel"]=WiFi.channel(i);
            item["rssi"]=WiFi.RSSI(i);item["enc"]=WiFi.encryptionType(i);
        }
        clearScan();return ScanState::Ready;
    }
    if(ESP.getFreeHeap()<16000u||ESP.getMaxFreeBlockSize()<9000u)return ScanState::LowMemory;
    _scanRestoreAp=false;_scanWasApOnly=!_stationWanted&&WiFi.getMode()==WIFI_AP;
    _scanWasOfflineSta=_stationWanted&&!isConnected()&&_apMode;
    const int result=WiFi.scanNetworks(true,false);
    if(result==WIFI_SCAN_RUNNING){_scanPending=true;_scanAbandoned=false;_scanStartedAt=now;return ScanState::Running;}
    clearScan();return ScanState::Failed;
}

auto WiFiManager::connectToNetwork(const char* ssid,const char* pass,uint32_t timeoutMs) -> bool {
    if(_connecting||(_scanPending&&!_scanAbandoned)||!ssid||!ssid[0]||strlen(ssid)>32||!pass||strlen(pass)>64||timeoutMs<1000u||timeoutMs>60000u)return false;
    _scanRestoreAp=false;_pendingSsid=ssid;_pendingPass=pass;
    // String assignment on ESP8266 may fail in a fragmented heap. Validate before
    // touching the radio or credentials.
    if(_pendingSsid!=ssid||_pendingPass!=pass){_pendingSsid="";_pendingPass="";return false;}
    _connectTimeout=timeoutMs;_queuedAt=millis();_connecting=true;_connectStarted=false;
    _connectionState=F("connecting");_connectionError="";
    return true;
}

auto WiFiManager::isConnected() -> bool {return WiFi.status()==WL_CONNECTED && WiFi.localIP()!=IPAddress(0,0,0,0);}
auto WiFiManager::getConnectedSSID() -> String { return WiFi.SSID(); }

auto WiFiManager::startAccessPointMode() -> bool {
    _stationWanted=false;_recovering=false;_scanRestoreAp=false;_apRetryAt=millis();
    WiFi.persistent(false);WiFi.setAutoReconnect(false);
    if(!WiFi.mode(WIFI_AP)||!WiFi.softAP(_apSsid,_apPass)){_apMode=false;return false;}
    _apMode=true;return true;
}

auto WiFiManager::isApMode() const -> bool { return _apMode; }
auto WiFiManager::getIP() const -> IPAddress { return _apMode ? WiFi.softAPIP() : WiFi.localIP(); }

void WiFiManager::loop(){
    uint32_t now=millis();serviceScan(now);
    if(_connecting){
        if(!_connectStarted){
            if(now-_queuedAt<400u)return;
            WiFi.persistent(false);
            if(!startFallback()){
                _connecting=false;_pendingPass="";_pendingSsid="";
                _connectionState=F("error");_connectionError=F("Не удалось открыть точку для смены Wi-Fi");
                return;
            }
            _recovering=false;
            WiFi.disconnect(false,false);WiFi.setAutoReconnect(true);
            WiFi.begin(_pendingSsid.c_str(),_pendingPass.c_str());
            _connectStarted=true;_connectStartedAt=now;App::invalidate();return;
        }
        if(isConnected()&&WiFi.SSID()==_pendingSsid){
            if(configManager.saveWiFi(_pendingSsid.c_str(),_pendingPass.c_str())){
                _staSsid=std::move(_pendingSsid);_staPass=std::move(_pendingPass);
                _stationWanted=true;_recovering=false;
                _connectionState=F("connected");_connectionError="";
                _apMode=false;_recovery.online();
            }else{
                _connectionState=F("error");_connectionError=F("Сеть подключена, но настройки не сохранены; возврат к прежней сети");
                restoreSavedStation();
            }
            _connecting=false;_pendingPass="";_pendingSsid="";App::invalidate();return;
        }
        if(now-_connectStartedAt>=_connectTimeout){
            _connecting=false;_pendingPass="";_pendingSsid="";
            _connectionState=F("error");_connectionError=F("Не удалось подключиться к Wi-Fi; возврат к прежней сети");
            restoreSavedStation();App::invalidate();
        }
        return;
    }
    if(!_stationWanted&&!_apMode&&now-_apRetryAt>=10000u){startAccessPointMode();App::invalidate();return;}
    const bool connected=isConnected();
    if(connected){
        _recovery.online();
        if(_recovering){_recovering=false;_apMode=false;App::invalidate();}
        if(!_connectionState.equals(F("error"))&&!_connectionState.equals(F("connected")))_connectionState=F("connected");
        return;
    }
    if(_stationWanted&&!_connectionState.equals(F("error"))&&!_connectionState.equals(F("connecting")))_connectionState=F("connecting");
    auto action=_recovery.tick(now,false,_stationWanted,_apMode,_scanPending&&!_scanAbandoned);
    if(action.openAp&&startFallback())App::invalidate();
    if(action.retry){
        // Retry only while no IP is established, and with bounded backoff.
        // Saved credentials in secure store are not modified by this operation.
        if(WiFi.getMode()!=WIFI_STA&&WiFi.getMode()!=WIFI_AP_STA)
            WiFi.mode(_apMode?WIFI_AP_STA:WIFI_STA);
        WiFi.setAutoReconnect(true);
        WiFi.begin(_staSsid.c_str(),_staPass.c_str());
    }
}
