#pragma once
#include <string>
#include <cctype>
#include <cstdint>
#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#define PROGMEM
#define memcpy_P memcpy
inline uint32_t fakeMillis=0;
inline uint32_t millis(){return fakeMillis;}
inline void delay(unsigned n){fakeMillis+=n;}
inline void yield(){}
class String : public std::string {
public:
 using std::string::string;
 String()=default;
 String(const std::string& value):std::string(value){}
 explicit String(uint32_t n):std::string(std::to_string(n)){}
 String(float n,unsigned digits){char b[40];snprintf(b,sizeof b,"%.*f",int(digits),double(n));assign(b);}
 bool reserve(size_t n){std::string::reserve(n);return true;}
 void toUpperCase(){for(char& c:*this)c=std::toupper((unsigned char)c);}
 int indexOf(char c)const{auto p=find(c);return p==npos?-1:int(p);}
 bool isEmpty()const{return empty();}
 bool startsWith(const char* x)const{return rfind(x,0)==0;}
 String substring(unsigned p)const{return substr(p);}
};
inline bool isAlphaNumeric(char c){return std::isalnum((unsigned char)c)!=0;}
