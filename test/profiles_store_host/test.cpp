#include "app/AppearanceProfiles.h"
#include <LittleFS.h>
#include <iostream>
using namespace AppearanceProfiles;
int n=0;
void check(bool v,const char* s){if(!v){std::cerr<<"FAIL "<<s<<"\n";std::exit(1);}++n;std::cout<<"PASS "<<s<<"\n";}
int main(){
 Settings a,b;String name,error;a.theme="dynamic";a.palette="navy";a.weatherKey="never-save-this";
 check(read(1,b,name,error)==Result::missing,"empty slot");
 check(save(1,"Тема",a)==Result::ok,"save valid slot");
 check(LittleFS.exists("/look1.json")&&!LittleFS.exists("/look.tmp")&&LittleFS.files["/look1.json"].find("never-save-this")==std::string::npos,"atomic publish excludes secret");
 check(read(1,b,name,error)==Result::ok&&b.theme=="dynamic"&&b.palette=="navy"&&name=="Тема","read full saved profile");
 check(save(4,"Night",a)==Result::ok&&LittleFS.exists("/look4.json"),"independent fourth slot");
 auto prior=LittleFS.files["/look1.json"];a.theme="clock3";
 LittleFS.failRename=true;
 check(save(1,"new",a)==Result::storage&&LittleFS.files["/look1.json"]==prior&&!LittleFS.exists("/look.tmp"),"rename failure retains old slot");
 LittleFS.failRename=false;LittleFS.shortWrite=true;
 check(save(1,"new",a)==Result::storage&&LittleFS.files["/look1.json"]==prior,"short write retains old slot");
 LittleFS.shortWrite=false;LittleFS.failOpen=true;
 check(save(1,"new",a)==Result::storage&&LittleFS.files["/look1.json"]==prior,"open failure retains old slot");
 LittleFS.failOpen=false;
 check(save(1,"new",a)==Result::ok&&read(1,b,name,error)==Result::ok&&b.theme=="clock3"&&name=="new","successful overwrite");
 LittleFS.files["/look2.json"]="invalid";
 check(read(2,b,name,error)==Result::invalid&&b.theme=="clock3","invalid JSON no mutation");
 LittleFS.files["/look2.json"].assign(maxBytes+1,'x');
 check(read(2,b,name,error)==Result::invalid,"oversize file rejected");
 check(remove(2)==Result::ok&&remove(1)==Result::ok&&remove(1)==Result::missing&&LittleFS.exists("/look4.json"),"delete isolated slot");
 check(save(0,"no",a)==Result::invalid&&remove(5)==Result::invalid,"invalid slot no I/O");
 std::cout<<n<<" PASS\n";
}
