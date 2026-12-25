// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/Settings.h"
#include "app/WidgetLayoutJson.h"
#include "app/AppearanceProfiles.h"
#include "app/SettingsBackup.h"
#include "web/ScreenListJson.h"
#include <cassert>
#include <iostream>
int n=0;
void check(bool v,const char* msg){if(!v){std::cerr<<"FAIL "<<msg<<"\n";std::exit(1);}++n;std::cout<<"PASS "<<msg<<"\n";}
WidgetLayoutJson::Result decode(const char* json,WidgetLayout& layout){JsonDocument d;assert(!deserializeJson(d,json));return WidgetLayoutJson::apply(d.as<JsonObjectConst>(),layout);}
int main(){using R=WidgetLayoutJson::Result;WidgetLayout layout;
 check(decode(R"({"layoutSlots":["clock","weather","empty","empty"],"layoutRects":[[0,0,4,2],[0,2,4,2],[0,0,2,2],[0,0,2,2]],"layoutTitle":"Мой экран"})",layout)==R::ok&&layout.rect(0).w==4,"valid wide composition and empty overlays");
 auto prev=layout;const char* invalid[]={R"({"layoutRects":[[0,0,4,4],[0,2,2,2],[0,0,2,2],[0,0,2,2]]})",R"({"layoutRects":[[0,0,1,2],[0,2,2,2],[0,0,2,2],[0,0,2,2]]})",R"({"layoutRects":[[3,0,2,2],[0,2,2,2],[0,0,2,2],[0,0,2,2]]})",R"({"layoutRects":[[-1,0,2,2],[0,2,2,2],[0,0,2,2],[0,0,2,2]]})",R"({"layoutRects":[[0,0,2.5,2],[0,2,2,2],[0,0,2,2],[0,0,2,2]]})",R"({"layoutRects":[[0,0,"2",2],[0,2,2,2],[0,0,2,2],[0,0,2,2]]})",R"({"layoutRects":[[0,0,2,2]]})",R"({"layoutRects":{}})",R"({"layoutRects":[[0,0,2],[0,2,2,2],[0,0,2,2],[0,0,2,2]]})",R"({"layoutRects":[[0,0,256,2],[0,2,2,2],[0,0,2,2],[0,0,2,2]]})"};
 for(auto raw:invalid)check(decode(raw,layout)!=R::ok&&memcmp(&prev,&layout,sizeof layout)==0,"bad rectangle/overlap rejected atomically");
 check(decode(R"({"layoutSlots":["empty","empty","empty","empty"],"layoutTitle":"new"})",layout)==R::slots&&memcmp(&prev,&layout,sizeof layout)==0,"empty layout rejected atomically");
 check(decode(R"({"layoutSlots":["clock","weather","date","timer"]})",layout)==R::ok&&layout.rect(0).w==2&&layout.rect(3).x==2,"legacy slots reset default rects");
 check(decode(R"({"layoutTitle":"Онлайн"})",layout)==R::ok&&layout.rect(0).w==2,"title-only update preserves geometry");
 check(decode(R"({"layoutSlots":["clock","empty","empty","empty"],"layoutRects":[[0,0,4,4],[0,0,2,2],[0,0,2,2],[0,0,2,2]],"layoutTitle":"A\"B\\C"})",layout)==R::ok,"quotes and slash in safe title");
 JsonDocument d;WidgetLayoutJson::write(layout,d.to<JsonObject>());WidgetLayout restored;check(WidgetLayoutJson::apply(d.as<JsonObjectConst>(),restored)==R::ok&&memcmp(&layout,&restored,sizeof layout)==0,"settings JSON layout roundtrip");
 char row[ScreenListJson::RowCapacity];size_t len=ScreenListJson::row(row,sizeof row,true,6,layout);JsonDocument list;check(len>0&&!deserializeJson(list,row,len)&&list["slot"].as<int>()==6&&strcmp(list["name"].as<const char*>(),layout.title)==0,"stream row valid JSON escapes title");WidgetLayout migrated;check(WidgetLayoutJson::apply(list.as<JsonObjectConst>(),migrated)==R::ok&&memcmp(&migrated,&layout,sizeof layout)==0,"stream row reproduces screen");
 char maxTitle[25];memset(maxTitle,'"',24);maxTitle[24]=0;layout.setTitle(maxTitle,24);len=ScreenListJson::row(row,sizeof row,true,1,layout);check(len>0&&len<sizeof row&&!deserializeJson(list,row,len)&&strcmp(list["name"].as<const char*>(),maxTitle)==0,"maximum escaped title fits row bound");check(ScreenListJson::row(row,10,true,1,layout)==0&&ScreenListJson::row(row,sizeof row,true,0,layout)==0,"short buffer or slot invalid fails");
 std::cout<<n<<" PASS / 0 FAIL\n";
}
