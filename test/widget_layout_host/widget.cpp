// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/WidgetLayout.h"
#include <iostream>
#include <string>
static int passed=0,failed=0;
static void check(bool b,const char* msg){if(b)++passed;else{++failed;std::cerr<<"FAIL "<<msg<<"\n";}}
int main(){
    WidgetLayout w;
    check(w.slots[0]==WidgetKind::Clock&&w.slots[1]==WidgetKind::Weather&&w.slots[2]==WidgetKind::Date&&w.slots[3]==WidgetKind::Timer,"defaults row-major");
    check(std::string(w.title)==u8"Мой экран","Russian title default");
    for(unsigned i=0;i<18;++i){
        auto expected=static_cast<WidgetKind>(i),parsed=WidgetKind::Empty;
        const char* key=WidgetLayout::name(expected);
        check(WidgetLayout::parseKind(key,strlen(key),parsed)&&parsed==expected,"enum roundtrip");
    }
    check(static_cast<unsigned>(WidgetKind::Empty)==9&&static_cast<unsigned>(WidgetKind::Notification)==17,"existing indices stable, appended only");
    const char* ok[]={"timer","weather","empty","clock"};
    size_t sizes[]={5,7,5,5};
    check(w.setSlots(ok,sizes,4)&&w.slots[0]==WidgetKind::Timer&&w.slots[2]==WidgetKind::Empty,"reorder slots");
    const auto previous=w;
    const char* bad[]={"timer","NOPE","empty","clock"};
    size_t badLen[]={5,4,5,5};
    check(!w.setSlots(bad,badLen,4)&&memcmp(&w,&previous,sizeof w)==0,"invalid slot atomic");
    check(!w.setSlots(ok,sizes,3)&&memcmp(&w,&previous,sizeof w)==0,"count underflow");
    check(!w.setSlots(ok,sizes,5)&&memcmp(&w,&previous,sizeof w)==0,"count overflow");
    const char* empties[]={"empty","empty","empty","empty"};size_t emptyLens[]={5,5,5,5};
    check(!w.setSlots(empties,emptyLens,4)&&memcmp(&w,&previous,sizeof w)==0,"all empty rejected");
    const char* duplicates[]={"timer","timer","timer","timer"};size_t duplicateLens[]={5,5,5,5};
    check(w.setSlots(duplicates,duplicateLens,4),"duplicates allowed");
    auto title=[&](const std::string& value,bool expected){
        const std::string before=w.title;
        bool ok=w.setTitle(value.data(),value.size());
        check(ok==expected&&(ok?std::string(w.title)==value:std::string(w.title)==before),"bounded title");
    };
    title("",true);title(u8"Время + 1",true);title(u8"яяяяяяяяяяяя",true);title(u8"яяяяяяяяяяяяя",false);
    title(std::string(24,'A'),true);title(std::string(25,'A'),false);
    title("A\nB",false);title(std::string("A\0B",3),false);title(u8"Ёё",true);
    title("\xD0",false);title("\xD1\x00",false);title("\xC0\x80",false);
    title(u8"Часы\u202e",false);title(u8"Часы\U0001f600",false);
    check(w.setTitle(w.title,strlen(w.title)),"self assign");
    // All byte pairs independently check exact allowed UTF-8 Russian alphabet.
    unsigned valid=0;
    for(unsigned hi:{0xd0u,0xd1u})for(unsigned lo=0;lo<256;++lo){
        const char p[]={char(hi),char(lo)};
        const bool ok=WidgetLayout::validTitle(p,2);
        const bool expected=(hi==0xd0&&(lo==0x81||(lo>=0x90&&lo<=0xbf)))||
                            (hi==0xd1&&(lo==0x91||(lo>=0x80&&lo<=0x8f)));
        check(ok==expected,"UTF8 pair");valid+=ok;
    }
    check(valid==66,"all Russian letters supported");
    std::cout<<passed<<" PASS / "<<failed<<" FAIL\n";return failed?1:0;
}
