// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/Gif.h"
#include "display/DisplayManager.h"
#include <iostream>
#include <fstream>
#include <string>
uint32_t fakeMillis=0;
FakeFS LittleFS;
Arduino_TFT tft;
static int passed=0,failed=0;
static void check(bool v,const char* msg){if(v)++passed;else{++failed;std::cerr<<"FAIL "<<msg<<"\n";}}
int main(int argc,char** argv){
 if(argc!=2)return 2;
 const std::string root=argv[1];
 Gif g;
 constexpr uint16_t backdrop=0x10C4,sentinel=0xFAE0,orange=0xFB65;
 tft.pixels.fill(sentinel);
 g.setViewport(144,84,80,80,backdrop);
 g.setLoopEnabled(false);
 check(g.playOne(root+"/animate.gif"),"start animated GIF");
 check(g.isPlaying(),"active");
 g.update();
 check(tft.pixels[(84+12)*240+144+8]==orange,"first frame orange");
 check(tft.pixels[(84+40)*240+144+20]==backdrop,"first frame transparent pixel retains backdrop");
 check(tft.pixels[83*240+144]==sentinel&&tft.pixels[164*240+144]==sentinel,"outside viewport unchanged");
 const auto writes=tft.writes;
 fakeMillis=69;g.update();check(writes==tft.writes,"first delay nonblocking");
 fakeMillis=70;g.update();
 check(tft.pixels[(84+12)*240+144+8]==backdrop,"disposal-2 previous area cleared");
 check(tft.pixels[(84+12)*240+144+16]==orange,"second frame visible");
 fakeMillis=150;g.update();
 check(tft.pixels[(84+12)*240+144+24]==orange,"third frame visible");
 check(g.isPlaying(),"last frame retained");
 fakeMillis=239;g.update();check(g.isPlaying(),"last frame retained until delay expires");
 fakeMillis=240;g.update();check(!g.isPlaying(),"one-shot completion");
 check(!g.hasDecoder(),"one-shot releases heavy decoder");
 fakeMillis=1000;g.setLoopEnabled(true);
 check(g.playOne(root+"/animate.gif")&&g.hasDecoder(),"animated decoder retained while needed");
 g.update();const auto pixelsBefore=tft.pixels;
 const auto writesBefore=tft.writes;
 g.suspendDecoder();
 check(g.isPlaying()&&!g.hasDecoder(),"JPEG lease reclaims GIF heap without stopping logical playback");
 check(tft.pixels==pixelsBefore&&writesBefore==tft.writes,"suspend keeps current image exactly");
 fakeMillis=1069;g.update();
 check(!g.hasDecoder()&&tft.writes==writesBefore,"no GIF allocation before deferred next frame");
 fakeMillis=1070;g.update();
 check(g.isPlaying()&&g.hasDecoder()&&tft.writes>writesBefore,"GIF reopens from first frame on regular update");
 check(tft.pixels[(84+12)*240+144+8]==orange,"resumed first frame pixels");
 g.stop();check(!g.isPlaying()&&!g.hasDecoder(),"suspended/reopened state can stop safely");

 g.setLoopEnabled(true);fakeMillis=0xfffffff0;
 check(g.playOne(root+"/single.gif"),"start still GIF loop");
 g.update();check(!g.hasDecoder(),"still GIF immediately releases workspace");const auto stillWrites=tft.writes;fakeMillis+=100;g.update();
 check(stillWrites==tft.writes,"still GIF loop avoids repaint");
 check(g.isPlaying(),"loop remains active through millis wrap");
 g.stop();check(!g.isPlaying(),"manual stop");
 // Model a slow LCD: each row consumes simulated time, without
 // touching host wall clock. A late frame incurs only one ms, not ten.
 fakeMillis=2000;tft.writeCostMs=2;
 g.setViewport(144,84,80,80,backdrop);g.setLoopEnabled(true);
 check(g.playOne(root+"/animate.gif"),"slow LCD opens");
 g.update();const auto afterSlow=fakeMillis;
 check(afterSlow>2070&&g.metrics().renderMs()>70,"slow render detected");
 const auto slowWrites=tft.writes;
 g.update();check(tft.writes==slowWrites,"no busy catch-up at same tick");
 fakeMillis=afterSlow+1;g.update();
 check(tft.writes>slowWrites,"next late frame resumes after 1 ms");
 check(g.metrics().fps10()>0&&g.metrics().targetFps10()==125,"runtime and nominal FPS measured");
 g.suspendDecoder();check(g.metrics().suspensions==1,"suspension metric increments");
 g.stop();tft.writeCostMs=0;
 GifMetrics metrics;metrics.record(0xfffffff0u,4u,40u);
 metrics.record(24u,44u,40u);
 check(metrics.renderMs()==20&&metrics.fps10()==250&&metrics.targetFps10()==250,"metrics across millis wrap");
 std::cout<<passed<<" PASS / "<<failed<<" FAIL\n";
 return failed?1:0;
}
