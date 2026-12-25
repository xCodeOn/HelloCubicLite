#pragma once
#include "Arduino.h"
#include <cstdio>
#include <memory>
#include <filesystem>
#include <vector>
#include <algorithm>
enum {SeekSet=SEEK_SET};
extern unsigned openHandles,fileOpens,dirScans,dirEntries,peakOpenHandles;
class File{
    struct State{
        FILE* ptr;size_t len;
        explicit State(FILE* f):ptr(f),len(0){++openHandles;peakOpenHandles=std::max(peakOpenHandles,openHandles);fseek(f,0,SEEK_END);len=ftell(f);rewind(f);}
        ~State(){fclose(ptr);--openHandles;}
    };
    std::shared_ptr<State> f;
public:
    File()=default;
    explicit File(const std::filesystem::path& path){++fileOpens;FILE* raw=fopen(path.c_str(),"rb");if(raw)f=std::make_shared<State>(raw);}
    explicit operator bool()const{return bool(f);}
    size_t size()const{return f?f->len:0;}
    size_t read(uint8_t* d,size_t n){return f?fread(d,1,n,f->ptr):0;}
    bool seek(uint32_t n,int mode){return f&&fseek(f->ptr,n,mode)==0;}
    void close(){f.reset();}
    bool isFile()const{return bool(f);}
    size_t position()const{return f?size_t(ftell(f->ptr)):0;}
    size_t available()const{return size()-position();}
};
class Dir{
    std::vector<std::filesystem::directory_entry> entries;
    size_t idx=0;
public:
    explicit Dir(const std::filesystem::path& p){++dirScans;if(std::filesystem::is_directory(p))for(auto& it:std::filesystem::directory_iterator(p))entries.push_back(it);}
    bool next(){if(idx>=entries.size())return false;++idx;++dirEntries;return true;}
    bool isDirectory()const{return entries[idx-1].is_directory();}
    String fileName()const{return entries[idx-1].path().filename().string();}
    size_t fileSize()const{return entries[idx-1].file_size();}
};
struct FakeFS {
    std::filesystem::path root;
    std::filesystem::path local(const String& name)const{return root/std::string(name).substr(name.empty()||name[0]!='/'?0:1);}
    File open(const String& p,const char*){return File(local(p));}
    bool exists(const String& p){return std::filesystem::exists(local(p));}
    bool mkdir(const String& p){return std::filesystem::create_directories(local(p));}
    bool remove(const String& p){return std::filesystem::remove(local(p));}
    bool rename(const String& a,const String& b){std::error_code e;std::filesystem::rename(local(a),local(b),e);return !e;}
    Dir openDir(const String& p){return Dir(local(p));}
};
extern FakeFS LittleFS;
