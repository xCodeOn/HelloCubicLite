#include "app/OptionalAuth.h"
#include "app/OptionalAuthPolicy.h"
#include "config/ConfigManager.h"
#include <iostream>
#include <cstdlib>
ConfigManager configManager;
unsigned count=0;
void check(bool b,const char* label){if(!b){std::cerr<<"FAIL "<<label<<"\n";std::exit(1);}++count;std::cout<<"PASS "<<label<<"\n";}
int main(){
 ESP8266WebServer req;
 configManager.secure.values["api_token"]="OldRC1Ignored";
 OptionalAuth::begin();
 check(!OptionalAuth::enabled()&&OptionalAuth::permits(req),"default OFF with obsolete RC1 token");
 check(!OptionalAuth::configureFromRequest(req,true,String("")),"require user-set token on enable");
 check(!OptionalAuth::configureFromRequest(req,true,String("too-short")),"reject short token");
 check(!OptionalAuth::configureFromRequest(req,true,String("a secret with spaces")),"reject spaces");
 check(!OptionalAuth::configureFromRequest(req,true,String("long-secret\nnot-valid")),"reject newline");
 check(!OptionalAuth::configureFromRequest(req,true,String(std::string(65,'A'))),"reject >64 bytes");
 check(!OptionalAuthPolicy::validSecret("123456789012\0tail",17),"reject embedded NUL");
 check(OptionalAuth::configureFromRequest(req,true,"my-local-secret-A"),"valid enable");
 check(OptionalAuth::enabled()&&!OptionalAuth::permits(req),"enabled rejects absent header");
 req.authorization="Bearer my-local-secret-B";check(!OptionalAuth::permits(req),"wrong secret rejected");
 check(!OptionalAuth::configureFromRequest(req,true,"new-token-incorrect")&&OptionalAuth::enabled(),"wrong current token cannot change");
 check(!OptionalAuth::configureFromRequest(req,false,String())&&OptionalAuth::enabled(),"wrong current token cannot disable");
 req.authorization="Basic my-local-secret-A";check(!OptionalAuth::permits(req),"reject Basic");
 req.authorization="Bearer my-local-secret-A";check(OptionalAuth::permits(req),"valid bearer accepted");
 OptionalAuth::begin();check(OptionalAuth::enabled()&&OptionalAuth::permits(req),"reload persisted enabled+secret");
 check(OptionalAuth::configureFromRequest(req,true,"my-local-secret-C"),"change secret");
 check(!OptionalAuth::permits(req),"prior token revoked");
 req.authorization="Bearer my-local-secret-C";check(OptionalAuth::permits(req),"new token accepted");
 configManager.secure.fail=true;
 check(!OptionalAuth::configureFromRequest(req,true,"my-local-secret-D")&&OptionalAuth::permits(req),"failed commit leaves prior token active");
 check(!OptionalAuth::resetProtection()&&OptionalAuth::enabled(),"failed disable persist leaves enabled");
 configManager.secure.fail=false;
 check(OptionalAuth::configureFromRequest(req,false,String()),"correct current token can disable");
 check(OptionalAuth::configureFromRequest(req,true,"123456789012"),"minimum token length accepted");
 req.authorization="Bearer 123456789012";check(OptionalAuth::configureFromRequest(req,true,String(std::string(64,'A'))),"maximum token length accepted");
 check(OptionalAuth::resetProtection(),"physical recovery reset");
 check(!configManager.secure.values.count("auth_secret")&&!configManager.secure.values.count("auth_enabled"),"disabled clears persisted secret and flag");
 req.authorization="";check(OptionalAuth::permits(req),"disabled again permits no header");
 OptionalAuth::begin();check(!OptionalAuth::enabled(),"disabled survives reboot");
 configManager.secure.values["auth_enabled"]="1";configManager.secure.values["auth_secret"]="bad";
 OptionalAuth::begin();check(OptionalAuth::enabled()&&!OptionalAuth::permits(req),"corrupt enabled data fails closed");
 check(OptionalAuth::resetProtection()&&!OptionalAuth::enabled(),"explicit recovery resets corrupt secret");
 configManager.secure.initialized=false;OptionalAuth::begin();check(OptionalAuth::enabled()&&!OptionalAuth::permits(req),"unreadable NVS fails closed");
 std::cout<<count<<" PASS / 0 FAIL\n";
}
