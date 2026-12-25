// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/ScreenLibrary.h"
#include <LittleFS.h>
#include <cstdio>
namespace ScreenLibrary {
namespace {void pathFor(uint8_t slot,char (&path)[18]){snprintf(path,sizeof path,"/screen%u.dat",unsigned(slot));}}
Result read(uint8_t slot,WidgetLayout& layout){
    if(!validSlot(slot))return Result::invalid;char path[18];pathFor(slot,path);
    if(!LittleFS.exists(path))return Result::missing;
    auto f=LittleFS.open(path,"r");if(!f)return Result::storage;
    if(f.size()!=encodedSize){f.close();return Result::invalid;}
    uint8_t bytes[encodedSize];auto n=f.read(bytes,sizeof bytes);f.close();
    return n==sizeof bytes&&decode(bytes,sizeof bytes,layout)?Result::ok:Result::invalid;
}
Result save(uint8_t slot,const WidgetLayout& layout){
    if(!validSlot(slot))return Result::invalid;uint8_t bytes[encodedSize];if(!encode(layout,bytes,sizeof bytes))return Result::invalid;
    char path[18];pathFor(slot,path);constexpr const char* temp="/screen.tmp";auto f=LittleFS.open(temp,"w");if(!f)return Result::storage;
    size_t written=f.write(bytes,sizeof bytes);f.close();
    if(written!=sizeof bytes||!LittleFS.rename(temp,path)){LittleFS.remove(temp);return Result::storage;}return Result::ok;
}
Result remove(uint8_t slot){if(!validSlot(slot))return Result::invalid;char path[18];pathFor(slot,path);if(!LittleFS.exists(path))return Result::missing;return LittleFS.remove(path)?Result::ok:Result::storage;}
}
