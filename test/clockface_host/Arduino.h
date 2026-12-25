#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#define PROGMEM
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#define memcpy_P memcpy
class String : public std::string {
 public:
 using std::string::string;
 String()=default;
 String(const std::string& s):std::string(s){}
 bool isEmpty()const{return empty();}
};
struct ESPClass { unsigned getChipId() const{return 0xA1B2C3;} }; inline const ESPClass ESP;

inline uint32_t hostMillis=0;inline uint32_t millis(){return hostMillis;}
