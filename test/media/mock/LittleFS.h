#pragma once
#include <cstdio>
#include <memory>
#include <cstdint>
#include <string>
// ESP8266 compatible subset for exercising the real GIF playback source.
enum { SeekSet=SEEK_SET };
class File {
 std::shared_ptr<FILE> f;
 size_t len=0;
 public:
 File()=default;
 explicit File(const char* path){FILE* raw=fopen(path,"rb");if(raw){f.reset(raw,[](FILE* p){fclose(p);});fseek(raw,0,SEEK_END);len=ftell(raw);rewind(raw);}}
 explicit operator bool()const{return bool(f);}
 size_t size()const{return len;}
 size_t read(uint8_t* d,size_t n){return f?fread(d,1,n,f.get()):0;}
 bool seek(uint32_t n,int mode){return f&&fseek(f.get(),n,mode)==0;}
 void close(){f.reset();}
};
struct FakeFS {
 File open(const String& n,const char*){return File(n.c_str());}
};
extern FakeFS LittleFS;
