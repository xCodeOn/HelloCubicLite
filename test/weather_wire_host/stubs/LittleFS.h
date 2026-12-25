#pragma once
#include <map>
#include <string>
#include <cstdint>
#include <cstring>
#include <algorithm>
class File {
public:
 std::string* data=nullptr;size_t pos=0;
 explicit operator bool()const{return data;}
 size_t size()const{return data?data->size():0;}
 int available()const{return size()>pos?int(size()-pos):0;}
 size_t read(uint8_t* dst,size_t n){n=std::min(n,size()-pos);memcpy(dst,data->data()+pos,n);pos+=n;return n;}
 size_t write(const uint8_t* src,size_t n){if(!data)return 0;data->append(reinterpret_cast<const char*>(src),n);return n;}
 void close(){data=nullptr;}
};
struct FakeFS {
 std::map<std::string,std::string> files;
 File open(const char* p,const char* mode){if(*mode=='w'){files[p].clear();return {&files[p],0};}return files.count(p)?File{&files[p],0}:File{};}
 bool remove(const char* p){return files.erase(p);}
 bool rename(const char* a,const char* b){if(!files.count(a))return false;files[b]=files[a];files.erase(a);return true;}
};inline FakeFS LittleFS;
