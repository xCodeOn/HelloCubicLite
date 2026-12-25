#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
class Arduino_GFX {
public:
 static constexpr int W=240,H=240;
 std::array<uint16_t,W*H> image{};uint64_t writes=0,clipped=0,fullClears=0;
 void startWrite(){}void endWrite(){}
 void p(int x,int y,uint16_t c){if(x<0||x>=W||y<0||y>=H){clipped++;return;}image[y*W+x]=c;writes++;}
 void fillScreen(uint16_t c){++fullClears;image.fill(c);writes+=W*H;}
 void fillRect(int x,int y,int w,int h,uint16_t c){for(int j=0;j<h;++j)for(int i=0;i<w;++i)p(x+i,y+j,c);}
 void drawFastHLine(int x,int y,int w,uint16_t c){fillRect(x,y,w,1,c);}void writeFastHLine(int x,int y,int w,uint16_t c){drawFastHLine(x,y,w,c);}
 void drawFastVLine(int x,int y,int h,uint16_t c){fillRect(x,y,1,h,c);}
#ifdef XCODEON_REFERENCE_GFX
 void writePixel(int16_t x,int16_t y,uint16_t c){p(x,y,c);}
 void writeFastVLine(int16_t x,int16_t y,int16_t h,uint16_t c){fillRect(x,y,1,h,c);}
 void writeFillRect(int16_t x,int16_t y,int16_t w,int16_t h,uint16_t c){fillRect(x,y,w,h,c);}
 #include "GfxReference.inc"
#else
 void drawLine(int x1,int y1,int x2,int y2,uint16_t c){int dx=std::abs(x2-x1),dy=-std::abs(y2-y1),sx=x1<x2?1:-1,sy=y1<y2?1:-1,e=dx+dy;while(true){p(x1,y1,c);if(x1==x2&&y1==y2)break;int e2=e*2;if(e2>=dy){e+=dy;x1+=sx;}if(e2<=dx){e+=dx;y1+=sy;}}}
 bool rounded(int i,int j,int w,int h,int r){if(i>=r&&i<w-r)return true;if(j>=r&&j<h-r)return true;int cx=i<r?r-1:w-r,cy=j<r?r-1:h-r;return (i-cx)*(i-cx)+(j-cy)*(j-cy)<=r*r;}
 void fillRoundRect(int x,int y,int w,int h,int r,uint16_t c){if(w<=0||h<=0)return;r=std::min({r,w/2,h/2});for(int j=0;j<h;++j)for(int i=0;i<w;++i)if(rounded(i,j,w,h,r))p(x+i,y+j,c);}
 void drawRoundRect(int x,int y,int w,int h,int r,uint16_t c){if(w<=0||h<=0)return;r=std::min({r,w/2,h/2});for(int j=0;j<h;++j)for(int i=0;i<w;++i)if(rounded(i,j,w,h,r)&&(i==0||j==0||i==w-1||j==h-1||!rounded(i-1,j,w,h,r)||!rounded(i+1,j,w,h,r)||!rounded(i,j-1,w,h,r)||!rounded(i,j+1,w,h,r)))p(x+i,y+j,c);}
 void fillCircle(int x,int y,int r,uint16_t c){if(r<0)return;for(int j=-r;j<=r;++j)for(int i=-r;i<=r;++i)if(i*i+j*j<=r*r)p(x+i,y+j,c);}
 void drawCircle(int x,int y,int r,uint16_t c){if(r<0)return;for(int j=-r;j<=r;++j)for(int i=-r;i<=r;++i)if(i*i+j*j<=r*r&&i*i+j*j>(r-1)*(r-1))p(x+i,y+j,c);}
 void fillTriangle(int x0,int y0,int x1,int y1,int x2,int y2,uint16_t c){auto orient=[](int x,int y,int a,int b,int px,int py){return (a-x)*(py-y)-(b-y)*(px-x);};for(int y=std::min({y0,y1,y2});y<=std::max({y0,y1,y2});++y)for(int x=std::min({x0,x1,x2});x<=std::max({x0,x1,x2});++x){int a=orient(x0,y0,x1,y1,x,y),b=orient(x1,y1,x2,y2,x,y),d=orient(x2,y2,x0,y0,x,y);if((a>=0&&b>=0&&d>=0)||(a<=0&&b<=0&&d<=0))p(x,y,c);}}
#endif
 void save(const std::string& path){std::ofstream f(path,std::ios::binary);f<<"P6\n240 240\n255\n";for(auto c:image){char rgb[3]={(char)(((c>>11)&31)*255/31),(char)(((c>>5)&63)*255/63),(char)((c&31)*255/31)};f.write(rgb,3);}}
};
