// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "display/MediaValidation.h"
#include <stddef.h>
#include <stdio.h>
#if defined(ARDUINO_ARCH_ESP8266)
#include <pgmspace.h>
#define MEDIA_JSON_SNPRINTF snprintf_P
#define MEDIA_JSON_FMT(x) PSTR(x)
#else
#define MEDIA_JSON_SNPRINTF snprintf
#define MEDIA_JSON_FMT(x) (x)
#endif

// Names are restricted to safe ASCII punctuation and Russian UTF-8 by the
// existing validator; JSON quotes, backslashes, controls and NUL are rejected.
// Format one bounded row/tail on stack, never a 64-row document or second String.
namespace MediaListJson {
constexpr size_t RowCapacity=176;
constexpr size_t TailCapacity=192;
inline size_t row(char* dst,size_t cap,bool first,const char* name,size_t len,
                  size_t bytes,MediaValidation::Kind kind,unsigned w,unsigned h,bool valid){
    if(!dst||!cap||MediaValidation::filenameKind(name,len)!=kind||kind==MediaValidation::Kind::Invalid)return 0;
    const int n=MEDIA_JSON_SNPRINTF(dst,cap,MEDIA_JSON_FMT("%s{\"name\":\"%.*s\",\"size\":%lu,\"type\":\"%s\",\"width\":%u,\"height\":%u,\"valid\":%s}"),
      first?"":",",int(len),name,static_cast<unsigned long>(bytes),
      kind==MediaValidation::Kind::Gif?"gif":"jpg",w,h,valid?"true":"false");
    return n>0&&size_t(n)<cap?size_t(n):0;
}
inline size_t tail(char* dst,size_t cap,bool truncated,size_t total,size_t used,
                   const char* current,size_t len,bool playing){
    if(!dst||!cap)return 0;
    if(len&&MediaValidation::filenameKind(current,len)==MediaValidation::Kind::Invalid){current="";len=0;}
    const size_t freeBytes=total>used?total-used:0;
    const int n=MEDIA_JSON_SNPRINTF(dst,cap,MEDIA_JSON_FMT("],%s\"totalBytes\":%lu,\"usedBytes\":%lu,\"freeBytes\":%lu,\"current\":\"%.*s\",\"playing\":%s}"),
        truncated?"\"truncated\":true,":"",static_cast<unsigned long>(total),static_cast<unsigned long>(used),
        static_cast<unsigned long>(freeBytes),int(len),current?current:"",playing?"true":"false");
    return n>0&&size_t(n)<cap?size_t(n):0;
}
} // namespace MediaListJson

#undef MEDIA_JSON_SNPRINTF
#undef MEDIA_JSON_FMT
