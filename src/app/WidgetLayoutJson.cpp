// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/WidgetLayoutJson.h"
namespace WidgetLayoutJson {
Result apply(JsonObjectConst o,WidgetLayout& layout){
    WidgetLayout next=layout;
    if(o.containsKey("layoutSlots")){
        auto slots=o["layoutSlots"].as<JsonArrayConst>();
        if(!o["layoutSlots"].is<JsonArrayConst>()||slots.size()!=WidgetLayout::SlotCount)return Result::slots;
        const char* names[WidgetLayout::SlotCount];size_t lens[WidgetLayout::SlotCount],pos=0;
        for(auto val:slots){if(!val.is<const char*>())return Result::slots;auto j=val.as<JsonString>();names[pos]=j.c_str();lens[pos++]=j.size();}
        if(!next.setSlots(names,lens,WidgetLayout::SlotCount))return Result::slots;
        // Old settings/import/profile files have no geometry; preserve their fixed 2x2 semantics.
        if(!o.containsKey("layoutRects"))next.resetRects();
    }
    if(o.containsKey("layoutTitle")){
        if(!o["layoutTitle"].is<const char*>())return Result::title;
        auto title=o["layoutTitle"].as<JsonString>();if(!next.setTitle(title.c_str(),title.size()))return Result::title;
    }
    if(o.containsKey("layoutRects")){
        if(!o["layoutRects"].is<JsonArrayConst>())return Result::rects;auto rs=o["layoutRects"].as<JsonArrayConst>();if(rs.size()!=WidgetLayout::SlotCount)return Result::rects;
        WidgetRect rects[WidgetLayout::SlotCount];size_t pos=0;
        for(auto v:rs){if(!v.is<JsonArrayConst>())return Result::rects;auto a=v.as<JsonArrayConst>();if(a.size()!=4)return Result::rects;
            uint8_t parts[4];for(size_t k=0;k<4;k++){if(!a[k].is<uint8_t>())return Result::rects;parts[k]=a[k].as<uint8_t>();}
            rects[pos++]={parts[0],parts[1],parts[2],parts[3]};}
        if(!next.setRects(rects,WidgetLayout::SlotCount))return Result::rects;
    }
    if(!next.valid())return Result::rects;layout=next;return Result::ok;
}
void write(const WidgetLayout& layout,JsonObject out){
    auto slots=out["layoutSlots"].to<JsonArray>();auto rects=out["layoutRects"].to<JsonArray>();
    for(size_t i=0;i<WidgetLayout::SlotCount;++i){slots.add(WidgetLayout::name(layout.slots[i]));auto a=rects.add<JsonArray>();auto r=layout.rect(i);a.add(r.x);a.add(r.y);a.add(r.w);a.add(r.h);}
    out["layoutTitle"]=layout.title;
}
}
