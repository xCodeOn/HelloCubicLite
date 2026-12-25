// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/Gif.h"
#include "display/DisplayManager.h"
#include <iostream>
#include <fstream>
#include <cstdlib>
uint32_t fakeMillis=0;
FakeFS LittleFS;
Arduino_TFT tft;
int main(int argc,char**argv){
 if(argc!=4)return 2;
 const unsigned frames=std::strtoul(argv[2],nullptr,10);
 Gif g;g.setViewport(0,0,240,240,0);g.setLoopEnabled(true);
 if(!g.playOne(argv[1]))return 3;
 // Test complete loop and first frame of the next cycle, holding exactly the
 // decoded framebuffer for independent reference comparison.
 std::ofstream out(argv[3],std::ios::binary);
 for(unsigned i=0;i<=frames;i++){
  const auto writes=tft.writes;
  // Time advances beyond any ordinary frame delay, but no frame skipping.
  g.update();if(!g.isPlaying()||tft.writes==writes){std::cerr<<"stalled frame "<<i<<"\n";return 4;}
  out.write(reinterpret_cast<const char*>(tft.pixels.data()),tft.pixels.size()*sizeof(uint16_t));if(!out)return 5;
  fakeMillis+=1000;
 }
 g.stop();if(g.hasDecoder())return 6;
 std::cout<<frames+1<<" emitted frames; "<<tft.clears<<" rectangle clears, "<<tft.windows<<" address windows, "<<tft.writes<<" scanline writes\n";
}
