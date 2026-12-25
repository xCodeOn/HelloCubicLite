#pragma once
#include <array>
#include <stdint.h>
#include <cassert>
class Arduino_GFX{ public: virtual void fillRect(int,int,int,int,uint16_t)=0; };
class Arduino_TFT : public Arduino_GFX {
 int x0=0,y0=0,w0=0,h0=0;unsigned offset=0;
 bool transaction=false;
 public:
 std::array<uint16_t,240*240> pixels{};
 unsigned writes=0, windows=0, clears=0;
 unsigned writeCostMs=0;
 int width()const{return 240;}
 int height()const{return 240;}
 void fillRect(int x,int y,int w,int h,uint16_t c){
  assert(x>=0&&y>=0&&x+w<=width()&&y+h<=height()&&w>0&&h>0);
  for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i)pixels[j*240+i]=c;
  ++clears;
 }
 void startWrite(){assert(!transaction);transaction=true;}
 void endWrite(){assert(transaction);transaction=false;}
 void writeAddrWindow(int x,int y,int w,int h){assert(transaction&&x>=0&&y>=0&&x+w<=240&&y+h<=240);x0=x;y0=y;w0=w;h0=h;offset=0;++windows;}
 void writePixels(uint16_t* p,uint32_t n){
  assert(transaction&&offset+n<=unsigned(w0*h0));
  for(unsigned i=0;i<n;++i)pixels[(y0+(offset+i)/w0)*240+x0+(offset+i)%w0]=p[i];
  offset+=n;++writes;extern uint32_t fakeMillis;fakeMillis+=writeCostMs;
 }
};
extern Arduino_TFT tft;
class DisplayManager { public: static Arduino_GFX* getGfx(){return &tft;} };
