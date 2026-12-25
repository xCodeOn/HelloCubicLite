#pragma once
#include "Arduino.h"
#include "LittleFS.h"
#include "tjpgd.h"
#include <algorithm>
extern unsigned jpegDecodes,jpegOverlap,jpegAllocationFaults;
using JCallback=bool(*)(int16_t,int16_t,uint16_t,uint16_t,uint16_t*);
struct FakeJpeg {
 JCallback draw=nullptr;int x=0,y=0;
 void setJpgScale(int){}
 void setSwapBytes(bool){}
 void setCallback(JCallback cb){draw=cb;}
 struct Context{File f;FakeJpeg* owner;};
 static size_t read(JDEC* jd,uint8_t* buf,size_t n){
  auto& c=*static_cast<Context*>(jd->device);
  n=std::min(n,c.f.available());
  if(buf)return c.f.read(buf,n);
  return c.f.seek(c.f.position()+n,SeekSet)?n:0;
 }
 static int emit(JDEC* jd,void* pixels,JRECT* r){
  auto* o=static_cast<Context*>(jd->device)->owner;
  return o->draw(o->x+r->left,o->y+r->top,r->right-r->left+1,r->bottom-r->top+1,static_cast<uint16_t*>(pixels));
 }
 JRESULT drawFsJpg(int xx,int yy,const String& path,FakeFS& fs){
  ++jpegDecodes;if(openHandles)++jpegOverlap;
  if(jpegAllocationFaults){--jpegAllocationFaults;return JDR_MEM1;}
  x=xx;y=yy;
  Context c{fs.open(path,"r"),this};
  if(!c.f)return JDR_INP;
  alignas(8) uint8_t pool[TJPGD_WORKSPACE_SIZE];
  JDEC jd{};const auto initial=jd_prepare(&jd,read,pool,sizeof(pool),&c);
  if(initial!=JDR_OK)return initial;
  jd.swap=0;return jd_decomp(&jd,emit,0);
 }
};
extern FakeJpeg TJpgDec;
