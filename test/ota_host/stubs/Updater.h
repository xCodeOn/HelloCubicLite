#pragma once
#include "Arduino.h"
#include "config/ConfigManager.h"
#define U_FW 0
#define U_FLASH U_FW
#define U_FS 100
struct FakeUpdater {
 bool active=false,complete=false,failWrite=false,failBegin=false,failEnd=false,unmarkedFsWrite=false;
 size_t expected=0,received=0,calls=0,commits=0,aborts=0;
 int mode=0;
 bool begin(size_t n,int m){if(failBegin||active)return false;expected=n;received=0;mode=m;active=true;return true;}
 bool isRunning(){return active;}
 size_t write(uint8_t*,size_t n){if(mode==U_FS&&configManager.secure.get("fs_update_pending")!="1")unmarkedFsWrite=true;if(failWrite||!active||received+n>expected)return 0;received+=n;return n;}
 bool end(bool evenIfRemaining){calls++;if(!active)return false;active=false;if(!failEnd&&(received==expected||evenIfRemaining)){commits++;return true;}aborts++;return false;}
 String getErrorString(){return "mock failure";}
};inline FakeUpdater Update;
