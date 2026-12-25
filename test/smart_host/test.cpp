#include "app/SmartTools.h"
#include "app/SmartAutomation.h"
#include <iostream>
using namespace SmartAutomation;
using SmartTools::Mode;using SmartTools::Phase;using State=CountdownTimer::State;
int n=0;void check(bool v,const char* s){if(!v){std::cerr<<"FAIL "<<s<<"\n";std::exit(1);}++n;std::cout<<"PASS "<<s<<"\n";}
bool parseText(const char* body,Config& c){JsonDocument d;if(deserializeJson(d,body))return false;String error;return parse(d.as<JsonObjectConst>(),c,error);}
int main(){
 Config c;
 check(parseText(R"({"rules":[{"days":1,"minute":420,"theme":"world","brightness":75,"enabled":true}],"alarms":[{"days":1,"minute":420,"label":"Утро","enabled":true}]})",c),"valid rule and alarm");
 assign(c);tm t{};t.tm_year=126;t.tm_yday=12;t.tm_wday=1;t.tm_hour=7;t.tm_min=0;
 check(!tick(t,false).changed,"unsynced schedule does not fire");
 auto action=tick(t,true);check(action.changed&&action.theme==12&&action.brightness==75&&String(action.alertLabel)=="Утро","Monday triggers theme and alarm");
 check(!tick(t,true).changed&&!tick(t,true).alertLabel,"no duplicate triggers same local day");
 t.tm_wday=2;t.tm_yday=13;check(!tick(t,true).changed,"weekday mask excludes Tuesday");
 t.tm_wday=1;t.tm_yday=19;check(tick(t,true).changed,"next Monday fires");
 assign(c);t.tm_hour=9;check(tick(t,true).changed&&!tick(t,true).alertLabel,"boot catch-up applies last rule but does not replay old alarm");
 check(!tick(t,true).changed,"catch-up does not repeatedly override manual settings");
 Config invalid=c;
 check(!parseText(R"({"rules":[{"days":0,"minute":420,"theme":"world","brightness":75,"enabled":true}],"alarms":[]})",invalid)&&invalid.ruleCount==1,"invalid weekday mask no mutate");
 check(!parseText(R"({"rules":[{"days":1,"minute":1440,"theme":"world","brightness":75,"enabled":true}],"alarms":[]})",invalid),"minute upper bound");
 check(!parseText(R"({"rules":[{"days":1,"minute":420,"theme":"alien","brightness":75,"enabled":true}],"alarms":[]})",invalid),"unknown theme rejected");
 check(!parseText(R"({"rules":[{"days":1,"minute":420,"theme":"world","brightness":101,"enabled":true}],"alarms":[]})",invalid),"brightness upper bound");
 check(!parseText(R"({"rules":[],"alarms":[{"days":127,"minute":0,"label":"bad\u0000text","enabled":true}]})",invalid),"embedded NUL alarm label rejected");
 JsonDocument round;json(c,round.to<JsonObject>());Config loaded;String err;
 check(parse(round.as<JsonObjectConst>(),loaded,err)&&loaded.rules[0].theme==12&&String(loaded.alarms[0].label)=="Утро","automation round trip");
 check(SmartTools::start(Mode::Timer,100,2),"timer start");
 SmartTools::update(2100);auto s=SmartTools::snapshot(2100);
 check(s.state==State::Finished&&s.alertActive&&s.seconds==0,"timer expiry visible");
 SmartTools::update(32100);check(!SmartTools::snapshot(32100).alertActive,"alert expires deterministically");
 check(!SmartTools::start(Mode::Pomodoro,0,59,300)&&!SmartTools::start(Mode::Pomodoro,0,1500,3601),"Pomodoro duration bounds");
 check(SmartTools::start(Mode::Pomodoro,0xfffffff0u,60,60),"Pomodoro wrap start");
 SmartTools::update(0xfffffff0u+60000u);s=SmartTools::snapshot(0xfffffff0u+60000u);
 check(s.phase==Phase::Break&&s.state==State::Running&&s.seconds==60&&s.alertActive,"Pomodoro work transitions to break across millis wrap");
 SmartTools::update(0xfffffff0u+120000u);s=SmartTools::snapshot(0xfffffff0u+120000u);
 check(s.phase==Phase::Work&&s.seconds==60,"Pomodoro break returns to work");
 SmartTools::reset();check(SmartTools::snapshot(0).state==State::Idle,"Pomodoro reset");
 check(SmartTools::start(Mode::Stopwatch,0xfffffff0u),"stopwatch start");
 check(SmartTools::snapshot(0xfffffff0u+1234u).seconds==1,"stopwatch wrap elapsed");
 check(SmartTools::pause(0xfffffff0u+1234u)&&SmartTools::snapshot(100000u).seconds==1,"pause preserves elapsed");
 check(SmartTools::resume(100000u)&&SmartTools::snapshot(102000u).seconds==3,"resume preserves elapsed");
 SmartTools::update(100000u+24u*3600u*1000u);check(SmartTools::snapshot(100000u+24u*3600u*1000u).state==State::Finished,"stopwatch capped 24h");
 SmartTools::dismiss();check(!SmartTools::snapshot(100000u+24u*3600u*1000u).alertActive,"dismiss visual alert");
 SmartTools::selectTimer();check(SmartTools::snapshot(0).mode==Mode::Timer,"legacy timer mode restored");
 std::cout<<n<<" PASS\n";
}
