#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
class String:public std::string{
public:
    using std::string::string;using std::string::operator=;
    String()=default;
    String(const std::string& s):std::string(s){}
    String(std::string&& s):std::string(std::move(s)){}
    bool isEmpty()const{return empty();}
    int lastIndexOf(char c)const{auto p=rfind(c);return p==npos?-1:int(p);}
    String substring(unsigned start)const{return start<size()?substr(start):String();}
};
extern uint32_t fakeMillis;
extern unsigned yields;
inline uint32_t millis(){return fakeMillis;}
inline void yield(){++yields;}

extern size_t fakeHeap,fakeLargest;
struct FakeESP { size_t getFreeHeap()const{return fakeHeap;} size_t getMaxFreeBlockSize()const{return fakeLargest;} };
extern FakeESP ESP;
