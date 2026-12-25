// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../src/display/ClockFace.cpp"
#include <cassert>
#include <iostream>
#include <limits>
static Arduino_GFX screen;
Arduino_GFX* DisplayManager::getGfx(){return &screen;}
static IntegrationView emptyIntegration{};
const IntegrationView& Integrations::view(uint32_t){return emptyIntegration;}
bool Settings::validDate(const char*){return false;}
int main(){Settings s;WeatherData w;struct tm t{};t.tm_year=126;t.tm_mon=11;t.tm_mday=25;t.tm_wday=5;t.tm_yday=358;t.tm_hour=15;t.tm_min=42;t.tm_sec=18;w.available=true;w.generation=1;std::string longCity;for(int i=0;i<50;++i)longCity+="Санкт-Петербург";w.city=longCity;w.description=longCity+"\xD0";w.status=longCity+"\xF0\x80";w.temp=std::nanf("");w.humidity=INT32_MAX;w.code=INT32_MAX;w.forecastCount=255;w.stale=true;
for(auto& f:w.forecast){f.day=std::string(500,'W');f.temp=std::numeric_limits<float>::infinity();f.minTemp=-1000000;f.code=INT32_MIN;}
for(const char* face:{"weather","simple","dynamic","widgets"})for(int icon=0;icon<2;icon++)for(int hum=0;hum<2;hum++){s.theme=face;s.showWeatherIcon=icon;s.showHumidity=hum;ClockFace::draw(s,t,true,w,"",true);w.generation++;t.tm_sec++;ClockFace::draw(s,t,true,w,"",false);auto a=screen.image;ClockFace::draw(s,t,true,w,"",true);assert(a==screen.image);}
w.available=false;w.generation++;for(const char* face:{"weather","simple","dynamic","widgets"}){s.theme=face;ClockFace::draw(s,t,false,w,"",true);}
w.available=true;w.generation++;s.theme="widgets";s.layout.slots[0]=WidgetKind::Rain;for(int i=1;i<4;i++)s.layout.slots[i]=WidgetKind::Empty;WidgetRect rects[]={{0,0,4,4},{0,0,2,2},{0,0,2,2},{0,0,2,2}};assert(s.layout.setRects(rects,4));w.extra.precipCount=255;for(auto& p:w.extra.precip)p=255;
ClockFace::draw(s,t,true,w,"",true);const auto clipped=screen.clipped;std::cout<<"Clipped pixels after malformed precipitation: "<<clipped<<std::endl;assert(!clipped);
// Nonterminated layout title must be rejected before either hashing or text.
memset(s.layout.title,'A',sizeof s.layout.title);ClockFace::draw(s,t,true,w,"",true);auto invalid=screen.image;s.layout.setTitle("OK",2);ClockFace::draw(s,t,true,w,"",true);assert(invalid!=screen.image);std::cout<<"PASS malformed weather and layout defensive checks\n";
}
