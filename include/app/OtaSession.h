// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include <Updater.h>
#include <LittleFS.h>
#include "app/OtaValidation.h"
#include "app/FsRecoveryState.h"

namespace SafeOta {
// Keep the final byte uncommitted until raw length, whole-file CRC, eboot CRC (firmware)
// and complete multipart request are confirmed. SDK Updater has no public abort() on
// ESP8266 3.1.2; end(false) otherwise commits a completely filled staging image.
class Session {
  Validator check;
  bool started=false, ended=false, failed=false, fs=false, dirtyFs=false, unmounted=false;
  size_t total=0, written=0;
  uint8_t held=0, prefix[32]{};size_t prefixN=0;bool haveHeld=false,prefixSent=false;
  bool write(const uint8_t* bytes,size_t n){
    if(!n)return true;
    if(fs&&!dirtyFs){
      // Do not touch the partition without a durable recovery flag. Even if
      // a partially written image still contains a valid UI marker, next boot
      // must force the protected AP and flash-resident recovery page.
      if(!FsRecoveryState::markPending()){
        error="Не удалось сохранить флаг восстановления. Запись не начата";abort();return false;
      }
      dirtyFs=true;
    }
    if(Update.write(const_cast<uint8_t*>(bytes),n)!=n){error="Ошибка записи Flash";abort();return false;}
    written+=n;return true;
  }
  bool holdLast(const uint8_t* bytes,size_t n){
    if(!n)return true;
    if(haveHeld&&!write(&held,1))return false;
    if(n>1&&!write(bytes,n-1))return false;
    held=bytes[n-1];haveHeld=true;return true;
  }
public:
  String error;
  bool begin(bool filesystem,const char* size,const char* crc){
    if(started||ended){error="Допускается один файл за запрос";abort();return false;}
    size_t expected;uint32_t hash;
    if(failed||!parseSize(size,expected)||!parseCRC(crc,hash)||!check.begin(filesystem,expected,hash)){
      error="Неверный размер образа или CRC32";failed=true;return false;
    }
    if(ESP.getFlashChipRealSize()!=0x400000 || ESP.getFlashChipSize()!=0x400000){error="Требуется ESP8266 с Flash 4 МБ";failed=true;return false;}
    fs=filesystem;total=expected;
    if(fs){LittleFS.end();unmounted=true;}
    if(!Update.begin(expected,fs?U_FS:U_FLASH)){
      error="Не удалось подготовить запись: проверьте размер и свободное место";failed=true;if(unmounted){LittleFS.begin();unmounted=false;}return false;
    }
    started=true;return true;
  }
  bool feed(const uint8_t* bytes,size_t n){
    if(!started||failed||ended||!check.feed(bytes,n)){error="Неверный заголовок или размер образа";abort();return false;}
    // Buffer first 32 bytes. Reject wrong filesystem superblock before writing any data.
    if(!prefixSent){
      const size_t need=sizeof(prefix)-prefixN,take=n<need?n:need;
      memcpy(prefix+prefixN,bytes,take);prefixN+=take;bytes+=take;n-=take;
      if(prefixN<sizeof(prefix))return true;
      if(!holdLast(prefix,sizeof(prefix)))return false;
      prefixSent=true;
    }
    return holdLast(bytes,n);
  }
  bool finishFile(){
    if(!started||failed||ended||!haveHeld||!check.complete()||written+1!=total){error="Образ неполный или повреждён";abort();return false;}
    ended=true;return true;
  }
  bool commit(){
    if(!started||failed||!ended||!haveHeld||written+1!=total){error="Нет полного проверенного образа";abort();return false;}
    if(!write(&held,1))return false;
    haveHeld=false;
    if(!Update.end(false)){error="Не удалось завершить запись Flash";failed=true;started=false;return false;}
    started=false;
    // Even a fully written file might not be a mountable filesystem. Startup
    // must keep the recovery flag if mounting or clearing EEPROM fails.
    if(fs){
      if(!LittleFS.begin()){error="Образ записан, но файловая система не монтируется";failed=true;return false;}
      unmounted=false;
      if(!FsRecoveryState::clearPending()){error="Образ записан, но флаг восстановления не снят";failed=true;return false;}
    }
    return true;
  }
  void abort(){
    // The final byte is deliberately retained; do not allow SDK to schedule eboot on abort.
    if(started&&Update.isRunning())Update.end(false);
    started=false;failed=true;ended=false;haveHeld=false;
    if(unmounted&&!dirtyFs){LittleFS.begin();unmounted=false;}
  }
  void clear(){*this=Session{};}
  bool dirtyFilesystem() const{return dirtyFs;}
  size_t received()const{return check.received();}
  size_t expected()const{return total;}
};
}
