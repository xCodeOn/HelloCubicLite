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
};
inline bool isAlphaNumeric(char c){return std::isalnum((unsigned char)c)!=0;}
