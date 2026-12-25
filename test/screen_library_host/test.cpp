// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/ScreenLibrary.h"
#include <LittleFS.h>
#include <iostream>
#include <vector>
using namespace ScreenLibrary;
int passed=0;
void check(bool v,const char* msg){if(!v){std::cerr<<"FAIL "<<msg<<"\n";std::exit(1);}++passed;}
int main(){WidgetLayout a,b;check(a.valid(),"legacy default valid");check(a.rect(0).x==0&&a.rect(1).x==2&&a.rect(2).y==2&&a.rect(3).w==2,"default 2x2 geometry");std::vector<WidgetRect> rects;
 for(int x=0;x<4;x++)for(int y=0;y<4;y++)for(int w=2;w<=4;w++)for(int h=2;h<=4;h++){WidgetRect r{uint8_t(x),uint8_t(y),uint8_t(w),uint8_t(h)};if(r.valid()){auto q=WidgetRect::unpack(r.packed());check(q.x==x&&q.y==y&&q.w==w&&q.h==h,"packed geometry roundtrip");rects.push_back(r);}}
 check(rects.size()==36,"36 legal rectangles");
 for(auto r:rects)for(auto q:rects){unsigned bitmap=0,other=0;for(int y=r.y;y<r.y+r.h;y++)for(int x=r.x;x<r.x+r.w;x++)bitmap|=1u<<(y*4+x);for(int y=q.y;y<q.y+q.h;y++)for(int x=q.x;x<q.x+q.w;x++)other|=1u<<(y*4+x);check(r.overlaps(q)==bool(bitmap&other),"overlap exact occupancy");WidgetLayout tmp;tmp.slots[2]=tmp.slots[3]=WidgetKind::Empty;WidgetRect rs[]={r,q,{0,0,2,2},{0,0,2,2}};auto before=tmp;const bool ok=tmp.setRects(rs,4);check(ok==!bool(bitmap&other),"overlap validation");if(ok)check(tmp.valid(),"accepted geometry valid");else check(memcmp(&tmp,&before,sizeof tmp)==0,"reject geometry atomic");}
 WidgetRect rs[]={{0,0,4,2},{0,2,2,2},{2,2,2,2},{0,0,2,2}};a.slots[3]=WidgetKind::Empty;check(a.setRects(rs,4)&&a.valid(),"hero wide + 2 small");check(a.setTitle(u8"Мой проект",strlen(u8"Мой проект")),"name");
 uint8_t bytes[encodedSize];check(encode(a,bytes,sizeof bytes)&&decode(bytes,sizeof bytes,b)&&memcmp(&a,&b,sizeof a)==0,"binary roundtrip");check(!decode(bytes,sizeof bytes-1,b),"truncated record");
 for(size_t i=0;i<sizeof bytes;i++){bytes[i]^=1;auto prev=b;check(!decode(bytes,sizeof bytes,b)&&memcmp(&b,&prev,sizeof b)==0,"CRC corruption rejects without mutation");bytes[i]^=1;}
 check(read(1,b)==Result::missing,"empty slot");for(uint8_t i=1;i<=count;i++){char title[20];snprintf(title,sizeof title,"Screen %u",i);a.setTitle(title,strlen(title));check(save(i,a)==Result::ok,"save independent slot");check(read(i,b)==Result::ok&&strcmp(b.title,title)==0&&memcmp(a.geometry,b.geometry,4)==0,"read saved screen exact");}
 check(LittleFS.files.size()==6&&!LittleFS.exists("/screen.tmp"),"six fixed slots, no temp");auto old=LittleFS.files["/screen1.dat"];a.setTitle("Changed",7);
 LittleFS.failRename=true;check(save(1,a)==Result::storage&&LittleFS.files["/screen1.dat"]==old&&!LittleFS.exists("/screen.tmp"),"rename failure old retained");LittleFS.failRename=false;
 LittleFS.shortWrite=true;check(save(1,a)==Result::storage&&LittleFS.files["/screen1.dat"]==old,"short write old retained");LittleFS.shortWrite=false;
 LittleFS.failOpen=true;check(save(1,a)==Result::storage&&LittleFS.files["/screen1.dat"]==old,"open failure old retained");LittleFS.failOpen=false;
 check(save(1,a)==Result::ok&&read(1,b)==Result::ok&&strcmp(b.title,"Changed")==0,"overwrite");
 LittleFS.files["/screen2.dat"]="invalid";auto prev=b;check(read(2,b)==Result::invalid&&memcmp(&b,&prev,sizeof b)==0,"invalid on disk no mutation");
 check(remove(2)==Result::ok&&remove(1)==Result::ok&&remove(1)==Result::missing&&LittleFS.exists("/screen6.dat"),"delete isolated slots");
 check(save(0,a)==Result::invalid&&save(7,a)==Result::invalid&&remove(7)==Result::invalid,"invalid slot");
 a.setTitle("",0);check(save(1,a)==Result::invalid,"saved screens must be named");std::cout<<passed<<" PASS / 0 FAIL, records "<<encodedSize<<" bytes, layout "<<sizeof(WidgetLayout)<<" bytes\n";
}
