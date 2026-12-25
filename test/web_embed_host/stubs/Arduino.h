#pragma once
#include <string>
#include <cstdint>
#include <cstddef>
#define PROGMEM
#define PSTR(x) (x)
#define F(x) (x)
inline uint32_t fakeMillis=0;
inline uint32_t millis(){return fakeMillis;}
class String:public std::string {
public:
 using std::string::string;
 String()=default; String(const std::string& s):std::string(s){}
 bool isEmpty()const{return empty();}
 bool equals(const char* x)const{return *this==x;}
 bool startsWith(const char* x)const{return rfind(x,0)==0;}
 int indexOf(const char* x)const{auto p=find(x);return p==npos?-1:int(p);}
 int indexOf(char x)const{auto p=find(x);return p==npos?-1:int(p);}
};
