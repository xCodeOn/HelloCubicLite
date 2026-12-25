#pragma once
#include <string>
#include <cctype>
#include <cstdint>
#include <algorithm>
#include <cstdlib>
class String : public std::string {
 public:
 using std::string::string;
 String()=default;
 String(const std::string& value):std::string(value){}
 void toUpperCase(){for(char& c:*this)c=std::toupper((unsigned char)c);}
 int indexOf(char c)const{auto p=find(c);return p==npos?-1:int(p);}
 bool isEmpty()const{return empty();}
 size_t write(uint8_t c){push_back(static_cast<char>(c));return 1;}
 size_t write(const uint8_t* data,size_t n){append(reinterpret_cast<const char*>(data),n);return n;}
};
inline bool isAlphaNumeric(char c){return std::isalnum((unsigned char)c)!=0;}
using __FlashStringHelper=char;
#define F(s) s
#define PSTR(s) s
struct FakeESP {unsigned heap=30000,block=16000,stack=2800;unsigned resets=0;
 unsigned getFreeHeap()const{return heap;} unsigned getMaxFreeBlockSize()const{return block;} unsigned getFreeContStack()const{return stack;} void resetFreeContStack(){++resets;} };
inline FakeESP ESP;
inline uint32_t millis(){return 12345;}
inline void yield(){}
