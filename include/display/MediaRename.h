// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "display/MediaValidation.h"
#include <stddef.h>
#include <string.h>

// The exact transaction policy is shared by the device and a native littlefs
// test. A single filesystem rename performs the commit; no copying, unlinking,
// or replacement of a different file.
namespace MediaRename {
enum class Result : uint8_t {
    Success, InvalidName, DifferentType, NotFound,
    Ambiguous, DestinationExists, Playing, WeatherAssigned, StorageError
};
constexpr size_t PathSize = sizeof("/gifs/") + MediaValidation::MaxName;
inline void path(char (&dst)[PathSize],const char* prefix,const char* name,size_t n) {
    const size_t p=strlen(prefix);
    memcpy(dst,prefix,p);memcpy(dst+p,name,n);dst[p+n]='\0';
}
// Storage exposes exists(const char*), regular(const char*) and
// rename(const char*,const char*) -> bool. Device server is single-threaded;
// no other filesystem mutation occurs between destination check and rename.
template<class Storage>
Result run(Storage& fs,const char* from,size_t fromLen,const char* to,size_t toLen,
           bool playing,bool assigned) {
    using MediaValidation::Kind;
    const auto oldKind=MediaValidation::filenameKind(from,fromLen);
    const auto newKind=MediaValidation::filenameKind(to,toLen);
    if(oldKind==Kind::Invalid||newKind==Kind::Invalid)return Result::InvalidName;
    if(oldKind!=newKind)return Result::DifferentType;
    char oldNormal[PathSize],oldLegacy[PathSize],newNormal[PathSize],newLegacy[PathSize];
    path(oldNormal,"/gif/",from,fromLen);path(oldLegacy,"/gifs/",from,fromLen);
    const bool presentNormal=fs.exists(oldNormal),presentLegacy=fs.exists(oldLegacy);
    if(presentNormal&&presentLegacy)return Result::Ambiguous;
    if(!presentNormal&&!presentLegacy)return Result::NotFound;
    const char* src=presentNormal?oldNormal:oldLegacy;
    if(!fs.regular(src))return Result::NotFound;
    // Identical rename is an idempotent success, no writes or playback changes.
    if(fromLen==toLen&&memcmp(from,to,fromLen)==0)return Result::Success;
    if(assigned)return Result::WeatherAssigned;
    if(playing)return Result::Playing;
    path(newNormal,"/gif/",to,toLen);path(newLegacy,"/gifs/",to,toLen);
    if(fs.exists(newNormal)||fs.exists(newLegacy))return Result::DestinationExists;
    const char* dst=presentNormal?newNormal:newLegacy;
    return fs.rename(src,dst)?Result::Success:Result::StorageError;
}
} // namespace MediaRename
