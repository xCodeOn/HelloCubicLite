#include "app/SmartAutomation.h"
#include <LittleFS.h>
#include <iostream>
using namespace SmartAutomation;
int total=0;void check(bool v,const char* s){if(!v){std::cerr<<"FAIL "<<s<<"\n";std::exit(1);}++total;std::cout<<"PASS "<<s<<"\n";}
int main(){
 Config c;c.ruleCount=1;c.rules[0].theme=12;c.rules[0].brightness=75;c.rules[0].minute=420;c.rules[0].days=127;
 check(!load(),"missing automation file keeps safe defaults");
 check(save(c)&&LittleFS.exists("/automation.json")&&!LittleFS.exists("/automation.tmp"),"atomic save");
 check(load()&&config().ruleCount==1&&config().rules[0].theme==12,"real file parser restores config");
 auto before=LittleFS.files["/automation.json"];c.rules[0].brightness=30;
 LittleFS.failRename=true;check(!save(c)&&LittleFS.files["/automation.json"]==before,"rename fault retains prior config");LittleFS.failRename=false;
 LittleFS.shortWrite=true;check(!save(c)&&LittleFS.files["/automation.json"]==before,"short write keeps old config");LittleFS.shortWrite=false;
 LittleFS.failOpen=true;check(!save(c)&&LittleFS.files["/automation.json"]==before,"open failure keeps existing config");LittleFS.failOpen=false;
 LittleFS.files["/automation.json"]="broken";check(!load()&&config().rules[0].brightness==75,"corrupt file no state mutation");
 check(save(c)&&load()&&config().rules[0].brightness==30,"retry successful");
 std::cout<<total<<" PASS\n";
}
