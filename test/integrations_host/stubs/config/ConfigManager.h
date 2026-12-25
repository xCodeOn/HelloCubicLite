#pragma once
#include <Arduino.h>
#include <map>
struct FakeSecure {std::map<std::string,String> data;bool fail=false;String get(const char* key,const char* fallback){return data.count(key)?data[key]:String(fallback);}bool put(const char* key,const char* value){if(fail)return false;data[key]=String(value);return true;}};
class ConfigManager {public:FakeSecure secure;};
