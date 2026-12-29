#include "boot/BootFilesystem.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
using namespace BootFilesystem;
struct File{std::string bytes; size_t pos=0;bool valid=false;explicit operator bool()const{return valid;}size_t size()const{return bytes.size();}int read(){return pos<bytes.size()?static_cast<unsigned char>(bytes[pos++]):-1;}};
struct FS{std::map<std::string,std::string> files;unsigned begins=0,opens=0,failures=0;bool failReadOnce=false;bool exists(const char* p){return files.count(p)>0;}bool begin(){++begins;if(failures){--failures;return false;}return true;}File open(const char* p,const char*){++opens;if(failReadOnce){failReadOnce=false;return {};};if(!files.count(p))return {};return {files[p],0,true};}};
unsigned total=0;void check(bool v,const char* s){if(!v){std::cerr<<"FAIL "<<s<<'\n';exit(1);}++total;std::cout<<"PASS "<<s<<'\n';}
std::string read(const char* p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
 assert(argc==4);auto old18=read(argv[1]),old19=read(argv[2]),now=read(argv[3]); unsigned waits=0;auto wait=[&](){++waits;};
 for(unsigned mask=0;mask<16;mask++){FS f;f.files["/web/xcodeon.marker"]="xCodeOn web schema 2\n";
  const char* old[]={"/web/index.html","/web/css/style.css","/web/js/app.js","/certs.ar"};for(unsigned i=0;i<4;i++)if(mask&(1u<<i))f.files[old[i]]="legacy";
  auto snapshot=f.files;check(evaluate(true,false,f,wait)==State::Ready&&usable(State::Ready)&&f.files==snapshot&&f.begins==1,"valid marker boots without any combination of legacy web/cert files");}
 for(auto& text:{old18,old19,now}){FS f;f.files["/web/index.html"]=text;check(evaluate(true,false,f,wait)==State::KnownLegacy&&f.files.size()==1,"exact released legacy index recognized without marker writes");f.files["/web/index.html"][30]^=1;check(evaluate(true,false,f,wait)==State::UnknownSchema,"altered legacy index rejected");}
 FS a;a.files["/web/xcodeon.marker"]="xCodeOn web schema 2\n";a.files["/web/index.html"]=old18;
 check(evaluate(false,false,a,wait)==State::StorageUnavailable&&a.begins==0&&a.opens==0,"unreadable NVS never mounts FS");
 check(evaluate(true,true,a,wait)==State::InterruptedWrite&&a.begins==0&&a.opens==0,"pending OTA never mounts FS even if valid marker survives");
 a.failures=2;check(evaluate(true,false,a,wait)==State::Ready&&a.begins==3,"transient mount failure retries bounded until success");
 a.begins=0;a.failures=3;check(evaluate(true,false,a,wait)==State::MountFailed&&a.begins==3,"actual mount failure remains recovery");
 a.failReadOnce=true;check(evaluate(true,false,a,wait)==State::Ready,"transient marker read failure retries once");
 a.files["/web/xcodeon.marker"]="xCodeOn web schema 9\n";check(evaluate(true,false,a,wait)==State::UnknownSchema,"malformed marker never falls back to known old index");
 a.files.clear();check(evaluate(true,false,a,wait)==State::UnknownSchema,"unrecognized empty FS remains recovery");
 a.files["/web/xcodeon.marker"]="xCodeOn web schema 2\n";auto snapshot=a.files;
 for(int i=0;i<100;i++)check(evaluate(true,false,a,wait)==State::Ready&&a.files==snapshot,"100 modeled cold boots keep normal panel, no writes");
 std::cout<<total<<" PASS\n";
}
