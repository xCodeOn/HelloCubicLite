// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Four bounded widgets on a 4x4 lattice; the legacy layout is 2x2 equal tiles.
// No scripts, arbitrary pixel dimensions, dynamic widgets, or framebuffers.
enum class WidgetKind : uint8_t {
    Clock, Date, Weather, Timer, Countdown, Label, Forecast, World, Humidity, Empty,
    Wind, Pressure, UV, Sun, Rain, Metric, Event, Notification
};
struct WidgetRect {
    uint8_t x=0,y=0,w=2,h=2;
    bool valid()const {return x<4&&y<4&&w>=2&&w<=4&&h>=2&&h<=4&&uint8_t(x+w)<=4&&uint8_t(y+h)<=4;}
    bool overlaps(const WidgetRect& b)const {return x<b.x+b.w&&b.x<x+w&&y<b.y+b.h&&b.y<y+h;}
    uint8_t packed()const {return uint8_t(x|(y<<2)|((w-1)<<4)|((h-1)<<6));}
    static WidgetRect unpack(uint8_t v){return WidgetRect{uint8_t(v&3),uint8_t((v>>2)&3),uint8_t(((v>>4)&3)+1),uint8_t(((v>>6)&3)+1)};}
};
struct WidgetLayout {
    static constexpr size_t SlotCount=4;
    static constexpr size_t MaxTitleBytes=24;
    WidgetKind slots[SlotCount]={WidgetKind::Clock,WidgetKind::Weather,WidgetKind::Date,WidgetKind::Timer};
    char title[MaxTitleBytes+1]=u8"Мой экран";
    // One byte per rectangle: x/y and (width-1)/(height-1), two bits each.
    uint8_t geometry[SlotCount]={80,82,88,90};
    WidgetRect rect(size_t i)const{return i<SlotCount?WidgetRect::unpack(geometry[i]):WidgetRect{};}
    void resetRects(){geometry[0]=80;geometry[1]=82;geometry[2]=88;geometry[3]=90;}
    bool validRects()const {
        bool any=false;
        for(size_t i=0;i<SlotCount;++i){
            if(static_cast<uint8_t>(slots[i])>static_cast<uint8_t>(WidgetKind::Notification)||!rect(i).valid())return false;
            if(slots[i]==WidgetKind::Empty)continue;
            any=true;
            for(size_t j=0;j<i;++j)if(slots[j]!=WidgetKind::Empty&&rect(i).overlaps(rect(j)))return false;
        }return any;
    }
    bool setRects(const WidgetRect* values,size_t count){
        if(!values||count!=SlotCount)return false;
        uint8_t packed[SlotCount];
        for(size_t i=0;i<SlotCount;++i){if(!values[i].valid())return false;packed[i]=values[i].packed();if(slots[i]!=WidgetKind::Empty)for(size_t j=0;j<i;++j)if(slots[j]!=WidgetKind::Empty&&values[i].overlaps(values[j]))return false;}
        memcpy(geometry,packed,sizeof geometry);return true;
    }
    bool valid()const {const char* end=static_cast<const char*>(memchr(title,0,sizeof title));return end&&validTitle(title,size_t(end-title))&&validRects();}

    static const char* name(WidgetKind kind) {
        switch(kind){
        case WidgetKind::Clock:return "clock";
        case WidgetKind::Date:return "date";
        case WidgetKind::Weather:return "weather";
        case WidgetKind::Timer:return "timer";
        case WidgetKind::Countdown:return "countdown";
        case WidgetKind::Label:return "label";
        case WidgetKind::Forecast:return "forecast";
        case WidgetKind::World:return "world";
        case WidgetKind::Humidity:return "humidity";
        case WidgetKind::Empty:return "empty";
        case WidgetKind::Wind:return "wind";
        case WidgetKind::Pressure:return "pressure";
        case WidgetKind::UV:return "uv";
        case WidgetKind::Sun:return "sun";
        case WidgetKind::Rain:return "rain";
        case WidgetKind::Metric:return "metric";
        case WidgetKind::Event:return "event";
        case WidgetKind::Notification:return "notification";
        }
        return "empty";
    }
    static bool parseKind(const char* key,size_t n,WidgetKind& out){
        if(!key||!n||n>12)return false;
        for(uint8_t i=0;i<=static_cast<uint8_t>(WidgetKind::Notification);++i){
            const auto v=static_cast<WidgetKind>(i);
            const char* k=name(v);
            if(strlen(k)==n&&memcmp(k,key,n)==0){out=v;return true;}
        }
        return false;
    }
    static bool validTitle(const char* text,size_t n){
        if((!text&&n)||n>MaxTitleBytes)return false;
        for(size_t i=0;i<n;++i){
            const auto c=static_cast<uint8_t>(text[i]);
            if(c>=0x20&&c<=0x7e)continue;
            if((c!=0xd0&&c!=0xd1)||i+1>=n)return false;
            const auto v=static_cast<uint8_t>(text[++i]);
            if(!((c==0xd0&&(v==0x81||(v>=0x90&&v<=0xbf)))||
                 (c==0xd1&&(v==0x91||(v>=0x80&&v<=0x8f)))))return false;
        }
        return true;
    }
    bool setSlots(const char* const* names,const size_t* lens,size_t count) {
        if(!names||!lens||count!=SlotCount)return false;
        WidgetKind next[SlotCount];
        bool any=false;
        for(size_t i=0;i<SlotCount;++i){
            if(!parseKind(names[i],lens[i],next[i]))return false;
            any|=next[i]!=WidgetKind::Empty;
        }
        if(!any)return false;
        memcpy(slots,next,sizeof(slots));
        return true;
    }
    bool setTitle(const char* utf8,size_t bytes) {
        if(!validTitle(utf8,bytes))return false;
        // memmove permits self-assignment, clear unused bytes for deterministic comparisons.
        if(bytes)memmove(title,utf8,bytes);
        memset(title+bytes,0,sizeof(title)-bytes);
        return true;
    }
};
static_assert(sizeof(WidgetLayout)==33,"Fixed compact layout state, +4 bytes for geometry");
