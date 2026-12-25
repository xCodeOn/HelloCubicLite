// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/ScreenLibrary.h"
#include <stdio.h>
#if defined(ARDUINO_ARCH_ESP8266)
#include <pgmspace.h>
#define SCREEN_FMT(s) PSTR(s)
#define SCREEN_SNPRINTF snprintf_P
#else
#define SCREEN_FMT(s) (s)
#define SCREEN_SNPRINTF snprintf
#endif
namespace ScreenListJson {
constexpr size_t RowCapacity=360;
inline bool quoteTitle(const WidgetLayout& layout,char (&escaped)[2*WidgetLayout::MaxTitleBytes+1]){
    if(!layout.valid())return false;size_t n=0;
    for(const char* p=layout.title;*p;++p){if(*p=='"'||*p=='\\')escaped[n++]='\\';escaped[n++]=*p;}
    escaped[n]=0;return true;
}
inline size_t row(char* dst,size_t cap,bool first,uint8_t slot,const WidgetLayout& layout){
    if(!dst||!cap||!ScreenLibrary::validSlot(slot))return 0;char title[2*WidgetLayout::MaxTitleBytes+1];if(!quoteTitle(layout,title))return 0;
    auto a=layout.rect(0),b=layout.rect(1),c=layout.rect(2),d=layout.rect(3);
    int n=SCREEN_SNPRINTF(dst,cap,SCREEN_FMT("%s{\"slot\":%u,\"name\":\"%s\",\"layoutTitle\":\"%s\",\"layoutSlots\":[\"%s\",\"%s\",\"%s\",\"%s\"],\"layoutRects\":[[%u,%u,%u,%u],[%u,%u,%u,%u],[%u,%u,%u,%u],[%u,%u,%u,%u]]}"),
        first?"":",",unsigned(slot),title,title,WidgetLayout::name(layout.slots[0]),WidgetLayout::name(layout.slots[1]),WidgetLayout::name(layout.slots[2]),WidgetLayout::name(layout.slots[3]),unsigned(a.x),unsigned(a.y),unsigned(a.w),unsigned(a.h),unsigned(b.x),unsigned(b.y),unsigned(b.w),unsigned(b.h),unsigned(c.x),unsigned(c.y),unsigned(c.w),unsigned(c.h),unsigned(d.x),unsigned(d.y),unsigned(d.w),unsigned(d.h));
    return n>0&&size_t(n)<cap?size_t(n):0;
}
inline size_t invalidRow(char* dst,size_t cap,bool first,uint8_t slot){if(!dst||!cap||!ScreenLibrary::validSlot(slot))return 0;int n=SCREEN_SNPRINTF(dst,cap,SCREEN_FMT("%s{\"slot\":%u,\"name\":\"Повреждённый экран\",\"invalid\":true}"),first?"":",",unsigned(slot));return n>0&&size_t(n)<cap?size_t(n):0;}
}
#undef SCREEN_FMT
#undef SCREEN_SNPRINTF
