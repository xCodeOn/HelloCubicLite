// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/MediaListJson.h"
#include <iostream>
#include <limits>
#include <string>
#include <fstream>
using namespace MediaListJson;
using MediaValidation::Kind;
static int p=0,f=0;
void check(bool good,const char* why){if(good)++p;else{++f;std::cerr<<"FAIL "<<why<<"\n";}}
int main(int argc,char** argv){
 if(argc!=2)return 2;
 char rowBuf[RowCapacity],tailBuf[TailCapacity];
 const std::string name=u8"Ёжик + 1.JPG";
 auto n=row(rowBuf,sizeof rowBuf,true,name.data(),name.size(),1234,Kind::Jpeg,240,240,true);
 check(n&&std::string(rowBuf,n)==u8"{\"name\":\"Ёжик + 1.JPG\",\"size\":1234,\"type\":\"jpg\",\"width\":240,\"height\":240,\"valid\":true}","exact first row JSON");
 n=row(rowBuf,sizeof rowBuf,false,"a.gif",5,0,Kind::Gif,0,0,false);
 check(n&&std::string(rowBuf,n)==",{\"name\":\"a.gif\",\"size\":0,\"type\":\"gif\",\"width\":0,\"height\":0,\"valid\":false}","exact next invalid row");
 check(!row(rowBuf,sizeof rowBuf,true,"bad\".gif",8,0,Kind::Gif,1,1,true),"JSON quote rejected");
 check(!row(rowBuf,8,true,"a.gif",5,0,Kind::Gif,1,1,true),"small row fails cleanly");
 n=tail(tailBuf,sizeof tailBuf,false,2000,1100,name.data(),name.size(),true);
 check(n&&std::string(tailBuf,n)==u8"],\"totalBytes\":2000,\"usedBytes\":1100,\"freeBytes\":900,\"current\":\"Ёжик + 1.JPG\",\"playing\":true}","exact tail active");
 n=tail(tailBuf,sizeof tailBuf,true,10,20,"",0,false);
 check(n&&std::string(tailBuf,n)=="],\"truncated\":true,\"totalBytes\":10,\"usedBytes\":20,\"freeBytes\":0,\"current\":\"\",\"playing\":false}","truncation/free bytes saturate");
 check(!tail(tailBuf,3,false,0,0,"",0,false),"small tail rejected");
 const auto max=std::numeric_limits<size_t>::max();
 check(tail(tailBuf,sizeof tailBuf,true,max,max/2,name.data(),name.size(),true)>0,"worst tail");
 std::ofstream out(argv[1]);out<<"{\"files\":[";
 for(unsigned i=0;i<64;i++){
    const std::string nm=u8"Я"+std::to_string(i)+" + (x).gif";
    n=row(rowBuf,sizeof rowBuf,i==0,nm.data(),nm.size(),max,Kind::Gif,240,240,true);
    check(n>0,"row fits bounded stack");out.write(rowBuf,n);
 }
 n=tail(tailBuf,sizeof tailBuf,true,2072576,100000,name.data(),name.size(),true);
 check(n>0,"tail fit");out.write(tailBuf,n);
 std::cout<<p<<" PASS / "<<f<<" FAIL (bounded row formatter)\n";return f?1:0;
}
