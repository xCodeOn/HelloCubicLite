// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/MediaManager.h"
#include "display/DisplayManager.h"
#include <TJpg_Decoder.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include <iterator>
#include <string>
uint32_t fakeMillis=0;
size_t fakeHeap=40000,fakeLargest=40000;
size_t fakeIramHeap=19200,fakeIramLargest=19200;
FakeESP ESP;
unsigned peakOpenHandles=0,yields=0,openHandles=0,fileOpens=0,dirScans=0,dirEntries=0,jpegDecodes=0,jpegOverlap=0,jpegAllocationFaults=0;
FakeFS LittleFS;
Arduino_TFT tft;
FakeJpeg TJpgDec;
static int ok=0,bad=0;
static void check(bool b,const char* m){if(b)++ok;else{++bad;std::cerr<<"FAIL "<<m<<"\n";}}
int main(int argc,char** argv){
 if(argc!=2)return 2;
 const std::filesystem::path fixtures=argv[1];
 LittleFS.root=fixtures/"manager-fs";
 std::filesystem::create_directories(LittleFS.root/"gif");
 std::filesystem::create_directories(LittleFS.root/"gifs");
 auto copy=[&](const char* a,const char* b){std::filesystem::copy_file(fixtures/a,LittleFS.root/"gif"/b,std::filesystem::copy_options::overwrite_existing);};
 MediaManager::begin();
 Settings s;s.theme="album";
 for(unsigned i=0;i<64;i++){char n[16];snprintf(n,sizeof n,"bad%02u.jpg",i);std::ofstream(LittleFS.root/"gif"/n)<<"broken";}
 auto beforeScans=dirScans,beforeOpens=fileOpens;
 MediaManager::update(s);
 const unsigned firstScans=dirScans-beforeScans,firstChecks=fileOpens-beforeOpens;
 check(!MediaManager::active()&&firstScans==2&&firstChecks==1,"one candidate per update with 64 broken files");
 auto after=dirScans;fakeMillis=119;MediaManager::update(s);
 check(dirScans==after,"failure gap gives network loop opportunity");
 fakeMillis=120;MediaManager::update(s);check(dirScans==after+2,"next candidate only after gap");
 for(unsigned i=0;i<64;i++){char n[16];snprintf(n,sizeof n,"bad%02u.jpg",i);std::filesystem::remove(LittleFS.root/"gif"/n);}
 copy("rgb.jpg","photo.jpg");copy("gray.jpg","gray.jpg");copy("animate.gif","animate.gif");
 // Force actual TJpg decoder error while structural parser still accepts dimensions.
 std::ifstream input(fixtures/"rgb.jpg",std::ios::binary);
 std::vector<uint8_t> v(std::istreambuf_iterator<char>(input),{});
 for(size_t i=0;i+12<v.size();++i)if(v[i]==255&&v[i+1]==192){v[i+11]=0x33;break;}
 {std::ofstream out(LittleFS.root/"gif"/"bad.jpg",std::ios::binary);out.write(reinterpret_cast<char*>(v.data()),v.size());}
 MediaManager::stop();MediaManager::resetAlbum();s.theme="clock1";MediaManager::update(s);
 fakeMillis=1000;
 fakeHeap=19800;fakeLargest=16600;fakeIramHeap=16000;
 check(!MediaManager::play("animate.gif")&&MediaManager::lastMemoryPressure()&&openHandles==0,"low secondary heap fails without allocating or opening file");
 fakeIramHeap=19200;fakeIramLargest=16000;
 check(!MediaManager::play("animate.gif")&&MediaManager::lastMemoryPressure()&&openHandles==0,"fragmented secondary heap fails closed");
 fakeIramLargest=19200;
 check(MediaManager::play("animate.gif"),"manual GIF play actual manager");
 MediaManager::update(s);check(MediaManager::active()&&MediaManager::current()=="animate.gif"&&openHandles==1,"GIF active file handle");
 // Model ordinary short portal polls with constrained—but not emergency—heap.
 fakeHeap=7000;const auto firstPixels=tft.pixels;
 const unsigned beforePollOpens=fileOpens;
 for(unsigned i=0;i<1000;++i)MediaManager::suspendForNetworkPressure();
 check(openHandles==1&&fileOpens==beforePollOpens&&tft.pixels==firstPixels,"1000 brief polls retain animated decoder with no reopen/flicker");
 fakeMillis=1070;MediaManager::update(s);
 constexpr uint16_t orange=0xFB65;
 check(tft.pixels[(80+12)*240+80+16]==orange&&tft.pixels[(80+12)*240+80+8]==0,"animation advances to second frame after brief polls instead of restarting");
 fakeHeap=40000;
 const auto previous=tft.pixels;
 check(MediaManager::validateDecode("/gif/photo.jpg",MediaValidation::Kind::Jpeg),"actual JPEG verification under active GIF");
 check(openHandles==0&&MediaManager::active()&&MediaManager::current()=="animate.gif","GIF workspace/file suspended, selection active");
 check(tft.pixels==previous&&jpegOverlap==0,"verification preserves every pixel, no concurrent decoder file");
 fakeMillis=1319;MediaManager::update(s);check(openHandles==0,"quiet gate preserves released heap");
 fakeMillis=1320;MediaManager::update(s);check(openHandles==1&&MediaManager::current()=="animate.gif","normal loop reopens GIF after quiet gate");
 fakeHeap=3000;MediaManager::suspendForNetworkPressure();
 check(openHandles==0&&MediaManager::current()=="animate.gif","emergency heap pressure only suspends decoder");
 fakeMillis+=250;fakeHeap=7000;fakeLargest=7000;MediaManager::update(s);
 check(openHandles==0&&MediaManager::active()&&MediaManager::current()=="animate.gif","low heap reopen defers, logical GIF remains active");
 fakeHeap=40000;fakeLargest=40000;fakeMillis+=999;MediaManager::update(s);
 check(openHandles==0,"low heap retry no rapid realloc");
 ++fakeMillis;MediaManager::update(s);
 check(openHandles==1,"reopens successfully after low heap recovery and retry");
 const auto beforeCorrupt=tft.pixels;
 MediaValidation::ImageInfo info;
 check(MediaManager::inspect("/gif/bad.jpg",MediaValidation::Kind::Jpeg,info),"malformed sampling remains structurally baseline");
 check(!MediaManager::play("bad.jpg")&&MediaManager::current()=="animate.gif"&&!MediaManager::lastMemoryPressure(),"explicit bad JPEG leaves current GIF selection");
 check(tft.pixels==beforeCorrupt&&openHandles==0,"bad JPEG never renders/deletes prior pixels");
 fakeMillis+=250;MediaManager::update(s);check(openHandles==1,"GIF recovers after failed JPEG");
 jpegAllocationFaults=1;
 check(!MediaManager::play("photo.jpg")&&MediaManager::current()=="animate.gif"&&MediaManager::lastMemoryPressure(),"JPEG allocation failure preserves existing selected GIF");
 fakeMillis+=250;MediaManager::update(s);check(openHandles==1,"GIF recovers after low memory validation");
 const unsigned beforeDecode=jpegDecodes;
 check(MediaManager::play("photo.jpg")&&MediaManager::current()=="photo.jpg","valid JPEG replaces GIF");
 check(jpegDecodes==beforeDecode+2&&jpegOverlap==0&&openHandles==0,"verification+render exact decoder, no overlap/leaked file");
 s.photoTransition="wipe";MediaManager::update(s);
 const unsigned beforeClear=tft.fullClears;
 check(MediaManager::play("gray.jpg")&&MediaManager::current()=="gray.jpg","actual JPEG wipe selection");
 check(tft.fullClears==beforeClear,"wipe retains previous LCD instead of clearing whole screen");
 auto wipePixels=tft.pixels;
 s.photoTransition="cut";MediaManager::update(s);
 check(MediaManager::play("gray.jpg")&&tft.pixels==wipePixels,"cut/wipe final RGB565 pixels identical");
 MediaManager::stop();MediaManager::resetAlbum();s.theme="weather";s.weatherMedia="animate.gif";fakeMillis+=300;
 MediaManager::update(s);MediaManager::updateWeather(s,true);
 check(MediaManager::currentWeather()=="animate.gif"&&openHandles==1,"actual weather GIF overlay");
 fakeHeap=7000;auto weatherBefore=tft.pixels;
 for(unsigned i=0;i<1000;++i)MediaManager::suspendForNetworkPressure();
 check(openHandles==1&&MediaManager::currentWeather()=="animate.gif"&&tft.pixels==weatherBefore,"brief panel polling retains weather overlay and pixels");
 fakeHeap=40000;
 MediaManager::suspendForTransfer();check(openHandles==0&&MediaManager::currentWeather()=="animate.gif","bulk transfer frees overlay handle, preserves pixels");
 fakeMillis+=100;MediaManager::updateWeather(s,false);
 check(openHandles==0,"overlay remains suspended during network quiet interval");
 fakeMillis+=150;MediaManager::updateWeather(s,false);
 check(openHandles==1&&MediaManager::currentWeather()=="animate.gif","overlay reopens after transfer");
 // Settings mutation and TLS paths repeatedly release the live weather GIF
 // before persistence/network work. The original source reopens after release.
 peakOpenHandles=openHandles;
 for(unsigned i=0;i<200;++i){
   const auto before=tft.pixels;
   MediaManager::suspendForTransfer();
   check(openHandles==0&&MediaManager::currentWeather()=="animate.gif"&&tft.pixels==before,"settings save lease releases decoder without clearing screen");
   fakeMillis+=250;MediaManager::updateWeather(s,false);
   check(openHandles==1&&MediaManager::currentWeather()=="animate.gif","weather resumes after rejected settings save");
   MediaManager::stop();MediaManager::resetAlbum();
   check(openHandles==0&&MediaManager::currentWeather().isEmpty(),"successful settings commit resets GIF before TLS");
   MediaManager::update(s);MediaManager::updateWeather(s,true);
   check(openHandles==1&&MediaManager::currentWeather()=="animate.gif","weather redraw after settings update");
   MediaManager::stopWeather();
   check(openHandles==0,"weather TLS path leaves no GIF file open");
   MediaManager::updateWeather(s,true);
 }
 check(peakOpenHandles==1,"single concurrent file handle across weather overlay save and TLS lifecycle");

 s.showWeatherIcon=false;MediaManager::updateWeather(s,false);
 check(openHandles==0&&MediaManager::currentWeather().isEmpty(),"hide overlay releases resources");
 MediaManager::stop();
 check(openHandles==0&&jpegOverlap==0,"all media handles reclaimed");
 std::cout<<ok<<" PASS / "<<bad<<" FAIL (actual MediaManager entry points + real native JPEG/GIF, mock FS/LCD)\n";
 std::cout<<"64-invalid-album baseline worst 64 candidate inspections and up to 128 directory scans per tick; measured candidate "<<firstChecks<<" and directory scans "<<firstScans<<" on first tick; network loop opportunity between failures\n";
 return bad?1:0;
}
