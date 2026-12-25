// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/Gif.h"
#include "display/DisplayManager.h"
#include <fstream>
#include <iostream>
uint32_t fakeMillis=0;
FakeFS LittleFS;
Arduino_TFT tft;
int main(int argc,char**argv){
 if(argc!=3)return 1;
 Gif g;g.setViewport(0,0,240,240,0);if(!g.playOne(argv[1]))return 2;g.update();
 std::ofstream out(argv[2],std::ios::binary);out.write(reinterpret_cast<const char*>(tft.pixels.data()),tft.pixels.size()*2);
 std::cout<<tft.windows<<" windows for interlaced fixture\n";return !out||tft.windows!=240;
}
