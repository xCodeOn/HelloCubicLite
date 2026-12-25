#pragma once
#include "Arduino.h"
#include <map>
class FakeSecureStorage {
public:
 std::map<std::string,std::string> values;
 bool fail=false,initialized=true;
 bool ready()const{return initialized;}
 unsigned commits=0;
 String get(const char* key,const char* fallback){
    auto it=values.find(key);return it==values.end()?String(fallback):String(it->second);
 }
 bool putOptionalAuth(bool enabled,const char* token){
    if(fail)return false;
    ++commits;
    if(enabled){values["auth_enabled"]="1";values["auth_secret"]=token;}
    else{values.erase("auth_enabled");values.erase("auth_secret");}
    return true;
 }
};
class ConfigManager {public:FakeSecureStorage secure;};
