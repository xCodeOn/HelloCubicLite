#pragma once
#include <map>
#include <string>
struct FakeSecureStorage {
 std::map<std::string,std::string> values;
 bool failPut=false,failRemove=false;
 unsigned puts=0,removes=0;
 std::string get(const char*k,const char*d=""){auto i=values.find(k);return i==values.end()?d:i->second;}
 bool put(const char*k,const char*v){puts++;if(failPut)return false;values[k]=v;return true;}
 bool remove(const char*k){removes++;if(failRemove)return false;values.erase(k);return true;}
};
struct ConfigManager{FakeSecureStorage secure;};
extern ConfigManager configManager;
