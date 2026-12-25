#pragma once
#include <map>
#include <string>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <algorithm>
struct FakeFS;
class File {
 public:
 std::string* data=nullptr; size_t pos=0; bool* shortWrite=nullptr;
 explicit operator bool() const{return data!=nullptr;}
 size_t size()const{return data?data->size():0;}
 int read(){return data&&pos<data->size()?uint8_t((*data)[pos++]):-1;}
 size_t read(uint8_t* out,size_t n){return readBytes(reinterpret_cast<char*>(out),n);}
 size_t readBytes(char* out,size_t n){if(!data)return 0;n=std::min(n,data->size()-pos);memcpy(out,data->data()+pos,n);pos+=n;return n;}
 size_t write(const uint8_t* bytes,size_t n){if(!data||*shortWrite)return 0;data->append(reinterpret_cast<const char*>(bytes),n);return n;}
 size_t write(uint8_t b){return write(&b,1);}
 void close(){data=nullptr;}
};
struct FakeFS {
 std::map<std::string,std::string> files;
 bool failOpen=false, failRename=false, shortWrite=false, failRemove=false;
 bool exists(const char* p){return files.count(p);}
 File open(const char* p,const char* mode){if(failOpen)return {};if(*mode=='w'){files[p].clear();return {&files[p],0,&shortWrite};}if(!exists(p))return {};return {&files[p],0,&shortWrite};}
 bool remove(const char* p){return !failRemove&&files.erase(p)>0;}
 bool rename(const char* old,const char* dest){if(failRename||!exists(old))return false;files[dest]=files[old];files.erase(old);return true;}
};
inline FakeFS LittleFS;
