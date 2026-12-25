// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/ClockFace.h"
#include "app/Timer.h"
#include "app/SmartTools.h"
#include "app/Integrations.h"
#include "display/ClockGlyphs.h"
#include "display/DisplayManager.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>

namespace {
using namespace clockglyph;
constexpr uint16_t rgb(unsigned r,unsigned g,unsigned b) { return ((r&248u)<<8)|((g&252u)<<3)|(b>>3); }
// Keep the card fill fixed for the 80x80 transparent custom GIF overlay. Presets
// change the surrounding screen/surfaces without ever reducing text contrast.
constexpr uint16_t GRAPHITE_BG=rgb(9,12,17), CARD=rgb(21,27,36), WHITE=rgb(237,242,250), AMBER=rgb(255,195,103), GREEN=rgb(107,220,176), ERROR=rgb(245,143,145);
uint16_t BG=GRAPHITE_BG, BORDER=rgb(36,45,57), MUTED=rgb(146,165,190), FAINT=rgb(88,108,136);
enum class CardStyle : uint8_t { Rounded, Square, Outline };
CardStyle activeCardStyle=CardStyle::Rounded;
bool filledWeather=false;
uint16_t cardAccent=rgb(115,166,255);
void applyStyle(const Settings& s);
void resetStyle();
constexpr double kPi=3.14159265358979323846;

struct RenderState { bool valid=false, synced=false; uint32_t settingsHash=0, weatherGeneration=0,timerGeneration=0,timerRemaining=UINT32_MAX,integrationGeneration=0; struct tm previous{}; } previous;
bool glintVisible=false,extraVisible=false;int glintX=0,glintY=0,extraX=0,extraY=0,progressX=20,animSecond=-1;uint32_t glintLast=0,animEpoch=0;
bool flipAnimating=false;uint32_t flipStarted=0;char flipOldHour[3]="--",flipOldMinute[3]="--",flipNewHour[3]="--",flipNewMinute[3]="--";
uint16_t color(const String& text, uint16_t fallback=WHITE) {
    const char* p=text.c_str(); if (!p || p[0]!='#' || strlen(p)!=7) return fallback;
    unsigned value=0; for(int i=1;i<7;++i){ char c=p[i]; unsigned d=(c>='0'&&c<='9')?c-'0':(c>='a'&&c<='f')?10+c-'a':(c>='A'&&c<='F')?10+c-'A':16; if(d>15)return fallback; value=(value<<4)|d; }
    return rgb((value>>16)&255,(value>>8)&255,value&255);
}
void resetStyle(){BG=GRAPHITE_BG; BORDER=rgb(36,45,57);MUTED=rgb(146,165,190);FAINT=rgb(88,108,136);activeCardStyle=CardStyle::Rounded;filledWeather=false;cardAccent=rgb(115,166,255);}
void applyStyle(const Settings& s){
    resetStyle();
    if(s.palette=="black"){BG=rgb(0,0,0);BORDER=rgb(54,58,66);MUTED=rgb(177,185,196);FAINT=rgb(109,120,136);}
    else if(s.palette=="navy"){BG=rgb(4,13,34);BORDER=rgb(30,58,93);MUTED=rgb(153,187,226);FAINT=rgb(96,141,190);}
    else if(s.palette=="warm"){BG=rgb(21,13,8);BORDER=rgb(66,47,38);MUTED=rgb(213,176,145);FAINT=rgb(162,122,99);}
    activeCardStyle=s.cardStyle=="square"?CardStyle::Square:s.cardStyle=="outline"?CardStyle::Outline:CardStyle::Rounded;
    filledWeather=s.weatherLook=="filled";cardAccent=color(s.accent,rgb(115,166,255));
}
uint16_t blend(uint16_t bg,uint16_t fg,int alpha) {
    if(alpha<=0)return bg;if(alpha>=15)return fg;
    unsigned r=(((bg>>11)&31)*(15-alpha)+((fg>>11)&31)*alpha+7)/15;
    unsigned g=(((bg>>5)&63)*(15-alpha)+((fg>>5)&63)*alpha+7)/15;
    unsigned b=((bg&31)*(15-alpha)+(fg&31)*alpha+7)/15;
    return (r<<11)|(g<<5)|b;
}
uint16_t nextCode(const char*& p) {
    unsigned char c=*p++; if(c<128) return c;
    unsigned len=(c>=0xC2&&c<=0xDF)?1:(c>=0xE0&&c<=0xEF)?2:(c>=0xF0&&c<=0xF4)?3:0;
    if(!len)return '?'; unsigned cp=c&((1u<<(6-len))-1u);
    for(unsigned i=0;i<len;++i){unsigned d=static_cast<unsigned char>(*p);if(d<0x80||d>0xBF)return '?';cp=(cp<<6)|(d&63u);++p;} return cp<=0xFFFF?cp:'?';
}
Glyph glyph(const Font& f,uint16_t code) {
    int lo=0,hi=f.count-1; Glyph g{};
    while(lo<=hi){int m=(lo+hi)/2;memcpy_P(&g,&f.glyphs[m],sizeof g);if(g.code==code)return g;if(g.code<code)lo=m+1;else hi=m-1;}
    if(code!='?')return glyph(f,'?');return {};
}
int textWidth(const Font& font,const char* text,int limit=240) {
    int width=0; const char* p=text; if(!p)return 0;
    while(*p){Glyph g=glyph(font,nextCode(p));if(width+g.advance>limit)break;width+=g.advance;}return width;
}
void text(Arduino_GFX& g,const Font& f,int x,int baseline,const char* s,uint16_t fg=WHITE,uint16_t bg=BG,int maxWidth=240,int clipTop=0,int clipBottom=240) {
    if(!s)return; const int xstart=x;const char* p=s;uint16_t palette[16];for(int i=0;i<16;++i)palette[i]=blend(bg,fg,i);
    g.startWrite();
    while(*p){const Glyph gl=glyph(f,nextCode(p));if(x-xstart+gl.advance>maxWidth)break;
        const uint8_t* src=f.pixels+gl.offset; const int stride=(gl.w+1)/2;
        for(int y=0;y<gl.h;++y){int ix=0;while(ix<gl.w){int coverage=(pgm_read_byte(src+y*stride+ix/2)>>(4-4*(ix%2)))&15;if(!coverage){++ix;continue;}
            int end=ix+1;while(end<gl.w&&((pgm_read_byte(src+y*stride+end/2)>>(4-4*(end%2)))&15)==coverage)++end;
            const int yy=baseline+gl.y+y, xx=x+gl.x+ix;
            const int left=std::max(0,xx),right=std::min(240,xx+end-ix);
            if(yy>=clipTop&&yy<clipBottom&&yy>=0&&yy<240&&right>left)g.writeFastHLine(left,yy,right-left,palette[coverage]);ix=end;
        }}x+=gl.advance;
    }
    g.endWrite();
}
void labelFit(Arduino_GFX& g,int x,int baseline,const char* s,uint16_t fg,uint16_t bg,int width,bool centered=false){
    const Font& f=textWidth(body,s,4096)<=width?body:small;char shortened[100];const char* use=s;if(textWidth(f,s,4096)>width){int w=0;size_t n=0;const char* p=s;const int dots=textWidth(f,"...");while(*p){const char* start=p;Glyph gl=glyph(f,nextCode(p));size_t bytes=p-start;if(w+gl.advance+dots>width||n+bytes+4>sizeof shortened)break;memcpy(shortened+n,start,bytes);n+=bytes;w+=gl.advance;}memcpy(shortened+n,"...",4);use=shortened;}
    text(g,f,centered?x-textWidth(f,use,width)/2:x,baseline,use,fg,bg,width);
}
void center(Arduino_GFX& g,const Font& font,int cx,int y,const char* s,uint16_t fg=WHITE,uint16_t bg=BG,int w=216){text(g,font,cx-textWidth(font,s,w)/2,y,s,fg,bg,w);}
void right(Arduino_GFX& g,const Font& font,int x,int y,const char* s,uint16_t fg=MUTED,uint16_t bg=BG,int w=110){text(g,font,x-textWidth(font,s,w),y,s,fg,bg,w);}
// Distance/coverage rasterizes only a bounded region, emitted as direct horizontal runs.
// Background is known and opaque; no full-frame or icon buffers are allocated.
float clamp01(float x){return std::max(0.f,std::min(1.f,x));}
uint16_t over(uint16_t bg,uint16_t fg,float coverage){return blend(bg,fg,static_cast<int>(clamp01(coverage)*15.f+0.5f));}
float rrDistance(float x,float y,float w,float h,float r){float dx=std::abs(x)-(w/2-r),dy=std::abs(y)-(h/2-r);float ax=std::max(dx,0.f),ay=std::max(dy,0.f);return ((ax>0&&ay>0)?std::sqrt(ax*ax+ay*ay):ax+ay)+std::min(std::max(dx,dy),0.f)-r;}
template<class Pixel>void raster(Arduino_GFX& g,int x,int y,int w,int h,Pixel pixel){
    g.startWrite();for(int j=0;j<h;++j){int k=0;uint16_t value=pixel(x,y+j);for(int i=1;i<=w;++i){uint16_t next=i<w?pixel(x+i,y+j):uint16_t(value^1);if(next!=value){g.writeFastHLine(x+k,y+j,i-k,value);k=i;value=next;}}}g.endWrite();
}
void card(Arduino_GFX& g,int x,int y,int w,int h,int radius=9){
    if(activeCardStyle==CardStyle::Square)radius=1;
    const bool outline=activeCardStyle==CardStyle::Outline;
    const uint16_t edge=outline?blend(BORDER,cardAccent,8):BORDER;
    const float inner=outline?-1.5f:-0.5f;
    raster(g,x,y,w,h,[=](int px,int py){float d=rrDistance(px+0.5f-x-w/2.f,py+0.5f-y-h/2.f,w,h,radius);return over(over(BG,edge,0.5f-d),CARD,inner-d);});
}

void rule(Arduino_GFX& g,int x,int y,int w){g.drawFastHLine(x,y,w,BORDER);}
const char* weekday(int n){static const char* days[]={"ВС","ПН","ВТ","СР","ЧТ","ПТ","СБ"};return (n>=0&&n<=6)?days[n]:"---";}
void dateText(const Settings& s,const struct tm& t,bool valid,char* out,size_t n){if(!valid){snprintf(out,n,"Ожидание времени");return;}
    int y=t.tm_year+1900,m=t.tm_mon+1,d=t.tm_mday;if(s.dateFormat=="ISO")snprintf(out,n,"%04d-%02d-%02d",y,m,d);else if(s.dateFormat=="MDY")snprintf(out,n,"%02d/%02d/%04d",m,d,y);else snprintf(out,n,"%02d/%02d/%04d",d,m,y);}
void twoDigit(char* out,int n,bool synced){if(!synced)memcpy(out,"--",3);else snprintf(out,3,"%02u",static_cast<unsigned>(n)%100u);}
int hourValue(const Settings& s,const struct tm& t){int h=t.tm_hour;if(!s.hour24){h%=12;if(h==0)h=12;}return h;}
const char* meridiem(const Settings& s,const struct tm& t,bool synced){return (!s.hour24&&synced)?(t.tm_hour<12?"ДП":"ПП"):"";}
void setupHeader(Arduino_GFX& g,const char* title,uint16_t accent){
    // An original outlined cube, not a Unicode pictogram.
    g.drawLine(13,9,19,6,accent);g.drawLine(19,6,25,9,accent);g.drawLine(25,9,25,16,accent);g.drawLine(25,16,19,20,accent);g.drawLine(19,20,13,16,accent);g.drawLine(13,16,13,9,accent);g.drawLine(13,9,19,12,accent);g.drawLine(25,9,19,12,accent);g.drawLine(19,12,19,20,accent);
    text(g,small,31,16,"xCodeOn",WHITE);right(g,small,228,16,title,MUTED,BG,105);rule(g,12,25,216);
}
void header(Arduino_GFX& g,const char* title,uint16_t accent,const Settings& s){text(g,small,12,17,s.clockTitle.length()?s.clockTitle.c_str():title,accent,BG,216);rule(g,12,25,216);}
const char* weekdayFull(int n){static const char* days[]={"Воскресенье","Понедельник","Вторник","Среда","Четверг","Пятница","Суббота"};return n>=0&&n<=6?days[n]:"Сегодня";}
void dateRow(Arduino_GFX& g,int y,const Settings& s,const struct tm& t,bool synced,uint16_t accent){if(!s.showDate)return;char d[40];dateText(s,t,synced,d,sizeof d);g.fillRect(12,y-17,216,22,BG);if(synced){text(g,small,12,y,weekday(t.tm_wday),accent);right(g,body,228,y,d,WHITE,BG,155);}else center(g,body,120,y,d,MUTED,BG,216);}
void point(int cx,int cy,int radius,double fraction,int& x,int& y){double a=fraction*2.0*kPi-kPi/2.0;x=cx+static_cast<int>(std::lround(radius*std::cos(a)));y=cy+static_cast<int>(std::lround(radius*std::sin(a)));}
float circleSdf(float x,float y,float cx,float cy,float radius){x-=cx;y-=cy;return std::sqrt(x*x+y*y)-radius;}
float segSdf(float x,float y,float ax,float ay,float bx,float by){float dx=bx-ax,dy=by-ay;float t=clamp01(((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy));x-=ax+t*dx;y-=ay+t*dy;return std::sqrt(x*x+y*y);}
float sunSdf(float x,float y,float r,float stroke){float d=std::abs(circleSdf(x,y,0,0,r*.43f))-stroke;static constexpr float v[8][2]={{0,-1},{.7071068f,-.7071068f},{1,0},{.7071068f,.7071068f},{0,1},{-.7071068f,.7071068f},{-1,0},{-.7071068f,-.7071068f}};for(auto& u:v)d=std::min(d,segSdf(x,y,u[0]*r*.67f,u[1]*r*.67f,u[0]*r*.91f,u[1]*r*.91f)-stroke);return d;}
float cloudSdf(float x,float y,float r){float d=circleSdf(x,y,-r*.45f,r*.08f,r*.37f);d=std::min(d,circleSdf(x,y,r*.15f,-r*.16f,r*.5f));d=std::min(d,rrDistance(x,y-r*.30f,r*1.72f,r*.67f,r*.27f));return d;}
void weatherIcon(Arduino_GFX& g,int cx,int cy,int r,int code,uint16_t accent,uint16_t bg,bool available){
    const float stroke=filledWeather?(r>=15?1.5f:.82f):(r>=15?1.05f:.62f);const bool sun=code==0||code==800,part=code==1||code==2||code==801||code==802,fog=(code>=45&&code<=48)||(code>=700&&code<800),thunder=(code>=95&&code<=99)||(code>=200&&code<300),rain=(code>=51&&code<=67)||(code>=80&&code<=82)||(code>=300&&code<600),snow=(code>=71&&code<=77)||(code>=85&&code<=86)||(code>=600&&code<700);const bool precip=rain||snow||thunder;
    int extent=r+2; raster(g,cx-extent,cy-extent,2*extent+1,2*extent+1,[=](int px,int py){float x=px-cx,y=py-cy;uint16_t c=bg;auto mark=[&](uint16_t fg,float d){c=over(c,fg,.5f-d);};
        if(!available||code<0){mark(MUTED,std::abs(circleSdf(x,y,0,0,r*.64f))-stroke);mark(MUTED,segSdf(x,y,-r*.29f,0,r*.29f,0)-stroke);return c;}
        if(sun){if(filledWeather)mark(blend(bg,AMBER,12),circleSdf(x,y,0,0,r*.43f));mark(AMBER,sunSdf(x,y,r,stroke));return c;}
        if(fog){for(int i=-1;i<=1;i++)mark(MUTED,segSdf(x,y,-r*.72f,i*r*.3f,r*.72f,i*r*.3f)-stroke);return c;}
        if(part){if(filledWeather)mark(blend(bg,AMBER,12),circleSdf(x+r*.34f,y+r*.30f,0,0,r*.64f*.43f));mark(AMBER,sunSdf(x+r*.34f,y+r*.30f,r*.64f,stroke));}
        float cloud=cloudSdf(x-(part?r*.13f:0),y-(part?r*.23f:precip?-r*.22f:0),r*(part?.70f:precip?.80f:.96f));mark(filledWeather?blend(bg,WHITE,6):bg,cloud);mark(WHITE,std::abs(cloud)-stroke);
        if(thunder){float d=segSdf(x,y,r*.12f,r*.35f,-r*.17f,r*.66f);d=std::min(d,segSdf(x,y,-r*.17f,r*.66f,r*.18f,r*.66f));d=std::min(d,segSdf(x,y,r*.18f,r*.66f,-r*.08f,r*.98f));mark(AMBER,d-stroke);}
        else if(rain){for(int i=-1;i<=1;i++)mark(accent,segSdf(x,y,i*r*.42f+r*.11f,r*.48f,i*r*.42f-r*.11f,r*.88f)-stroke);}
        else if(snow){for(int i=-1;i<=1;i++){float sx=i*r*.42f,sy=r*.70f;mark(accent,segSdf(x,y,sx-r*.10f,sy,sx+r*.10f,sy)-stroke);mark(accent,segSdf(x,y,sx,sy-r*.10f,sx,sy+r*.10f)-stroke);}}
        return c;});
}
void temperature(char* out,size_t n,float c,bool celsius,bool valid){float f=celsius?c:(c*1.8f+32.f);if(valid&&std::isfinite(f)&&f>=-999&&f<=999)snprintf(out,n,"%ld\xC2\xB0",std::lround(f));else snprintf(out,n,"--\xC2\xB0");}
uint32_t mixHash(uint32_t h,const String& s){for(const char* p=s.c_str();p&&*p;++p){h^=static_cast<uint8_t>(*p);h*=16777619u;}h^=255;return h*16777619u;}
uint32_t settingsHash(const Settings& s,const String& ip){uint32_t h=2166136261u;const String* keys[]={&s.theme,&s.accent,&s.hourColor,&s.minuteColor,&s.secondColor,&s.dateFormat,&s.clockFont,&s.countdownDate,&s.countdownLabel,&s.city,&s.country,&s.weatherMedia,&s.clockTitle,&s.palette,&s.cardStyle,&s.weatherLook,&s.worldLabel,&ip};for(auto p:keys)h=mixHash(h,*p);h^=(s.hour24?1u:0)|(s.blinkColon?2u:0)|(s.celsius?4u:0)|(s.showSeconds?8u:0)|(s.showDate?16u:0)|(s.showForecast?32u:0)|(s.animationEnabled?64u:0)|(uint32_t(s.animationSpeed)<<8)|(uint32_t(s.clockScale)<<16)|(s.showHumidity?1u<<24:0)|(s.showWeatherIcon?1u<<25:0);h^=static_cast<uint16_t>(s.worldOffset);h*=16777619u;h^=static_cast<uint16_t>(s.timezone);h*=16777619u;h^=s.timezoneAuto?1u:0;for(auto slot:s.layout.slots){h^=static_cast<uint8_t>(slot);h*=16777619u;}for(auto r:s.layout.geometry){h^=r;h*=16777619u;}for(size_t n=0;n<sizeof s.layout.title&&s.layout.title[n];++n){h^=static_cast<uint8_t>(s.layout.title[n]);h*=16777619u;}return h*16777619u;}
struct Colors {uint16_t accent,hour,minute,second;};
Colors colors(const Settings& s){return {color(s.accent,rgb(115,166,255)),color(s.hourColor),color(s.minuteColor),color(s.secondColor,rgb(115,166,255))};}
void colon(Arduino_GFX& g,int x,int base,int height,uint16_t col,uint16_t bg,bool on){int r=height>50?3:2,y=base-height/3;g.fillCircle(x,y,r,on?col:bg);g.fillCircle(x,y-height/3,r,on?col:bg);}
const Font& bigFont(const Settings& s){return s.clockFont=="thin"?thin:s.clockFont=="bold"?heavy:large;}
// Deliberate fixed-width slots keep separate hour/minute/second colours and prevent redraw flicker.
void segmentDigit(Arduino_GFX& g,int x,int y,int w,int h,char ch,uint16_t c){
    const uint8_t masks[]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};uint8_t mask=(ch>='0'&&ch<='9')?masks[ch-'0']:0x40;int thick=std::max(2,h/12),gap=1,half=h/2;
    const int xywh[7][4]={{x+thick,y,w-2*thick,thick},{x+w-thick,y+thick+gap,thick,half-thick-2*gap},{x+w-thick,y+half+gap,thick,h-half-thick-2*gap},{x+thick,y+h-thick,w-2*thick,thick},{x,y+half+gap,thick,h-half-thick-2*gap},{x,y+thick+gap,thick,half-thick-2*gap},{x+thick,y+half-thick/2,w-2*thick,thick}};
    for(int i=0;i<7;++i)if(mask&(1<<i))g.fillRoundRect(xywh[i][0],xywh[i][1],xywh[i][2],xywh[i][3],1,c);
}
int segmentPairWidth(int h){return 2*(h*55/100)+std::max(3,h/12);}
void segmentPair(Arduino_GFX& g,int x,int base,int height,const char* digits,uint16_t c){int w=height*55/100;int gap=std::max(3,height/12);segmentDigit(g,x,base-height,w,height,digits[0],c);segmentDigit(g,x+w+gap,base-height,w,height,digits[1],c);}
// Scale only the clock numerals, not the small labels or layout. 100% takes the
// original bitmap path exactly. Other sizes use fixed-point bilinear coverage,
// no heap or temporary image, and are fitted to the owning face's available slot.
const Font& selectedFont(const Settings& s,const Font& f){
    if(&f==&medium)return s.clockFont=="thin"?mediumThin:s.clockFont=="bold"?mediumHeavy:medium;
    if(&f==&main)return s.clockFont=="thin"?mainThin:s.clockFont=="bold"?mainHeavy:main;
    return f;
}
int scaleRound(int n,int percent){return n<0?-((-n*percent+50)/100):(n*percent+50)/100;}
int numericWidth(const Font& f,const char* t,int percent){int w=0;if(!t)return 0;for(const char* p=t;*p;){Glyph gl=glyph(f,nextCode(p));w+=scaleRound(gl.advance,percent);}return w;}
int fittedScale(const Font& f,const char* t,int percent,int available){while(percent>65&&numericWidth(f,t,percent)>available)--percent;return percent;}
int floor256(int v){return v>=0?v/256:-((-v+255)/256);}
int coverageAt(const Font& f,const Glyph& gl,int x,int y){if(x<0||x>=gl.w||y<0||y>=gl.h)return 0;return (pgm_read_byte(f.pixels+gl.offset+y*((gl.w+1)/2)+x/2)>>(4-4*(x%2)))&15;}
int bilinearCoverage(const Font& f,const Glyph& gl,int sx,int sy){int x=floor256(sx),y=floor256(sy),fx=sx-x*256,fy=sy-y*256;int a=coverageAt(f,gl,x,y)*(256-fx)+coverageAt(f,gl,x+1,y)*fx;int b=coverageAt(f,gl,x,y+1)*(256-fx)+coverageAt(f,gl,x+1,y+1)*fx;return (a*(256-fy)+b*fy+32768)>>16;}
void scaledText(Arduino_GFX& g,const Font& f,int x,int base,const char* t,uint16_t fg,uint16_t bg,int percent,int maxWidth=240,int clipTop=0,int clipBottom=240){
    if(percent==100){text(g,f,x,base,t,fg,bg,maxWidth,clipTop,clipBottom);return;}
    if(!t)return;uint16_t palette[16];for(int i=0;i<16;++i)palette[i]=blend(bg,fg,i);const int step=25600/percent,offset=(step-256)/2,start=x;
    g.startWrite();
    for(const char* p=t;*p;){Glyph gl=glyph(f,nextCode(p));int advance=scaleRound(gl.advance,percent);if(x-start+advance>maxWidth)break;
        int dw=scaleRound(gl.w,percent),dh=scaleRound(gl.h,percent);int gx=x+scaleRound(gl.x,percent),gy=base+scaleRound(gl.y,percent);
        for(int dy=0,sy=offset;dy<dh;++dy,sy+=step){int yy=gy+dy;if(yy<clipTop||yy>=clipBottom||yy<0||yy>=240)continue;int i=0,sx=offset;
            while(i<dw){int cov=bilinearCoverage(f,gl,sx,sy);int j=i+1,ss=sx+step;while(j<dw&&bilinearCoverage(f,gl,ss,sy)==cov){++j;ss+=step;}if(cov){int left=std::max(0,gx+i),right=std::min(240,gx+j);if(right>left)g.writeFastHLine(left,yy,right-left,palette[cov]);}i=j;sx=ss;}
        }x+=advance;
    }g.endWrite();
}
void scaledCenter(Arduino_GFX& g,const Font& f,int cx,int base,const char* t,uint16_t fg,uint16_t bg,int percent,int maxWidth){scaledText(g,f,cx-numericWidth(f,t,percent)/2,base,t,fg,bg,percent,maxWidth);}
int segStringWidth(int h,const char* t){int gap=std::max(3,h/12),w=0;for(const char* p=t;p&&*p;++p){if(w)w+=gap;w+=*p==':'?std::max(3,h/7):h*55/100;}return w;}
void segString(Arduino_GFX& g,int x,int base,int h,const char* t,uint16_t col,uint16_t bg){int gap=std::max(3,h/12),w=h*55/100;for(const char* p=t;*p;++p){if(*p==':'){int cw=std::max(3,h/7);colon(g,x+cw/2,base,h,col,bg,true);x+=cw+gap;}else{segmentDigit(g,x,base-h,w,h,*p,col);x+=w+gap;}}}
void drawHm(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const Colors& c,const Font& baseFont,int cx,int baseline,int height,bool digitsChanged,bool secondChanged,uint16_t bg=BG){
    char h[3],m[3];twoDigit(h,hourValue(s,t),synced);twoDigit(m,t.tm_min,synced);bool digital=s.clockFont=="digital";
    const Font& f=selectedFont(s,baseFont);int scale=s.clockScale;int maxWidth=cx==89?156:2*std::min(cx-6,234-cx);int H=height,w=0,gap=0;
    for(;;){H=scaleRound(height,scale);gap=scaleRound(height>50?19:11,scale);w=digital?segmentPairWidth(H-3):numericWidth(f,"00",scale);if(w*2+gap+6<=maxWidth||scale<=65)break;--scale;}
    if(digitsChanged){g.fillRect(cx-w-gap/2-3,baseline-H,w*2+gap+6,H+4,bg);if(digital){segmentPair(g,cx-gap/2-w,baseline,H-3,h,c.hour);segmentPair(g,cx+(gap+1)/2,baseline,H-3,m,c.minute);}else{scaledText(g,f,cx-gap/2-numericWidth(f,h,scale),baseline,h,c.hour,bg,scale,w+2);scaledText(g,f,cx+(gap+1)/2,baseline,m,c.minute,bg,scale,w+2);}}
    if(digitsChanged||secondChanged)colon(g,cx,baseline,H,c.second,bg,!s.animationEnabled||!s.blinkColon||!synced||t.tm_sec%2==0);
}
void drawSecond(Arduino_GFX& g,const Settings& s,const Font& baseFont,int cx,int base,const struct tm& t,bool synced,uint16_t c,uint16_t bg=BG,int clearHeight=32){
    char sec[3];twoDigit(sec,t.tm_sec,synced);const Font& f=selectedFont(s,baseFont);int scale=s.clockScale;int cap=cx==186&&bg==CARD?76:2*std::min(cx-1,239-cx);scale=fittedScale(f,"00",scale,cap-4);int H=scaleRound(clearHeight,scale);bool digital=s.clockFont=="digital";int w=(digital?segmentPairWidth(H-3):numericWidth(f,"00",scale))+4;g.fillRect(cx-w/2,base-H,w,H+3,bg);if(digital)segmentPair(g,cx-segmentPairWidth(H-3)/2,base,H-3,sec,c);else scaledCenter(g,f,cx,base,sec,c,bg,scale,w);
}
const char* weatherDescription(const WeatherData& w,char* tmp,size_t size,bool brief=false){
    const char* raw=w.available?(brief&&w.code>=1&&w.code<=2?"Облачно":w.description.c_str()):w.status.c_str();
    if(w.available&&w.stale){snprintf(tmp,size,"Кэш: %s",raw);return tmp;}return raw;
}
void forecast(Arduino_GFX& g,const Settings& s,const WeatherData& w,const Colors& c){
    g.fillRect(12,172,216,58,BG);
    if(!s.showForecast){
        card(g,12,176,216,53,8);
        if(s.showHumidity){text(g,small,22,195,"ВЛАЖНОСТЬ",MUTED,CARD);char value[24];if(w.available)snprintf(value,sizeof value,"%d%%",w.humidity);else snprintf(value,sizeof value,"--");right(g,bold,218,216,value,c.accent,CARD,110);text(g,small,22,218,w.available?"Текущая погода":"Нет данных",WHITE,CARD,120);}
        else{center(g,small,120,193,"ТЕКУЩАЯ ПОГОДА",MUTED,CARD,195);center(g,body,120,216,w.available?w.description.c_str():w.status.c_str(),WHITE,CARD,195);}
        return;
    }
    for(int i=0;i<3;i++){int x=12+i*73;card(g,x,176,70,53,7);bool ok=w.available&&i<w.forecastCount&&i<3;
        const char* day=ok?w.forecast[i].day.c_str():"--";
        if(s.showWeatherIcon){text(g,small,x+10,193,day,MUTED,CARD,31);weatherIcon(g,x+51,193,7,ok?w.forecast[i].code:0,c.accent,CARD,ok);}else center(g,small,x+35,193,day,MUTED,CARD,64);
        char hi[18],lo[18],range[40];temperature(hi,sizeof hi,ok?w.forecast[i].temp:0,s.celsius,ok);temperature(lo,sizeof lo,ok?w.forecast[i].minTemp:0,s.celsius,ok);snprintf(range,sizeof range,"%s/%s",lo,hi);center(g,small,x+35,218,range,WHITE,CARD,64);}
}
void weatherCard(Arduino_GFX& g,const Settings& s,const WeatherData& w,const Colors& c){
    bool icon=s.showWeatherIcon;bool ownGif=icon&&s.weatherMedia.length();card(g,12,82,216,86,ownGif?4:9);glintVisible=false;
    const char* city=w.city.length()?w.city.c_str():(s.city.length()?s.city.c_str():"Погода");
    char cached[96];const char* description=weatherDescription(w,cached,sizeof cached,true);
    char tmp[18];temperature(tmp,sizeof tmp,w.temp,s.celsius,w.available);
    if(!icon&&!s.showHumidity){
        labelFit(g,120,99,city,MUTED,CARD,196,true);
        const int scale=fittedScale(main,tmp,80,166),wid=numericWidth(main,tmp,scale);
        scaledCenter(g,main,114,142,tmp,WHITE,CARD,scale,166);
        if(w.available)text(g,small,116+wid/2,120,s.celsius?"C":"F",MUTED,CARD,12);
        center(g,body,120,159,description,MUTED,CARD,196);
    }else{
        // Reserve separate vertical bands: city ends by y=103; temperature
        // starts at y>=110. Keep the units left of the optional GIF (x=144).
        labelFit(g,22,99,city,MUTED,CARD,icon?123:196);
        const int scale=fittedScale(main,tmp,80,108),wid=numericWidth(main,tmp,scale);
        scaledText(g,main,22,141,tmp,WHITE,CARD,scale,108);
        text(g,body,22,157,description,MUTED,CARD,121);
        if(w.available)text(g,small,24+wid,119,s.celsius?"C":"F",MUTED,CARD,12);
        if(icon)weatherIcon(g,184,124,25,w.code,c.accent,CARD,w.available);
        if(s.showHumidity&&w.available&&!ownGif){char humidity[20];snprintf(humidity,sizeof humidity,"%d%%",w.humidity);if(icon)right(g,small,218,95,humidity,MUTED,CARD,45);else{right(g,small,218,115,"Влажность",MUTED,CARD,72);right(g,bold,218,139,humidity,c.accent,CARD,72);}}
    }
    // MediaManager may own x=144..223,y=84..163; clock-only updates don't touch it.
    forecast(g,s,w,c);
}
void timeWeather(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const WeatherData& w,const Colors& c,bool all,bool min,bool sec,bool date,bool changed){if(all||date){char d[40];dateText(s,t,synced,d,sizeof d);g.fillRect(12,3,216,20,BG);text(g,small,12,17,s.clockTitle.length()?s.clockTitle.c_str():s.showDate?(synced?weekdayFull(t.tm_wday):"Сегодня"):"Погода",c.accent,BG,s.showDate?120:216);if(s.showDate)right(g,small,228,17,d,MUTED,BG,121);rule(g,12,25,216);}
    drawHm(g,s,t,synced,c,main,s.showSeconds?89:120,69,39,all||min,all||sec);
    if(s.showSeconds&&(all||sec)){drawSecond(g,s,medium,194,61,t,synced,c.second,BG,23);g.fillRect(175,63,38,12,BG);center(g,small,194,73,s.hour24?"СЕК":meridiem(s,t,synced),MUTED,BG,38);}
    if(all||changed)weatherCard(g,s,w,c);(void)date;
}
void simpleWeather(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const WeatherData& w,const Colors& c,bool all,bool min,bool sec,bool date,bool changed){if(all)header(g,"ПОГОДА",c.accent,s);
    if(all||changed){g.fillRect(12,29,216,133,BG);const char* city=w.city.length()?w.city.c_str():(s.city.length()?s.city.c_str():"Погода");labelFit(g,120,47,city,MUTED,BG,216,true);char tmp[24];temperature(tmp,sizeof tmp,w.temp,s.celsius,w.available);if(s.showWeatherIcon){weatherIcon(g,55,92,28,w.code,c.accent,BG,w.available);text(g,main,95,111,tmp,WHITE,BG,135);}else center(g,main,120,111,tmp,WHITE,BG,216);
        char cached[96];center(g,body,120,143,weatherDescription(w,cached,sizeof cached),MUTED);if(w.available){char hum[56];if(s.showHumidity)snprintf(hum,sizeof hum,"Влажность %d%%  /  %s",w.humidity,s.celsius?"°C":"°F");else snprintf(hum,sizeof hum,"%s",s.celsius?"°C":"°F");center(g,small,120,158,hum,FAINT);}rule(g,12,165,216);}
    drawHm(g,s,t,synced,c,medium,s.showSeconds?103:120,198,25,all||min,all||sec);
    if(s.showSeconds&&(all||sec)){drawSecond(g,s,medium,203,198,t,synced,c.second,BG,25);}
    if(all||date)dateRow(g,225,s,t,synced,c.accent);
}
void timeStyle1(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const Colors& c,bool all,bool min,bool sec,bool date){if(all){header(g,"ЧАСЫ 01",c.accent,s);center(g,small,120,50,"МЕСТНОЕ ВРЕМЯ",MUTED);if(s.showSeconds)card(g,12,151,216,41);}
    const Font& f=bigFont(s);drawHm(g,s,t,synced,c,f,120,119,58,all||min,all||sec);
    if(s.showSeconds&&(all||sec)){g.fillRect(12,125,216,20,BG);char secText[48];if(synced)snprintf(secText,sizeof secText,"%02d СЕК  %s",t.tm_sec,meridiem(s,t,synced));else snprintf(secText,sizeof secText,"НЕТ СИНХРОНИЗАЦИИ");center(g,body,120,139,secText,c.second);
        g.fillRoundRect(23,174,194,5,2,BORDER);if(synced&&t.tm_sec>=0)g.fillRoundRect(23,174,std::min(194,(t.tm_sec+1)*194/60),5,2,c.accent);}
    if(s.showSeconds&&all){text(g,small,23,166,"ХОД МИНУТЫ",MUTED,CARD);}
    if(all||date)dateRow(g,222,s,t,synced,c.accent);
}
void timeStyle2(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const Colors& c,bool all,bool min,bool sec,bool date){if(all){header(g,"ЧАСЫ 02",c.accent,s);text(g,small,14,42,"ЧАСЫ",MUTED);text(g,small,14,124,"МИНУТЫ",MUTED);g.drawFastVLine(135,36,158,BORDER);if(s.showSeconds){card(g,145,35,82,79);card(g,145,124,82,70);center(g,small,186,49,"СЕКУНДЫ",MUTED,CARD,78);center(g,small,186,138,"РЕЖИМ",MUTED,CARD,78);}else{card(g,145,35,82,159);center(g,small,186,63,"РЕЖИМ",MUTED,CARD,78);}}
    const Font& f=bigFont(s);if(all||min){char h[3],m[3];twoDigit(h,hourValue(s,t),synced);twoDigit(m,t.tm_min,synced);g.fillRect(13,43,118,64,BG);int scale=fittedScale(f,"00",s.clockScale,116);int segH=std::min(60,scaleRound(56,s.clockScale));if(s.clockFont=="digital")segmentPair(g,72-segmentPairWidth(segH)/2,105,segH,h,c.hour);else scaledCenter(g,f,72,105,h,c.hour,BG,scale,116);g.fillRect(13,127,118,68,BG);if(s.clockFont=="digital")segmentPair(g,72-segmentPairWidth(segH)/2,190,segH,m,c.minute);else scaledCenter(g,f,72,190,m,c.minute,BG,scale,116);g.fillRect(152,s.showSeconds?140:82,68,46,CARD);center(g,bold,186,s.showSeconds?166:112,s.hour24?"24Ч":(synced?meridiem(s,t,true):"12Ч"),c.accent,CARD,68);}
    if(s.showSeconds&&(all||sec)){drawSecond(g,s,main,186,99,t,synced,c.second,CARD,41);}
    if(all||date)dateRow(g,224,s,t,synced,c.accent);
}
void hand(Arduino_GFX& g,int r,double fraction,int width,uint16_t color){int x,y;point(120,115,r,fraction,x,y);double a=fraction*2*kPi;int ox=std::lround(std::cos(a)*width),oy=std::lround(std::sin(a)*width);if(width>1)g.fillTriangle(120-ox,115-oy,120+ox,115+oy,x,y,color);else g.drawLine(120,115,x,y,color);}
void hands(Arduino_GFX& g,const struct tm& t,const Colors& c,bool erase,bool showSeconds){hand(g,45,(t.tm_hour%12+t.tm_min/60.0)/12.0,3,erase?BG:c.hour);hand(g,65,(t.tm_min+(showSeconds?t.tm_sec/60.0:0.0))/60.0,2,erase?BG:c.minute);if(showSeconds)hand(g,71,t.tm_sec/60.0,1,erase?BG:c.second);g.fillCircle(120,115,3,erase?BG:c.accent);}
void timeStyle3(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const Colors& c,bool all,bool min,bool sec,bool date){if(all){header(g,"ЧАСЫ 03",c.accent,s);g.drawCircle(120,115,84,BORDER);for(int i=0;i<60;++i){int x1,y1,x2,y2;point(120,115,i%5==0?75:80,i/60.0,x1,y1);point(120,115,82,i/60.0,x2,y2);g.drawLine(x1,y1,x2,y2,i%5==0?MUTED:FAINT);} }
    if(all||min||(sec&&s.showSeconds)){if(!all&&previous.synced)hands(g,previous.previous,c,true,s.showSeconds);if(synced)hands(g,t,c,false,s.showSeconds);else center(g,small,120,118,"НЕТ ВРЕМЕНИ",MUTED);}
    if(all||min){g.fillRect(12,200,216,31,BG);char h[3],m[3];twoDigit(h,hourValue(s,t),synced);twoDigit(m,t.tm_min,synced);char time[20];snprintf(time,sizeof time,"%s:%s",h,m);const Font& ff=selectedFont(s,medium);int scale=fittedScale(ff,time,s.clockScale,117);if(s.clockFont=="digital")segString(g,12,226,scaleRound(21,s.clockScale),time,WHITE,BG);else scaledText(g,ff,12,226,time,WHITE,BG,scale,117);char d[48];dateText(s,t,synced,d,sizeof d);if(s.showDate)right(g,small,228,215,d,MUTED,BG,114);right(g,small,228,228,meridiem(s,t,synced),c.accent,BG,100);} (void)date;
}
void aaRing(Arduino_GFX& g,int cx,int cy,int r,uint16_t fg){int e=r+2;raster(g,cx-e,cy-e,2*e+1,2*e+1,[=](int x,int y){return over(BG,fg,1.3f-std::abs(circleSdf(x,y,cx,cy,r)));});}
void aaDot(Arduino_GFX& g,int x,int y,int r,uint16_t c,uint16_t bg){raster(g,x-r-1,y-r-1,2*r+3,2*r+3,[=](int px,int py){return over(bg,c,.5f-circleSdf(px,py,x,y,r-.15f));});}
void orbitFace(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const Colors& c,bool all,bool min,bool sec,bool date){
    if(all){aaRing(g,120,119,76,BORDER);for(int i=0;i<60;++i){int x,y;point(120,119,76,i/60.0,x,y);if(i%5==0)aaDot(g,x,y,2,MUTED,BG);}}
    if(all||date){char d[48];dateText(s,t,synced,d,sizeof d);g.fillRect(12,2,216,21,BG);if(s.clockTitle.length()){text(g,small,12,17,s.clockTitle.c_str(),c.accent,BG,s.showDate?115:216);if(s.showDate)right(g,small,228,17,d,MUTED,BG,110);}else if(s.showDate)center(g,small,120,17,d,MUTED);}
    drawHm(g,s,t,synced,c,medium,120,s.showSeconds?120:130,25,all||min,all||sec);
    if(s.showSeconds&&(all||sec)){drawSecond(g,s,medium,120,158,t,synced,c.second,BG,25);g.fillRect(92,161,56,15,BG);center(g,small,120,173,s.hour24?"СЕК":meridiem(s,t,synced),FAINT,BG,54);}
    if(s.showDate&&(all||date)){g.fillRect(12,215,216,19,BG);center(g,body,120,230,synced?weekdayFull(t.tm_wday):"Нет времени",c.accent);}
}
void minimalFace(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const Colors& c,bool all,bool min,bool sec,bool date){
    if(all||date){char d[48];dateText(s,t,synced,d,sizeof d);g.fillRect(12,4,216,44,BG);if(s.clockTitle.length()||s.showDate)center(g,body,120,23,s.clockTitle.length()?s.clockTitle.c_str():(synced?weekdayFull(t.tm_wday):"Сегодня"),MUTED);if(s.showDate)center(g,small,120,41,d,FAINT);}
    drawHm(g,s,t,synced,c,bigFont(s),120,s.showSeconds?127:140,58,all||min,all||sec);
    if(s.showSeconds&&(all||sec)){drawSecond(g,s,medium,120,165,t,synced,c.second,BG,26);g.fillRect(91,169,58,13,BG);center(g,small,120,179,s.hour24?"СЕК":meridiem(s,t,synced),FAINT,BG,56);}
    if(s.showSeconds&&(all||sec)){g.fillRect(20,198,200,2,BORDER);progressX=synced?20+std::max(0,std::min(59,t.tm_sec))*200/60:20;if(progressX>20)g.fillRect(20,198,progressX-20,2,c.accent);}
    if(s.showSeconds&&all){center(g,small,120,221,synced?"МИНУТА":"НЕТ СИНХРОНИЗАЦИИ",MUTED);}
}
void dynamicFace(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const WeatherData& w,const Colors& c,bool all,bool min,bool sec,bool date,bool changed){
    if(all||date||changed){char d[48];dateText(s,t,synced,d,sizeof d);g.fillRect(12,2,216,21,BG);text(g,small,12,17,s.clockTitle.length()?s.clockTitle.c_str():w.city.length()?w.city.c_str():(s.city.length()?s.city.c_str():"Погода"),MUTED,BG,s.showDate?111:216);if(s.showDate)right(g,small,228,17,d,c.accent,BG,110);}
    drawHm(g,s,t,synced,c,medium,s.showSeconds?105:120,57,25,all||min,all||sec);if(s.showSeconds&&(all||sec)){drawSecond(g,s,medium,200,57,t,synced,c.second,BG,25);}
    if(all||changed){g.fillRect(12,65,216,169,BG);glintVisible=false;extraVisible=false;if(s.showWeatherIcon)weatherIcon(g,120,111,30,w.code,c.accent,BG,w.available);char temp[20];temperature(temp,sizeof temp,w.temp,s.celsius,w.available);const Font& tf=s.showWeatherIcon?main:large;int width=textWidth(tf,temp,180);int baseline=s.showWeatherIcon?198:153;text(g,tf,120-width/2-5,baseline,temp,WHITE,BG,180);text(g,body,std::min(215,120+width/2-2),baseline-(s.showWeatherIcon?25:38),s.celsius?"C":"F",MUTED,BG,14);
        char cached[96];center(g,body,120,s.showWeatherIcon?217:188,weatherDescription(w,cached,sizeof cached),MUTED,BG,216);if(w.available&&s.showHumidity){char hum[42];snprintf(hum,sizeof hum,"Влажность %d%%",w.humidity);center(g,small,120,s.showWeatherIcon?232:210,hum,FAINT,BG,216);}}
}
uint32_t toolsGeneration(const SmartTools::Snapshot& tool){uint32_t h=2166136261u;h=(h^static_cast<uint8_t>(tool.mode))*16777619u;h=(h^static_cast<uint8_t>(tool.state))*16777619u;h=(h^static_cast<uint8_t>(tool.phase))*16777619u;h=(h^tool.durationSeconds)*16777619u;h=(h^tool.alertActive)*16777619u;if(tool.alertActive)for(const char* p=tool.alertLabel;*p;++p)h=(h^uint8_t(*p))*16777619u;return h;}
void formatToolTime(const SmartTools::Snapshot& tool,char* buf,size_t n){uint32_t sec=tool.seconds;if(tool.mode==SmartTools::Mode::Stopwatch&&sec>=3600)snprintf(buf,n,"%02lu:%02lu:%02lu",static_cast<unsigned long>(sec/3600),static_cast<unsigned long>((sec/60)%60),static_cast<unsigned long>(sec%60));else snprintf(buf,n,"%02lu:%02lu",static_cast<unsigned long>(sec/60),static_cast<unsigned long>(sec%60));}
const char* toolTitle(const SmartTools::Snapshot& tool){return tool.mode==SmartTools::Mode::Stopwatch?"СЕКУНДОМЕР":tool.mode==SmartTools::Mode::Pomodoro?"ПОМОДОРО":"ТАЙМЕР";}
const char* toolLabel(const SmartTools::Snapshot& tool){using State=CountdownTimer::State;if(tool.alertActive&&tool.alertLabel[0])return tool.alertLabel;if(tool.state==State::Finished)return "ВРЕМЯ ВЫШЛО";if(tool.state==State::Paused)return "ПАУЗА";if(tool.state==State::Idle)return "ГОТОВ К СТАРТУ";return tool.mode==SmartTools::Mode::Pomodoro?(tool.phase==SmartTools::Phase::Work?"РАБОТА":"ПЕРЕРЫВ"):"В РАБОТЕ";}
void timerFace(Arduino_GFX& g,const Settings& s,const Colors& c,bool all,bool changed,const SmartTools::Snapshot& tool){
    const auto state=tool.state;uint32_t duration=tool.durationSeconds,remaining=tool.seconds;bool stopwatch=tool.mode==SmartTools::Mode::Stopwatch;
    const uint32_t generation=toolsGeneration(tool);int count=stopwatch?remaining%60:duration?std::min(uint32_t(60),(remaining*60u+duration-1)/duration):0;
    int old=previous.timerRemaining!=UINT32_MAX?(stopwatch?int(previous.timerRemaining%60):duration?int(std::min(uint32_t(60),(previous.timerRemaining*60u+duration-1)/duration)):0):-1;
    if(all||previous.timerGeneration!=generation){g.fillRect(12,2,216,23,BG);header(g,toolTitle(tool),c.accent,s);}
    if(all||changed){for(int i=0;i<60;i++){uint16_t active=(state==CountdownTimer::State::Finished||tool.alertActive)?GREEN:c.accent;if(all||(i<count)!=(i<old)||previous.timerGeneration!=generation){int x,y;point(120,126,87,i/60.0,x,y);aaDot(g,x,y,i%5==0?2:1,((i<count)||state==CountdownTimer::State::Finished||tool.alertActive)?active:BORDER,BG);}}
        g.fillRect(39,88,162,76,BG);char buf[20];formatToolTime(tool,buf,sizeof buf);const Font& baseFont=textWidth(main,buf,240)<=155?main:medium;const Font& f=selectedFont(s,baseFont);int scale=fittedScale(f,buf,s.clockScale,162);uint16_t numberColor=(state==CountdownTimer::State::Finished||tool.alertActive)?GREEN:c.hour;if(s.clockFont=="digital"){int h=scaleRound(39,s.clockScale);while(segStringWidth(h,buf)>162&&h>18)--h;segString(g,120-segStringWidth(h,buf)/2,143,h,buf,numberColor,BG);}else scaledCenter(g,f,120,143,buf,numberColor,BG,scale,162);
        center(g,small,120,161,toolLabel(tool),(state==CountdownTimer::State::Finished||tool.alertActive)?GREEN:MUTED,BG,165);
        g.fillRect(12,219,216,15,BG);center(g,small,120,231,"УПРАВЛЕНИЕ В ВЕБ-ПАНЕЛИ",FAINT,BG,216);
    }
}
// Proleptic Gregorian day number; independent of timezone, DST, and libc mktime rules.
int32_t civil(int y,unsigned m,unsigned d){y-=m<=2;int era=(y>=0?y:y-399)/400;unsigned yoe=y-era*400;unsigned doy=(153*(int(m)+(m>2?-3:9))+2)/5+d-1;unsigned doe=yoe*365+yoe/4-yoe/100+doy;return era*146097+int(doe)-719468;}
// Two time zones are minute offsets supplied by the user. No implicit DST guess.
bool worldTime(const Settings& s,const struct tm& local,bool synced,const WeatherData& w,struct tm& out){
    if(!synced)return false;int offset=s.timezoneAuto&&w.timezoneAvailable?w.timezoneMinutes:s.timezone;
    int64_t epoch=int64_t(civil(local.tm_year+1900,local.tm_mon+1,local.tm_mday))*86400+local.tm_hour*3600+local.tm_min*60+local.tm_sec+int64_t(s.worldOffset-offset)*60;
    time_t stamp=static_cast<time_t>(epoch);return static_cast<int64_t>(stamp)==epoch&&gmtime_r(&stamp,&out)!=nullptr;
}
void worldFace(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const WeatherData& w,const Colors& c,bool all,bool min,bool sec,bool date,bool weatherChanged){
    struct tm remote{};bool valid=worldTime(s,t,synced,w,remote);
    if(all){header(g,"МИРОВОЕ ВРЕМЯ",c.accent,s);card(g,12,35,216,80);card(g,12,125,216,80);text(g,small,22,51,"МЕСТНОЕ",MUTED,CARD);labelFit(g,22,141,s.worldLabel.c_str(),MUTED,CARD,180);}
    struct tm oldRemote{};bool oldValid=worldTime(s,previous.previous,previous.synced,w,oldRemote);bool remoteDate=valid!=oldValid||(valid&&(remote.tm_year!=oldRemote.tm_year||remote.tm_yday!=oldRemote.tm_yday));
    if(all||date||weatherChanged||remoteDate){char d[48];dateText(s,remote,valid,d,sizeof d);g.fillRect(12,214,216,20,BG);if(s.showDate)center(g,small,120,229,d,MUTED);}
    drawHm(g,s,t,synced,c,main,s.showSeconds?89:120,99,39,all||min,all||sec,CARD);
    drawHm(g,s,remote,valid,c,main,s.showSeconds?89:120,189,39,all||min||weatherChanged,all||sec,CARD);
    if(s.showSeconds&&(all||sec)){drawSecond(g,s,medium,194,95,t,synced,c.second,CARD,25);drawSecond(g,s,medium,194,185,remote,valid,c.second,CARD,25);}
}
void flipPaint(Arduino_GFX& g,const Settings& s,const Colors& c,uint32_t elapsed){
    const Font& f=bigFont(s);const int scale=fittedScale(f,"00",s.clockScale,92);const int digitBase=141;
    const int split=81+int(std::min(500u,elapsed)*64/500);const bool complete=elapsed>=500;
    const char* old[]={flipOldHour,flipOldMinute};const char* fresh[]={flipNewHour,flipNewMinute};uint16_t ink[]={c.hour,c.minute};
    for(int i=0;i<2;++i){int left=i?124:12,cx=left+52;g.fillRect(left+6,64,92,92,CARD);
        if(s.clockFont=="digital"){int h=std::min(64,scaleRound(58,s.clockScale));const char* val=complete||elapsed>=250?fresh[i]:old[i];segmentPair(g,cx-segmentPairWidth(h)/2,digitBase,h,val,ink[i]);}
        else if(complete)scaledCenter(g,f,cx,digitBase,fresh[i],ink[i],CARD,scale,92);
        else {scaledText(g,f,cx-numericWidth(f,fresh[i],scale)/2,digitBase,fresh[i],ink[i],CARD,scale,92,0,split);scaledText(g,f,cx-numericWidth(f,old[i],scale)/2,digitBase,old[i],ink[i],CARD,scale,92,split,240);}
        // Split-flap seam remains fixed. Moving reveal highlight stays inside the card.
        g.fillRect(left+4,111,96,2,BORDER);if(!complete&&split>78&&split<146)g.drawFastHLine(left+10,split,84,blend(CARD,c.accent,8));
    }
}
void flipFace(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const Colors& c,bool all,bool min,bool sec,bool date){
    if(all){header(g,"ФЛИП-ЧАСЫ",c.accent,s);card(g,12,58,104,104);card(g,124,58,104,104);center(g,small,64,46,"ЧАСЫ",MUTED);center(g,small,176,46,"МИНУТЫ",MUTED);}
    if(all||min){twoDigit(flipNewHour,hourValue(s,t),synced);twoDigit(flipNewMinute,t.tm_min,synced);
        if(!all&&s.animationEnabled&&synced&&previous.synced){twoDigit(flipOldHour,hourValue(s,previous.previous),true);twoDigit(flipOldMinute,previous.previous.tm_min,true);flipStarted=millis();flipAnimating=true;flipPaint(g,s,c,0);}
        else{flipAnimating=false;flipPaint(g,s,c,500);}}
    if(s.showSeconds&&(all||sec)){g.fillRect(12,170,216,26,BG);char secText[40];snprintf(secText,sizeof secText,"%02d СЕК  %s",synced?t.tm_sec:0,meridiem(s,t,synced));center(g,body,120,190,synced?secText:"-- СЕК",c.second);}
    if(all||date)dateRow(g,225,s,t,synced,c.accent);
}
void calendarFace(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const Colors& c,bool all,bool date){
    if(!all&&!date)return;g.fillRect(12,28,216,207,BG);if(all)header(g,"КАЛЕНДАРЬ",c.accent,s);if(!synced){center(g,body,120,126,"Ожидание времени",MUTED);return;}
    static const char* months[]={"Январь","Февраль","Март","Апрель","Май","Июнь","Июль","Август","Сентябрь","Октябрь","Ноябрь","Декабрь"};static const uint8_t days[]={31,28,31,30,31,30,31,31,30,31,30,31};static const char* week[]={"ПН","ВТ","СР","ЧТ","ПТ","СБ","ВС"};
    int y=t.tm_year+1900,m=std::max(0,std::min(11,t.tm_mon));char title[40];snprintf(title,sizeof title,"%s %d",months[m],y);center(g,bold,120,48,title,WHITE,BG,216);
    for(int i=0;i<7;i++)center(g,small,27+i*31,65,week[i],i>=5?c.accent:MUTED,BG,28);rule(g,12,70,216);
    int first=(int(civil(y,m+1,1))+3)%7;if(first<0)first+=7;int last=days[m]+(m==1&&y%4==0&&(y%100!=0||y%400==0));int ty=0,tm=0,td=0;sscanf(s.countdownDate.c_str(),"%d-%d-%d",&ty,&tm,&td);
    for(int d=1;d<=last;++d){int cell=first+d-1,x=27+(cell%7)*31,base=88+(cell/7)*23;bool current=d==t.tm_mday,target=ty==y&&tm==m+1&&td==d;char num[4];snprintf(num,sizeof num,"%d",d);if(current)g.fillRoundRect(x-13,base-15,26,20,5,c.accent);else if(target)g.drawRoundRect(x-13,base-15,26,20,5,c.accent);center(g,body,x,base,num,current?BG:((cell%7)>=5?MUTED:WHITE),current?c.accent:BG,28);}
    if(s.showDate){char d[48];dateText(s,t,true,d,sizeof d);center(g,small,120,229,d,MUTED);}
}
const char* widgetLabel(WidgetKind kind){switch(kind){case WidgetKind::Clock:return "ЧАСЫ";case WidgetKind::Date:return "ДАТА";case WidgetKind::Weather:return "ПОГОДА";case WidgetKind::Timer:return "ТАЙМЕР";case WidgetKind::Countdown:return "ОТСЧЁТ";case WidgetKind::Label:return "ЗАМЕТКА";case WidgetKind::Forecast:return "ПРОГНОЗ";case WidgetKind::World:return "МИРОВОЕ";case WidgetKind::Humidity:return "ВЛАЖНОСТЬ";case WidgetKind::Wind:return "ВЕТЕР";case WidgetKind::Pressure:return "ДАВЛЕНИЕ";case WidgetKind::UV:return "УФ-ИНДЕКС";case WidgetKind::Sun:return "СОЛНЦЕ";case WidgetKind::Rain:return "ОСАДКИ";case WidgetKind::Metric:return "ДАННЫЕ";case WidgetKind::Event:return "СОБЫТИЕ";case WidgetKind::Notification:return "УВЕДОМЛЕНИЕ";default:return "";}}
void widgetWrapped(Arduino_GFX& g,int cx,int y,const char* value,uint16_t fg,int rows=3,int available=94){
    if(!value||!*value)value="Нет данных";const char* p=value;
    for(int row=0;row<rows&&*p;++row){while(*p==' ')++p;if(!*p)break;char line[72];size_t n=0,lastBreak=0;const char* breakP=nullptr;int width=0;
        while(*p){const char* start=p;auto gl=glyph(small,nextCode(p));size_t b=p-start;if(width+gl.advance>available-4||n+b+4>sizeof line){p=start;break;}
            if(*start==' '){lastBreak=n;breakP=p;}memcpy(line+n,start,b);n+=b;width+=gl.advance;}
        if(*p&&breakP&&lastBreak&&row<rows-1){p=breakP;n=lastBreak;}
        if(!n)break;if(row==rows-1&&*p){if(n+3<sizeof line){memcpy(line+n,"...",3);n+=3;}}line[n]=0;center(g,small,cx,y+row*14,line,fg,CARD,available);
    }
}
void widgetNumber(Arduino_GFX& g,const Settings& s,int cx,int base,const char* value,uint16_t col,int available=92,const Font& requested=medium){
    bool digital=s.clockFont=="digital"&&strspn(value,"0123456789:-")==strlen(value);
    if(digital){int raw=&requested==&medium?23:&requested==&main?39:55;int h=scaleRound(raw,s.clockScale);while(segStringWidth(h,value)>available&&h>12)--h;segString(g,cx-segStringWidth(h,value)/2,base,h,value,col,CARD);return;}
    const Font& f=selectedFont(s,requested);int scale=fittedScale(f,value,s.clockScale,available);scaledCenter(g,f,cx,base,value,col,CARD,scale,available);
}
bool weatherWidget(WidgetKind kind){return kind==WidgetKind::Weather||kind==WidgetKind::Forecast||kind==WidgetKind::Humidity||kind==WidgetKind::Wind||kind==WidgetKind::Pressure||kind==WidgetKind::UV||kind==WidgetKind::Sun||kind==WidgetKind::Rain;}
void widgetTime(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const Colors& c,int cx,int base,int available=92,const Font& requested=medium){char h[3],m[3],buf[16];twoDigit(h,hourValue(s,t),synced);twoDigit(m,t.tm_min,synced);snprintf(buf,sizeof buf,"%s:%s",h,m);widgetNumber(g,s,cx,base,buf,c.hour,available,requested);if(s.showSeconds){char sec[20];if(synced)snprintf(sec,sizeof sec,"%02d СЕК %s",t.tm_sec,meridiem(s,t,true));else snprintf(sec,sizeof sec,"-- СЕК");center(g,small,cx,base+17,sec,c.second,CARD,available);}}
void widgetTile(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const WeatherData& w,const Colors& c,const SmartTools::Snapshot& tool,const IntegrationView& integration,int i,WidgetKind kind,bool all){
    if(kind==WidgetKind::Empty)return;const WidgetRect r=s.layout.rect(static_cast<size_t>(i));if(!r.valid())return;
    // Legacy 2x2 geometry maps to the original 105x90 pixel tiles exactly.
    const int px=12+int(r.x)*111/2,py=34+int(r.y)*49;
    const int pw=(int(r.x+r.w)*111/2)-(int(r.x)*111/2)-6,ph=int(r.h)*49-8;
    const int cx=px+pw/2,x=px+(pw-105)/2,y=py+(ph-90)/2;
    const bool wide=pw>=160;const int available=pw-13;
    const int base=y+51+(wide?8+(ph>=139?12:0):0);const Font& numeric=wide?(ph>=139?bigFont(s):main):medium;
    if(all)card(g,px,py,pw,ph,8);else g.fillRect(px+6,py+4,pw-12,ph-12,CARD);char heading[48];snprintf(heading,sizeof heading,"%s%s",weatherWidget(kind)&&w.stale?"КЭШ · ":"",widgetLabel(kind));center(g,small,cx,py+16,heading,MUTED,CARD,pw-8);
    char buf[64];const auto& ex=w.extra;
    switch(kind){
      case WidgetKind::Clock:widgetTime(g,s,t,synced,c,cx,base,available,numeric);break;
      case WidgetKind::Date:{char d[40];dateText(s,t,synced,d,sizeof d);center(g,wide?bold:body,cx,y+47,d,WHITE,CARD,pw-9);if(synced)center(g,small,cx,y+66,weekdayFull(t.tm_wday),c.accent,CARD,pw-9);break;}
      case WidgetKind::Weather:{temperature(buf,sizeof buf,w.temp,s.celsius,w.available);
        if(wide){const int tempBase=y+58;if(s.showWeatherIcon){int room=pw-76;int sc=fittedScale(main,buf,100,room);scaledText(g,main,px+12,tempBase,buf,WHITE,CARD,sc,room);weatherIcon(g,px+pw-38,y+42,21,w.code,c.accent,CARD,w.available);}else center(g,main,cx,tempBase,buf,WHITE,CARD,pw-11);}
        else if(s.showWeatherIcon){scaledText(g,medium,x+8,y+50,buf,WHITE,CARD,fittedScale(medium,buf,100,61),62);weatherIcon(g,x+83,y+41,13,w.code,c.accent,CARD,w.available);}else center(g,medium,cx,y+50,buf,WHITE,CARD,94);
        char cache[96];center(g,small,cx,y+(wide?77:69),weatherDescription(w,cache,sizeof cache,true),MUTED,CARD,pw-11);break;}
      case WidgetKind::Timer:formatToolTime(tool,buf,sizeof buf);widgetNumber(g,s,cx,base,buf,c.second,available,numeric);center(g,small,cx,base+18,tool.state==CountdownTimer::State::Idle?"ГОТОВ":toolLabel(tool),MUTED,CARD,94);break;
      case WidgetKind::Countdown:{int yy=0,mm=0,dd=0;bool valid=synced&&Settings::validDate(s.countdownDate.c_str())&&sscanf(s.countdownDate.c_str(),"%d-%d-%d",&yy,&mm,&dd)==3;if(valid)snprintf(buf,sizeof buf,"%ld",static_cast<long>(civil(yy,mm,dd)-civil(t.tm_year+1900,t.tm_mon+1,t.tm_mday)));else snprintf(buf,sizeof buf,"--");widgetNumber(g,s,cx,base,buf,c.hour,available,numeric);center(g,small,cx,base+18,s.countdownLabel.c_str(),MUTED,CARD,96);break;}
      case WidgetKind::Label:widgetWrapped(g,cx,ph>=139?py+43:y+42,s.layout.title,WHITE,ph>=139?6:3,pw-11);break;
      case WidgetKind::Forecast:for(int k=0;k<3;++k){char hi[18],lo[18];bool ok=w.available&&k<w.forecastCount;temperature(hi,sizeof hi,ok?w.forecast[k].temp:0,s.celsius,ok);temperature(lo,sizeof lo,ok?w.forecast[k].minTemp:0,s.celsius,ok);snprintf(buf,sizeof buf,"%s %s/%s",ok?w.forecast[k].day.c_str():"--",lo,hi);center(g,small,cx,y+34+k*15,buf,w.stale?MUTED:WHITE,CARD,95);}break;
      case WidgetKind::World:{struct tm remote{};bool valid=worldTime(s,t,synced,w,remote);widgetTime(g,s,remote,valid,c,cx,wide?base-4:y+47,available,numeric);center(g,small,cx,wide?base+25:y+76,s.worldLabel.c_str(),MUTED,CARD,pw-11);break;}
      case WidgetKind::Humidity:if(w.available&&s.showHumidity)snprintf(buf,sizeof buf,"%d",w.humidity);else snprintf(buf,sizeof buf,"--");widgetNumber(g,s,cx,base,buf,c.accent,available,numeric);center(g,small,cx,base+18,w.stale?"% · Кэш":"%",MUTED,CARD,94);break;
      case WidgetKind::Wind:if(ex.windTenths!=65535)snprintf(buf,sizeof buf,"%u.%u",ex.windTenths/10,ex.windTenths%10);else snprintf(buf,sizeof buf,"--");widgetNumber(g,s,cx,base,buf,WHITE,available,numeric);center(g,small,cx,base+18,"км/ч",MUTED,CARD,94);break;
      case WidgetKind::Pressure:if(ex.pressureTenths!=65535)snprintf(buf,sizeof buf,"%u",(ex.pressureTenths+5)/10);else snprintf(buf,sizeof buf,"--");widgetNumber(g,s,cx,base,buf,WHITE,available,numeric);center(g,small,cx,base+18,"гПа",MUTED,CARD,94);break;
      case WidgetKind::UV:if(ex.uvTenths!=255)snprintf(buf,sizeof buf,"%u.%u",ex.uvTenths/10,ex.uvTenths%10);else snprintf(buf,sizeof buf,"--");widgetNumber(g,s,cx,base,buf,WHITE,available,numeric);center(g,small,cx,base+18,"Ультрафиолет",MUTED,CARD,94);break;
      case WidgetKind::Sun:{char a[12],b[12];if(ex.sunrise<1440)snprintf(a,sizeof a,"%02u:%02u",ex.sunrise/60,ex.sunrise%60);else snprintf(a,sizeof a,"--:--");if(ex.sunset<1440)snprintf(b,sizeof b,"%02u:%02u",ex.sunset/60,ex.sunset%60);else snprintf(b,sizeof b,"--:--");snprintf(buf,sizeof buf,"Восход %s",a);center(g,small,cx,y+42,buf,AMBER,CARD,94);snprintf(buf,sizeof buf,"Закат %s",b);center(g,small,cx,y+64,buf,MUTED,CARD,94);break;}
      case WidgetKind::Rain:{if(!ex.precipCount){center(g,small,cx,y+49,"Нет данных",MUTED,CARD,94);break;}int step=(pw-20)/12,graphHeight=ph-54,graphBottom=py+ph-25;for(int k=0;k<std::min(12,int(ex.precipCount));++k){int h=std::max(1,std::min(100,int(ex.precip[k]))*graphHeight/100);g.fillRect(px+10+k*step,graphBottom-h,step-2,h,c.accent);}center(g,small,cx,py+ph-11,"12 часов",MUTED,CARD,pw-11);break;}
      case WidgetKind::Metric:widgetWrapped(g,cx,y+39,integration.metricLabel,MUTED,1,pw-11);widgetWrapped(g,cx,y+55,integration.metricValue,WHITE,2,pw-11);break;
      case WidgetKind::Event:widgetWrapped(g,cx,y+38,integration.eventTitle,WHITE,2,pw-11);if(integration.eventAt){int offset=s.timezoneAuto&&w.timezoneAvailable?w.timezoneMinutes:s.timezone;time_t stamp=(time_t)(int64_t(integration.eventAt)+offset*60);struct tm event{};if(gmtime_r(&stamp,&event)){snprintf(buf,sizeof buf,"%02d:%02d",event.tm_hour,event.tm_min);center(g,small,cx,y+75,buf,c.accent,CARD,94);}}break;
      case WidgetKind::Notification:widgetWrapped(g,cx,ph>=139?py+36:y+36,integration.notification,WHITE,ph>=139?7:3,pw-11);break;
      default:break;
    }
}
void widgetsFace(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const WeatherData& w,const Colors& c,const SmartTools::Snapshot& tool,const IntegrationView& integration,bool all,bool min,bool sec,bool date,bool weather,bool toolChanged,bool integrationChanged){
    const char* titleEnd=static_cast<const char*>(memchr(s.layout.title,0,sizeof s.layout.title));const bool titleValid=titleEnd&&WidgetLayout::validTitle(s.layout.title,size_t(titleEnd-s.layout.title));
    if(all){text(g,small,12,17,titleValid&&s.layout.title[0]?s.layout.title:"МОЙ ЭКРАН",c.accent,BG,216);rule(g,12,25,216);}
    if(!titleValid||!s.layout.validRects()){if(all)center(g,body,120,125,"Проверьте размещение",MUTED,BG,216);return;}
    for(int i=0;i<4;i++){auto kind=s.layout.slots[i];bool changed=all;
        switch(kind){case WidgetKind::Clock:case WidgetKind::World:changed|=min||(s.showSeconds&&sec)||weather;break;case WidgetKind::Date:case WidgetKind::Countdown:changed|=date;break;case WidgetKind::Timer:changed|=toolChanged;break;case WidgetKind::Metric:case WidgetKind::Event:case WidgetKind::Notification:changed|=integrationChanged;break;case WidgetKind::Weather:case WidgetKind::Forecast:case WidgetKind::Humidity:case WidgetKind::Wind:case WidgetKind::Pressure:case WidgetKind::UV:case WidgetKind::Sun:case WidgetKind::Rain:changed|=weather;break;default:break;}
        if(changed)widgetTile(g,s,t,synced,w,c,tool,integration,i,kind,all);
    }
}
void countdown(Arduino_GFX& g,const Settings& s,const struct tm& t,bool synced,const Colors& c,bool all,bool date){if(!all&&!date)return; if(all)header(g,"ОТСЧЁТ",c.accent,s);g.fillRect(12,28,216,202,BG);center(g,body,120,49,s.countdownLabel.c_str(),MUTED,BG,216);
    char result[24];const char* unit="ДНЕЙ ОСТАЛОСЬ";int y=0,m=0,d=0;bool valid=synced&&Settings::validDate(s.countdownDate.c_str())&&sscanf(s.countdownDate.c_str(),"%d-%d-%d",&y,&m,&d)==3;
    if(valid){int32_t diff=civil(y,m,d)-civil(t.tm_year+1900,t.tm_mon+1,t.tm_mday);long days=std::abs(static_cast<long>(diff));snprintf(result,sizeof result,"%ld",days);if(diff<0)unit="ДНЕЙ ПРОШЛО";else if(diff==0)unit="СЕГОДНЯ";}else {snprintf(result,sizeof result,"--");unit="ОЖИДАНИЕ ВРЕМЕНИ";}
    const Font& f=selectedFont(s,textWidth(bigFont(s),result,1000)<=216?bigFont(s):main);int scale=fittedScale(f,result,s.clockScale,216);if(s.clockFont=="digital"){int h=scaleRound(55,s.clockScale);while(segStringWidth(h,result)>216&&h>18)--h;segString(g,120-segStringWidth(h,result)/2,137,h,result,c.hour,BG);}else scaledCenter(g,f,120,137,result,c.hour,BG,scale,216);center(g,body,120,157,unit,c.accent,BG,216);card(g,12,181,216,45);text(g,small,22,195,"ЦЕЛЕВАЯ ДАТА",MUTED,CARD);right(g,body,218,216,s.countdownDate.c_str(),WHITE,CARD,180);}
void album(Arduino_GFX& g,const String& ip,uint16_t accent,const Settings& s){header(g,"ФОТОАЛЬБОМ",accent,s);g.drawRoundRect(82,60,76,58,9,BORDER);g.drawCircle(136,76,5,accent);g.drawLine(89,109,108,86,MUTED);g.drawLine(108,86,121,99,MUTED);g.drawLine(121,99,129,91,MUTED);g.drawLine(129,91,151,109,MUTED);center(g,bold,120,144,"Нет файлов",WHITE);center(g,small,120,163,"Загрузите фото или GIF",MUTED);if(ip.length())center(g,body,120,205,ip.c_str(),accent);}
} // namespace
void ClockFace::invalidate(){previous.valid=false;glintVisible=false;extraVisible=false;animSecond=-1;progressX=20;flipAnimating=false;}
void ClockFace::draw(const Settings& s,const struct tm& t,bool synced,const WeatherData& w,const String& ip,bool fullRedraw){
    Arduino_GFX* gfx=DisplayManager::getGfx();if(!gfx)return;Arduino_GFX& g=*gfx;uint32_t sig=settingsHash(s,ip);bool all=fullRedraw||!previous.valid||sig!=previous.settingsHash||synced!=previous.synced;
    auto& p=previous.previous;bool date=synced&&(t.tm_year!=p.tm_year||t.tm_yday!=p.tm_yday||t.tm_mday!=p.tm_mday||t.tm_mon!=p.tm_mon||t.tm_wday!=p.tm_wday);bool min=synced&&(date||t.tm_hour!=p.tm_hour||t.tm_min!=p.tm_min);bool sec=synced&&(min||t.tm_sec!=p.tm_sec);bool weather=w.generation!=previous.weatherGeneration;const bool toolsRelevant=s.theme=="timer"||s.theme=="widgets";SmartTools::Snapshot tool=toolsRelevant?SmartTools::snapshot(millis()):SmartTools::Snapshot{};uint32_t timerRemaining=toolsRelevant?tool.seconds:UINT32_MAX;uint32_t timerGen=toolsRelevant?toolsGeneration(tool):0;bool timerChanged=toolsRelevant&&(timerRemaining!=previous.timerRemaining||timerGen!=previous.timerGeneration);const bool widgets=s.theme=="widgets";const IntegrationView* integration=widgets?&Integrations::view(millis()):nullptr;bool integrationChanged=integration&&integration->generation!=previous.integrationGeneration;
    if(!all&&!date&&!min&&!sec&&!weather&&!timerChanged&&!integrationChanged)return;Colors c=colors(s);if(all){applyStyle(s);g.fillScreen(BG);glintVisible=false;extraVisible=false;animSecond=-1;progressX=20;flipAnimating=false;}
    if(s.theme=="album"){if(all)album(g,ip,c.accent,s);}else if(s.theme=="clock1")timeStyle1(g,s,t,synced,c,all,min,sec,date);else if(s.theme=="clock2")timeStyle2(g,s,t,synced,c,all,min,sec,date);else if(s.theme=="clock3")timeStyle3(g,s,t,synced,c,all,min,sec,date);else if(s.theme=="countdown")countdown(g,s,t,synced,c,all,date);else if(s.theme=="simple")simpleWeather(g,s,t,synced,w,c,all,min,sec,date,weather);else if(s.theme=="orbit")orbitFace(g,s,t,synced,c,all,min,sec,date);else if(s.theme=="minimal")minimalFace(g,s,t,synced,c,all,min,sec,date);else if(s.theme=="dynamic")dynamicFace(g,s,t,synced,w,c,all,min,sec,date,weather);else if(s.theme=="timer")timerFace(g,s,c,all,timerChanged,tool);else if(s.theme=="flip")flipFace(g,s,t,synced,c,all,min,sec,date);else if(s.theme=="world")worldFace(g,s,t,synced,w,c,all,min,sec,date,weather);else if(s.theme=="calendar")calendarFace(g,s,t,synced,c,all,date);else if(s.theme=="widgets")widgetsFace(g,s,t,synced,w,c,tool,*integration,all,min,sec,date,weather,timerChanged,integrationChanged);else timeWeather(g,s,t,synced,w,c,all,min,sec,date,weather);
    previous.valid=true;previous.settingsHash=sig;previous.weatherGeneration=w.generation;previous.timerRemaining=timerRemaining;previous.timerGeneration=timerGen;previous.integrationGeneration=integration?integration->generation:0;previous.previous=t;previous.synced=synced;
}
void ClockFace::animate(const Settings& s,const WeatherData& w,uint32_t now){
    if(!previous.valid||!s.animationEnabled||uint32_t(now-glintLast)<(s.animationSpeed==1?250u:s.animationSpeed==3?83u:125u))return;
    if(s.theme=="flip"&&flipAnimating){auto* display=DisplayManager::getGfx();if(!display)return;glintLast=now;uint32_t elapsed=now-flipStarted;flipPaint(*display,s,colors(s),elapsed);if(elapsed>=500)flipAnimating=false;return;}
    bool builtInWeather=s.theme=="weather"&&w.available&&s.showWeatherIcon&&!s.weatherMedia.length();bool dynamic=s.theme=="dynamic"&&w.available&&s.showWeatherIcon;bool orbit=s.theme=="orbit"&&previous.synced&&s.showSeconds;bool minimal=s.theme=="minimal"&&previous.synced&&s.showSeconds;
    if(!builtInWeather&&!dynamic&&!orbit&&!minimal)return;glintLast=now;
    auto* gfx=DisplayManager::getGfx();if(!gfx)return;auto& g=*gfx;Colors c=colors(s);
    int sec=previous.previous.tm_sec;if(animSecond!=sec){animSecond=sec;animEpoch=now;}
    double seconds=std::max(0,std::min(sec,59))+(std::min(uint32_t(999),uint32_t(now-animEpoch))/1000.0);
    if(minimal){int x=20+static_cast<int>(seconds*200/60.0);if(x<progressX)g.fillRect(x,198,progressX-x,2,BORDER);else if(x>progressX)g.fillRect(progressX,198,x-progressX,2,c.accent);progressX=x;return;}
    int x,y;int rad=2;uint16_t bg=builtInWeather?CARD:BG;
    uint32_t period=dynamic?(s.animationSpeed==1?12000u:s.animationSpeed==3?4000u:8000u):(s.animationSpeed==1?18000u:s.animationSpeed==3?6000u:12000u);if(orbit){point(120,119,89,seconds/60.0,x,y);rad=3;}else if(dynamic){point(120,111,42,(now%period)/double(period),x,y);rad=3;}else{double phase=(now%period)/double(period);if(s.showHumidity)phase=.25+.5*(phase<.5?phase*2:(1.-phase)*2);point(184,124,34,phase,x,y);}
    if(glintVisible&&x==glintX&&y==glintY)return;
    if(glintVisible)g.fillRect(glintX-rad-1,glintY-rad-1,2*rad+3,2*rad+3,bg);
    if(extraVisible)g.fillRect(extraX-3,extraY-3,7,7,bg);
    aaDot(g,x,y,rad,blend(bg,c.accent,11),bg);glintX=x;glintY=y;glintVisible=true;
    if(dynamic){point(120,111,42,(now%period)/double(period)+0.20,extraX,extraY);aaDot(g,extraX,extraY,2,blend(bg,c.accent,6),bg);extraVisible=true;}else extraVisible=false;
}
void ClockFace::drawWelcome(const String& ip){
    auto* gfx=DisplayManager::getGfx();if(!gfx)return;auto& g=*gfx;invalidate();resetStyle();g.fillScreen(BG);uint16_t accent=rgb(115,166,255);
    // A compact geometric cube logo without an image allocation.
    const int xy[][2]={{120,45},{149,61},{149,94},{120,111},{91,94},{91,61},{120,78}};
    for(int i=0;i<6;++i)g.drawLine(xy[i][0],xy[i][1],xy[(i+1)%6][0],xy[(i+1)%6][1],accent);
    for(int i: {1,3,5})g.drawLine(xy[i][0],xy[i][1],xy[6][0],xy[6][1],accent);
    center(g,bold,120,143,"xCodeOn",WHITE);center(g,small,120,161,"ПОДКЛЮЧЕНО",GREEN);
    center(g,body,120,190,ip.c_str(),MUTED);g.fillRoundRect(87,211,66,2,1,BORDER);g.fillRoundRect(104,211,32,2,1,accent);
}
void ClockFace::drawSetup(const String& ip,const String& ssid,const String& apPassword){
    auto* gfx=DisplayManager::getGfx();if(!gfx)return;auto& g=*gfx;invalidate();resetStyle();g.fillScreen(BG);uint16_t accent=rgb(115,166,255);setupHeader(g,"НАСТРОЙКА",accent);center(g,bold,120,46,"Подключите Wi-Fi",WHITE);center(g,small,120,62,ssid.c_str(),MUTED);center(g,body,120,85,ip.c_str(),accent);
    card(g,12,96,216,49);text(g,small,22,111,"ПАРОЛЬ WI-FI",MUTED,CARD);center(g,body,120,135,apPassword.c_str(),WHITE,CARD,196);
    card(g,12,153,216,69);center(g,small,120,171,"ОТКРОЙТЕ В БРАУЗЕРЕ",MUTED,CARD,196);
    center(g,body,120,202,ip.c_str(),WHITE,CARD,196);
}
