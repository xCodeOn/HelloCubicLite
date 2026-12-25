// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/Gif.h"
#include "display/DisplayManager.h"
#include <iostream>
#include <fstream>
#include <string>
uint32_t fakeMillis=0;
FakeFS LittleFS;
Arduino_TFT tft;
int main(int argc,char**argv){
 if(argc!=3)return 2;
 Gif g;g.setViewport(0,0,240,240,0);g.setLoopEnabled(false);
 if(!g.playOne(argv[1]))return 3;
 for(int i=0;i<3;i++){g.update();if(!g.isPlaying())return 4;
  std::ofstream out(std::string(argv[2])+"-"+std::to_string(i)+".rgb565",std::ios::binary);
  out.write(reinterpret_cast<const char*>(tft.pixels.data()),tft.pixels.size()*sizeof(uint16_t));if(!out)return 5;
  fakeMillis+=100;
 }
 g.stop();return g.hasDecoder()||tft.clears!=0||tft.windows!=3?6:0;
}
