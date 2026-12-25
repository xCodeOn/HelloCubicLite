#pragma once
#include <string>
#include <cctype>
#include <cstdint>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#define F(x) x
class String:public std::string {
public:
 using std::string::string;
 String()=default;
 String(const std::string& value):std::string(value){}
 explicit String(unsigned long n):std::string(std::to_string(n)){}
 void toUpperCase(){for(char& c:*this)c=std::toupper((unsigned char)c);}
 int indexOf(char c)const{auto p=find(c);return p==npos?-1:int(p);}
 bool isEmpty()const{return empty();}
 bool reserve(size_t n){std::string::reserve(n);return true;}
 char charAt(size_t n)const{return at(n);}
 size_t write(uint8_t c){push_back(char(c));return 1;}
 size_t write(const uint8_t* p,size_t n){append(reinterpret_cast<const char*>(p),n);return n;}
};
inline bool isAlphaNumeric(char c){return std::isalnum((unsigned char)c)!=0;}
struct FakeESP {uint32_t heap=30000,block=20000;uint32_t getFreeHeap()const{return heap;}uint32_t getMaxFreeBlockSize()const{return block;}};
extern FakeESP ESP;
