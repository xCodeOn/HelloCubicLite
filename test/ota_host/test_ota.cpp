// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/OtaSession.h"
#include <vector>
#include <fstream>
#include <iostream>
#include <cstdio>
#include <algorithm>
using namespace SafeOta;
ConfigManager configManager;
unsigned passed=0,failed=0;
void expect(const char*l,bool ok){std::cout<<(ok?"PASS ":"FAIL ")<<l<<'\n';(ok?passed:failed)++;}
std::vector<uint8_t> read(const char*p){std::ifstream in(p,std::ios::binary);return {std::istreambuf_iterator<char>(in),{}};}
uint32_t checksum(const std::vector<uint8_t>&v){uint32_t c=0xffffffff;for(uint8_t b:v){c^=b;for(int i=0;i<8;i++)c=(c>>1)^((c&1)?0xedb88320u:0);}return c^0xffffffff;}
uint32_t ebcrc(const std::vector<uint8_t>&v){uint32_t c=0xffffffff;for(size_t n=0;n<v.size();n++){uint8_t b=n>=0x1010&&n<0x1018?0:v[n];for(unsigned bit=0x80;bit;bit>>=1){bool flip=((b&bit)!=0)!=((c&0x80000000u)!=0);c<<=1;if(flip)c^=0x04c11db7u;}}return c;}
void store(std::vector<uint8_t>&v,size_t p,uint32_t n){for(int i=0;i<4;i++)v[p+i]=uint8_t(n>>(8*i));}
std::vector<uint8_t> makeFirmware(){std::vector<uint8_t> v(0x6000);for(size_t i=0;i<v.size();i++)v[i]=uint8_t(i*123u+7u);for(size_t h: {size_t(0),size_t(0x1000)}){v[h]=0xe9;v[h+1]=2;v[h+2]=2;v[h+3]=0x40;}store(v,0x1010,v.size());store(v,0x1014,ebcrc(v));return v;}
std::vector<uint8_t> makeFS(){std::vector<uint8_t> v(FS_BYTES,0xff);memcpy(v.data()+8,"littlefs",8);store(v,24,8192);store(v,28,FS_BYTES/8192);return v;}
bool feed(Validator&v,const std::vector<uint8_t>&a,size_t chunk){for(size_t i=0;i<a.size();i+=chunk)if(!v.feed(a.data()+i,std::min(chunk,a.size()-i)))return false;return true;}
bool feed(Session&v,const std::vector<uint8_t>&a,size_t chunk){for(size_t i=0;i<a.size();i+=chunk)if(!v.feed(a.data()+i,std::min(chunk,a.size()-i)))return false;return true;}
bool check(const std::vector<uint8_t>&v,bool fs,size_t chunk=2048){Validator c;return c.begin(fs,v.size(),checksum(v))&&feed(c,v,chunk)&&c.complete();}
bool start(Session&s,const std::vector<uint8_t>&v,bool fs){char size[20],crc[9];std::snprintf(size,sizeof(size),"%zu",v.size());std::snprintf(crc,sizeof(crc),"%08x",checksum(v));return s.begin(fs,size,crc);}
int main(int argc,char**argv){
 size_t n;uint32_t c;expect("parse exact decimal",parseSize("2072576",n)&&n==FS_BYTES);expect("parse fails oversize/empty/sign/space",!parseSize("2072577",n)&&!parseSize("",n)&&!parseSize("+12",n)&&!parseSize(" 12",n));expect("strict CRC hex",parseCRC("abcDEF12",c)&&c==0xabcdef12&&!parseCRC("1234",c)&&!parseCRC("ZZZZZZZZ",c));
 auto f=makeFirmware(),fs=makeFS();expect("standard CRC32 known vector",checksum({'1','2','3','4','5','6','7','8','9'})==0xcbf43926);for(size_t chunk:{1u,31u,127u,512u,4093u})expect("firmware chunk boundary valid",check(f,false,chunk));expect("FS geometry and CRC valid",check(fs,true,1023));
 auto bad=f;bad[0]=0x1f;expect("gzip/wrong boot header rejected",!check(bad,false));bad=f;bad[0x1002]=0;expect("wrong app flash mode rejected",!check(bad,false));bad=f;bad[0x1010]^=1;expect("embedded length mismatch rejected",!check(bad,false));bad=f;bad.back()^=1;expect("forged client CRC cannot bypass eboot CRC",!check(bad,false));bad=f;bad.resize(bad.size()-1);expect("truncated embedded length rejected",!check(bad,false));bad=fs;bad[8]='x';expect("FS bad magic rejected",!check(bad,true));bad=fs;bad[24]^=1;expect("FS wrong block geometry rejected",!check(bad,true));
 Validator t;expect("missing byte incomplete",t.begin(false,f.size(),checksum(f))&&t.feed(f.data(),f.size()-1)&&!t.complete());expect("overrun poisons validator",!t.feed(f.data(),2)&&!t.complete());
 t.begin(false,f.size(),checksum(f)^1);expect("stale caller CRC rejects identical firmware",feed(t,f,100)&&!t.complete());
 Update=FakeUpdater{};Session s;expect("valid firmware holds final byte before completion",start(s,f,false)&&feed(s,f,1023)&&s.finishFile()&&Update.received==f.size()-1&&Update.commits==0);expect("valid complete firmware commits once",s.commit()&&Update.commits==1&&Update.received==f.size());
 Update=FakeUpdater{};s.clear();expect("valid complete but aborted never commits",start(s,f,false)&&feed(s,f,2048)&&s.finishFile()&&(s.abort(),Update.commits==0&&Update.aborts==1));
 Update=FakeUpdater{};s.clear();bad=f;bad.back()^=1;expect("invalid complete firmware never commits even with matching external CRC",start(s,bad,false)&&feed(s,bad,64)&&!s.finishFile()&&Update.commits==0&&Update.aborts==1);expect("empty finish never commits",!s.commit()&&Update.commits==0);
 Update=FakeUpdater{};s.clear();expect("multi-file start aborts first verified but uncommitted file",start(s,f,false)&&feed(s,f,333)&&s.finishFile()&&!start(s,f,false)&&Update.commits==0);
 Update=FakeUpdater{};LittleFS=FakeFS{};s.clear();configManager.secure=FakeSecureStorage{};configManager.secure.values["auth_enabled"]="1";configManager.secure.values["auth_secret"]="example-test-only";bad=fs;bad[8]='X';expect("malformed FS no bytes touched, mount restored",start(s,bad,true)&&!feed(s,bad,5)&&Update.received==0&&!s.dirtyFilesystem()&&LittleFS.mounted);
 expect("invalid FS header never writes pending flag",configManager.secure.puts==0&&configManager.secure.get("fs_update_pending").empty());
 Update=FakeUpdater{};LittleFS=FakeFS{};s.clear();configManager.secure.failPut=true;expect("EEPROM pending flag failure refuses all FS writes",start(s,fs,true)&&!s.feed(fs.data(),1000)&&Update.received==0&&!Update.unmarkedFsWrite&&!s.dirtyFilesystem()&&LittleFS.mounted);configManager.secure.failPut=false;

 Update=FakeUpdater{};LittleFS=FakeFS{};s.clear();expect("partial raw FS failure is flagged dirty (recovery required)",start(s,fs,true)&&s.feed(fs.data(),1000)&&(s.abort(),s.dirtyFilesystem()&&!LittleFS.mounted&&Update.commits==0));
 expect("first FS write follows durable marker, abort leaves it",!Update.unmarkedFsWrite&&configManager.secure.get("fs_update_pending")=="1");
 const unsigned writes= configManager.secure.puts;

 Update=FakeUpdater{};LittleFS=FakeFS{};s.clear();expect("valid raw FS holds final byte and exact commit",start(s,fs,true)&&feed(s,fs,4096)&&s.finishFile()&&Update.received==fs.size()-1&&s.commit()&&Update.received==fs.size());
 expect("retry uses persisted pending flag, successful mount clears it",!Update.unmarkedFsWrite&&configManager.secure.puts==writes&&LittleFS.mounted&&configManager.secure.get("fs_update_pending").empty());
 expect("optional auth and unrelated secrets untouched by FS state",configManager.secure.get("auth_enabled")=="1"&&configManager.secure.get("auth_secret")=="example-test-only");
 Update=FakeUpdater{};LittleFS=FakeFS{};s.clear();LittleFS.failMount=true;expect("FS mount failure leaves pending and reports failure",start(s,fs,true)&&feed(s,fs,4096)&&s.finishFile()&&!s.commit()&&s.dirtyFilesystem()&&configManager.secure.get("fs_update_pending")=="1");
 Update=FakeUpdater{};LittleFS=FakeFS{};s.clear();configManager.secure.failRemove=true;expect("pending clear commit failure leaves pending recovery",start(s,fs,true)&&feed(s,fs,4096)&&s.finishFile()&&!s.commit()&&s.dirtyFilesystem()&&configManager.secure.get("fs_update_pending")=="1");configManager.secure.failRemove=false;
 Update=FakeUpdater{};LittleFS=FakeFS{};s.clear();Update.failEnd=true;expect("SDK FS commit failure leaves pending",start(s,fs,true)&&feed(s,fs,4096)&&s.finishFile()&&!s.commit()&&configManager.secure.get("fs_update_pending")=="1");
 Update=FakeUpdater{};s.clear();expect("firmware OTA does not clear unrelated pending FS state",start(s,f,false)&&feed(s,f,4096)&&s.finishFile()&&s.commit()&&configManager.secure.get("fs_update_pending")=="1");

 Update=FakeUpdater{};s.clear();ESP.size=0x200000;expect("reject wrong real Flash",!start(s,f,false)&&!Update.active);ESP.size=0x400000;
 Update=FakeUpdater{};s.clear();Update.failBegin=true;expect("SDK begin failure cannot commit",!start(s,f,false)&&!s.commit()&&Update.commits==0);Update=FakeUpdater{};s.clear();Update.failWrite=true;expect("SDK write failure cannot commit",start(s,f,false)&&!feed(s,f,2048)&&!s.commit()&&Update.commits==0);
 for(int i=1;i<argc;i++){auto in=read(argv[i]);bool fsImage=in.size()==FS_BYTES;expect("actual reference image accepted",check(in,fsImage,1024));}
 std::cout<<passed<<" PASS / "<<failed<<" FAIL\n";return failed?1:0;
}
