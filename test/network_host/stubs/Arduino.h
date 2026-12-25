#pragma once
#include <string>
#include <cstdint>
#include <ctime>
#include <cstring>
#include <functional>
#define F(x) x
class String:public std::string {
public:using std::string::string;String()=default;String(const std::string& s):std::string(s){}
 bool isEmpty()const{return empty();}
 bool equals(const char* x)const{return *this==x;}
};
extern uint32_t testNow;
inline uint32_t millis(){return testNow;}
struct FakeESP{uint32_t heap=30000,block=20000;uint32_t getFreeHeap()const{return heap;}uint32_t getMaxFreeBlockSize()const{return block;}};
extern FakeESP ESP;
void configTime(int,int,const char*,const char*,const char*);
