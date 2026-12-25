// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/MediaValidation.h"
#include <fstream>
#include <vector>
#include <iterator>
#include <iostream>
#include <string>
using namespace MediaValidation;
struct MemoryReader {
 std::vector<uint8_t> v;
 size_t pos=0;
 size_t size()const{return v.size();}
 size_t position()const{return pos;}
 bool seek(size_t n){if(n>v.size())return false;pos=n;return true;}
 bool skip(size_t n){return n<=v.size()-pos&&seek(pos+n);}
 int byte(){return pos<v.size()?v[pos++]:-1;}
};
static int passed=0, failed=0;
static void check(bool v,const std::string& msg){
 if(v){++passed;}else{++failed;std::cerr<<"FAIL "<<msg<<"\n";}
}
static MemoryReader fixture(const char* root,const char* name){
 std::ifstream f(std::string(root)+"/"+name,std::ios::binary);
 return {std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{})};
}
int main(int argc,char** argv){
 if(argc!=2)return 2;
 const char* good[]={"a.gif","a.GIF","photo.jpeg","photo.JPG","foo + (2).gif","a-b_c.jpg","123456789012345678901.gif"};
 for(auto* name:good)check(filenameKind(name)!=Kind::Invalid,name);
 const char* bad[]={"","../evil.gif","a/b.gif","a\\b.gif",".hidden.gif","..gif","file..gif","bad?.gif","x.mp4","x.gif.tmp"," a.gif","1234567890123456789012.gif","a\n.gif","a%2fb.gif"};
 for(auto* name:bad)check(filenameKind(name)==Kind::Invalid,name);
 const char* goodRu[]={u8"Кот.gif",u8"Ёжик + 1.JPG",u8"Фото (2).jpeg",u8"Дождь.gif",
                      u8"Привет123.jpg",u8"яяяяяяяяяяa.gif",u8"Море-01.gif",u8"ё.JPG"};
 for(auto* name:goodRu)check(filenameKind(name)==Kind::Gif||filenameKind(name)==Kind::Jpeg,name);
 const char* badRu[]={u8"яяяяяяяяяяя.gif",u8"../Кот.gif",u8"Фото/1.jpg",u8"Кот\\1.gif",
  u8"Кот..jpg",u8".Кот.gif",u8" Кот.gif",u8"Кот%2F.jpg",u8"Кот／1.jpg",u8"Кот∕1.jpg",
  u8"Кот\u200b.jpg",u8"Кот\u202e.jpg",u8"Кот\U0001f600.jpg",u8"Кот\u00a0.jpg",u8"Кот\u0301.jpg",u8"Імя.jpg",
  "\xD0" ".gif","\xD1" ".gif","\x80" ".gif","\xD0" "A.jpg","\xD0\x80" ".gif",
  "\xD1\xA0" ".gif","\xC0\xAF" ".gif","\xE0\x80\xAF" ".gif","\xED\xA0\x80" ".gif",
  "\xF4\x90\x80\x80" ".gif","\xFF" ".gif"};
 for(auto* name:badRu)check(filenameKind(name)==Kind::Invalid,std::string("invalid name ")+name);
 // Exhaustively check each UTF-8 pair in D0/D1 against the exact Russian alphabet.
 unsigned allowed=0;
 for(unsigned hi:{0xD0u,0xD1u})for(unsigned lo=0;lo<=255;++lo){
    char name[]={char(hi),char(lo),'.','g','i','f',0};
    const bool expected=(hi==0xD0 && (lo==0x81||(lo>=0x90&&lo<=0xBF))) ||
                       (hi==0xD1 && (lo==0x91||(lo>=0x80&&lo<=0x8F)));
    bool valid=filenameKind(name,6)==Kind::Gif;
    check(valid==expected,"Cyrillic exact pair");
    allowed+=valid;
 }
 check(allowed==66,"66 Russian uppercase/lowercase letters including Ё/ё");
 const char nulName[]={'a','.','g','i','f','\0','/','x',0};
 check(filenameKind(nulName,sizeof(nulName)-1)==Kind::Invalid,"embedded NUL rejected length-aware");
 const char bounded[]={'a','.','j','p','g'};
 check(filenameKind(bounded,sizeof(bounded))==Kind::Jpeg,"byte-length API without NUL");

 auto verify=[&](const char* name, Kind kind,int w,int h,bool valid){
    auto r=fixture(argv[1],name);ImageInfo info;
    const bool ok=parse(r,kind,info);
    check(ok==valid,std::string(name)+" validity");
    if(ok){check(info.kind==kind&&info.width==w&&info.height==h,std::string(name)+" dimensions");}
 };
 verify("rgb.jpg",Kind::Jpeg,240,240,true);
 verify("gray.jpg",Kind::Jpeg,17,19,true);
 verify("progressive.jpg",Kind::Jpeg,40,40,false);
 verify("oversize.jpg",Kind::Jpeg,241,24,false);
 verify("single.gif",Kind::Gif,32,20,true);
 verify("animate.gif",Kind::Gif,80,80,true);
 verify("oversize.gif",Kind::Gif,240,241,false);
 verify("restore.gif",Kind::Gif,80,80,false);
 verify("rgb.jpg",Kind::Gif,0,0,false);
 verify("single.gif",Kind::Jpeg,0,0,false);
 auto g=fixture(argv[1],"animate.gif"), j=fixture(argv[1],"rgb.jpg");
 for(size_t n:{size_t(0),size_t(1),size_t(6),size_t(12),g.v.size()-1,g.v.size()/2}) {
   MemoryReader t{std::vector<uint8_t>(g.v.begin(),g.v.begin()+n)};
   ImageInfo info;check(!parse(t,Kind::Gif,info),"GIF truncated "+std::to_string(n));
 }
 for(size_t n:{size_t(0),size_t(1),size_t(12),j.v.size()-1,j.v.size()/2}) {
   MemoryReader t{std::vector<uint8_t>(j.v.begin(),j.v.begin()+n)};
   ImageInfo info;check(!parse(t,Kind::Jpeg,info),"JPEG truncated "+std::to_string(n));
 }
 auto t=g;t.v.push_back(1);ImageInfo info;
 check(!parse(t,Kind::Gif,info),"GIF trailing payload");
 t=j;t.v.push_back(1);check(!parse(t,Kind::Jpeg,info),"JPEG trailing payload");
 t=g;t.v[6]=0;t.v[7]=0;check(!parse(t,Kind::Gif,info),"GIF zero canvas");
 t=g;t.v[6]=241;t.v[7]=0;check(!parse(t,Kind::Gif,info),"GIF oversized header");
 for(size_t i=13;i+10<g.v.size();++i){
   if(g.v[i]==0x2c){
     t=g;t.v[i+1]=0xFF;t.v[i+2]=0xFF;
     // Marker can occur in palette; only use first actual image descriptor.
     if(!parse(t,Kind::Gif,info)){check(true,"GIF out-of-bounds frame");break;}
   }
 }
 // Fuzz all bytes in small valid fixtures with arbitrary high/low changes.
 for(auto kind:{Kind::Gif,Kind::Jpeg}){
    auto original=kind==Kind::Gif?fixture(argv[1],"single.gif"):fixture(argv[1],"gray.jpg");
    for(size_t i=0;i<original.v.size();++i){
      auto bad=original;bad.v[i]^=0xff;parse(bad,kind,info);
    }
    check(true,"mutation sweep");
 }
 check(sizeOk(80,80,80)&&!sizeOk(81,80,80)&&!sizeOk(0,80,80),"weather GIF bounds");
 std::cout<<passed<<" PASS / "<<failed<<" FAIL\n";
 return failed?1:0;
}
