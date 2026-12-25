// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/MediaManager.h"
#include "display/Gif.h"
#include "display/DisplayManager.h"
#include "display/PhotoWipe.h"
#include "display/MediaRuntimePolicy.h"
#include <TJpg_Decoder.h>
#include <Logger.h>
#include <algorithm>
#include <cstring>

namespace {
using MediaValidation::Kind;
using MediaValidation::ImageInfo;
Gif gif;
String currentName, lastName, overlayName, failedOverlay;
bool showing=false, manual=false, suppressed=false, overlay=false;
bool albumMode=false, autoAlbum=true, wasAlbum=false;
uint32_t shownAt=0;
MediaRuntime::Retry albumRetry,overlayRetry;
MediaRuntime::TransferGate transferGate;
Kind currentKind=Kind::Invalid;
PhotoWipe photoWipe;
bool previousMediaPixels=false;
bool wipePhotos=false;
bool lastMem=false;

class FileReader {
    File& file;
    size_t cursor=0, base=0, available=0, length=0;
    uint8_t bytes[512];
 public:
    explicit FileReader(File& f):file(f), length(f.size()){}
    size_t size()const{return length;}
    size_t position()const{return cursor;}
    bool seek(size_t target){if(target>length)return false;cursor=target;return true;}
    bool skip(size_t n){return n<=length-cursor&&seek(cursor+n);}
    int byte() {
        if(cursor>=length)return -1;
        if(cursor<base||cursor>=base+available) {
            if(!file.seek(cursor,SeekSet))return -1;
            base=cursor;
            available=file.read(bytes,sizeof(bytes));
            yield();
            if(!available)return -1;
        }
        return bytes[cursor++-base];
    }
};

String baseName(const String& raw) {
    // openDir may return either the bare name or the absolute path.
    return raw.substring(raw.lastIndexOf('/')+1);
}
bool validName(const String& name) {return MediaValidation::filenameKind(name.c_str(),name.length())!=Kind::Invalid;}
bool drawBlock(int16_t x,int16_t y,uint16_t w,uint16_t h,uint16_t* pixels) {
    auto* g=DisplayManager::getGfx();
    if(!g||x<0||y<0||x+w>g->width()||y+h>g->height())return false;
    if(photoWipe.enterRow(y)){
        // Reveal at decoder speed. No sleeps, repeated decode or framebuffer;
        // every MCU still yields to Wi-Fi/watchdog after the SPI write.
        if(photoWipe.left>0)g->fillRect(0,y,photoWipe.left,h,LCD_BLACK);
        const int right=photoWipe.left+photoWipe.width;
        if(right<g->width())g->fillRect(right,y,g->width()-right,h,LCD_BLACK);
    }
    g->draw16bitRGBBitmap(x,y,pixels,w,h);
    yield();return true;
}
bool checkBlock(int16_t,int16_t,uint16_t,uint16_t,uint16_t*) {yield();return true;}
void release() {
    gif.stop();showing=false;manual=false;overlay=false;
    currentName="";overlayName="";currentKind=Kind::Invalid;
}
bool startImage(const String& name, bool userOverride, bool loop, bool preserveOnFailure=false) {
    const auto kind=MediaValidation::filenameKind(name.c_str(),name.length());
    const String path=MediaManager::pathFor(name);
    ImageInfo info;
    if(path.isEmpty()||!MediaManager::inspect(path,kind,info))return false;
    // Explicit JPEG selection: validate the entire compressed stream before
    // replacing any prior pixels/selection, reclaiming GIF heap first.
    if(preserveOnFailure&&kind==Kind::Jpeg&&!MediaManager::validateDecode(path,kind))return false;
    const String previousName=preserveOnFailure&&showing?currentName:String();
    const bool previousManual=manual,previousLoop=manual||!autoAlbum;
    release();
    auto* g=DisplayManager::getGfx();
    if(!g)return false;
    bool ok=false;
    if(kind==Kind::Gif) {
        gif.setViewport(0,0,g->width(),g->height(),LCD_BLACK);
        gif.setLoopEnabled(loop);
        ok=gif.playOne(path);
        lastMem=gif.lastMemoryFailure();
    } else {
        const int16_t x=(g->width()-info.width)/2,y=(g->height()-info.height)/2;
        photoWipe.begin(wipePhotos&&previousMediaPixels,x,y,info.width,info.height);
        const bool wiping=photoWipe.active;
        if(!wiping)g->fillScreen(LCD_BLACK);
        else if(y>0)g->fillRect(0,0,g->width(),y,LCD_BLACK);
        TJpgDec.setJpgScale(1);TJpgDec.setSwapBytes(false);TJpgDec.setCallback(drawBlock);
        const auto result=TJpgDec.drawFsJpg(x,y,path,LittleFS);
        ok=result==JDR_OK;lastMem=result==JDR_MEM1;
        photoWipe.end();
        const int bottom=y+info.height;
        if(wiping&&ok&&bottom<g->height())g->fillRect(0,bottom,g->width(),g->height()-bottom,LCD_BLACK);
    }
    if(!ok){
        release();previousMediaPixels=false;
        // A failed new decoder must not delete files or permanently abandon
        // a previously playing item. Restart it once (no recursive retries).
        const bool memory=lastMem;
        if(!previousName.isEmpty()&&previousName!=name)
            startImage(previousName,previousManual,previousLoop,false);
        lastMem=memory;
        return false;
    }
    previousMediaPixels=true;
    currentName=name;lastName=name;currentKind=kind;
    showing=true;manual=userOverride;shownAt=millis();suppressed=false;
    return true;
}
String nextName(const String& previous) {
    String first,next;
    for(const char* root:{"/gif","/gifs"}) {
        Dir dir=LittleFS.openDir(root);
        while(dir.next()){
            if(dir.isDirectory())continue;
            String name=baseName(dir.fileName());
            if(!validName(name))continue;
            if(first.isEmpty()||strcmp(name.c_str(),first.c_str())<0)first=name;
            if(strcmp(name.c_str(),previous.c_str())>0&&(next.isEmpty()||strcmp(name.c_str(),next.c_str())<0))next=name;
            yield();
        }
    }
    return next.isEmpty()?first:next;
}
bool startNext(bool loop) {
    // At most one directory scan and one decode/validation attempt per main
    // loop. A broken album must not monopolize HTTP servicing for 64 attempts.
    const String name=nextName(lastName);
    if(name.isEmpty()){albumRetry.failure(millis(),true);return false;}
    const bool wrapped=!lastName.isEmpty()&&strcmp(name.c_str(),lastName.c_str())<=0;
    if(startImage(name,false,loop)){albumRetry.clear();return true;}
    lastName=name; // advance even when unsupported/corrupted/heap constrained
    albumRetry.failure(millis(),wrapped);
    return false;
}
}
void MediaManager::begin() {
    // Never format here. A failed mount is handled by setup/recovery.
    if(!LittleFS.exists(directory()))LittleFS.mkdir(directory());
    LittleFS.remove("/gif/.incoming");
    TJpgDec.setJpgScale(1);TJpgDec.setSwapBytes(false);TJpgDec.setCallback(drawBlock);
}
String MediaManager::pathFor(const String& name) {
    if(!validName(name))return "";
    String path=String(directory())+"/"+name;
    if(LittleFS.exists(path))return path;
    path=String("/gifs/")+name;
    return LittleFS.exists(path)?path:String();
}
bool MediaManager::inspect(const String& path, Kind kind, ImageInfo& info) {
    File f=LittleFS.open(path,"r");
    if(!f)return false;
    FileReader reader(f);
    const bool ok=MediaValidation::parse(reader,kind,info);
    f.close();
    if(!ok)return false;
    // Metadata inspection intentionally does not allocate the JPEG workspace:
    // media-list requests can run while a full GIF decoder owns most heap.
    // Upload and explicit playback validate JPEG entropy with the actual decoder.
    return true;
}
bool MediaManager::validateDecode(const String& path, Kind kind) {
    lastMem=false;
    if(kind!=Kind::Jpeg)return true; // GIF compressed-frame errors are caught by decoder at playback.
    // TJpgDec now lazily allocates its unchanged 3500-byte workspace. Never
    // overlap it with retained GIF decoding state, even in upload validation.
    // Preserve current logical selection/LCD pixels and defer reopen to loop.
    suspendForTransfer();
    TJpgDec.setCallback(checkBlock);
    auto result=TJpgDec.drawFsJpg(0,0,path,LittleFS);
    TJpgDec.setCallback(drawBlock);
    lastMem=result==JDR_MEM1;
    return result==JDR_OK;
}
bool MediaManager::lastMemoryPressure(){return lastMem;}
const GifMetrics& MediaManager::gifMetrics(){return gif.metrics();}
bool MediaManager::gifActive(){return gif.isPlaying();}
bool MediaManager::play(const String& name) {
    lastMem=false;
    if(!validName(name))return false;
    return startImage(name,!albumMode,!albumMode||!autoAlbum,true);
}
void MediaManager::stop() {
    release(); previousMediaPixels=false; suppressed=true;
}
void MediaManager::resetAlbum() {
    release(); previousMediaPixels=false; suppressed=false; lastName=""; failedOverlay=""; albumRetry.clear(); overlayRetry.clear();
}
bool MediaManager::active(){return showing;}
bool MediaManager::manualActive(){return showing&&manual;}
String MediaManager::current(){return showing?currentName:String();}
String MediaManager::currentWeather(){return overlay?overlayName:String();}
void MediaManager::update(const Settings& s) {
    albumMode=s.theme=="album";
    autoAlbum=s.autoSwitch;
    wipePhotos=s.photoTransition=="wipe";
    if(wasAlbum!=albumMode) {
        wasAlbum=albumMode;suppressed=false;albumRetry.clear();
        if(!manual){release();previousMediaPixels=false;}
    }
    if(showing) {
        if(currentKind==Kind::Gif){
            gif.setLoopEnabled(manual||!autoAlbum);
            if(!transferGate.ready(millis()))return;
            gif.update();
            if(gif.isPlaying())return;
            showing=false;currentName="";currentKind=Kind::Invalid;
            if(manual||!autoAlbum){manual=false;previousMediaPixels=false;suppressed=true;return;}
        } else {
            if(manual||!autoAlbum||millis()-shownAt<uint32_t(s.photoSeconds)*1000u)return;
            release();
        }
    }
    if(albumMode&&!suppressed&&albumRetry.ready(millis())&&transferGate.ready(millis())){
        if(!startNext(!autoAlbum))previousMediaPixels=false;
    } else if(!albumMode&&!showing)previousMediaPixels=false;
}
void MediaManager::suspendForTransfer(){
    gif.suspendDecoder();
    transferGate.extend(millis());
}
void MediaManager::suspendForNetworkPressure(){
#if defined(ARDUINO_ARCH_ESP8266)
    if(gif.hasDecoder()&&MediaRuntime::emergencyNetworkPressure(ESP.getFreeHeap()))suspendForTransfer();
#endif
}
void MediaManager::stopWeather(){
    if(overlay){gif.stop();overlay=false;overlayName="";}
}
bool MediaManager::validWeatherMedia(const String& name) {
    if(name.isEmpty())return true;
    if(MediaValidation::filenameKind(name.c_str(),name.length())!=Kind::Gif)return false;
    ImageInfo info;const String path=pathFor(name);
    return !path.isEmpty()&&inspect(path,Kind::Gif,info)&&MediaValidation::sizeOk(info.width,info.height,80);
}
void MediaManager::updateWeather(const Settings& s,bool redraw) {
    if(showing)return;
    const String& name=s.weatherMedia;
    if(s.theme!="weather"||!s.showWeatherIcon||name.isEmpty()){stopWeather();overlayRetry.clear();return;}
    if(!transferGate.ready(millis())){if(redraw)stopWeather();return;}
    if(redraw)failedOverlay="";
    if(name==failedOverlay||!overlayRetry.ready(millis()))return;
    if(redraw||!overlay||name!=overlayName) {
        stopWeather();
        if(!validWeatherMedia(name)){failedOverlay=name;return;}
        gif.setViewport(144,84,80,80,0x10C4);
        gif.setLoopEnabled(true);
        overlay=gif.playOne(pathFor(name));
        if(!overlay){
            if(gif.lastMemoryFailure())overlayRetry.failure(millis(),true);
            else failedOverlay=name;
            return;
        }
        overlayRetry.clear();overlayName=name;
    }
    gif.update();
    if(!gif.isPlaying()) {failedOverlay=name;stopWeather();}
}
uint16_t MediaManager::count() {
    uint16_t n=0;
    for(const char* root:{"/gif","/gifs"}){
        Dir dir=LittleFS.openDir(root);
        while(dir.next()) {
            if(!dir.isDirectory()&&validName(baseName(dir.fileName())))++n;
            yield();
        }
    }
    return n;
}
void MediaManager::changed(){albumRetry.clear();overlayRetry.clear();failedOverlay="";}
void MediaManager::beforeRemove(const String& name){
    if(showing&&currentName==name){release();albumRetry.clear();}
    if(overlay&&overlayName==name)stopWeather();
}


// Retain the current file, playlist and weather settings on rejected operations.
// Weather assignment is deliberately not rewritten by a filesystem operation:
// its owner can deselect the animation before renaming.
MediaRename::Result MediaManager::rename(const String& name,const String& newName,
                                        const String& assignedWeather) {
    struct Storage {
        bool exists(const char* p) { return LittleFS.exists(p); }
        bool regular(const char* p) {
            File f=LittleFS.open(p,"r");
            if(!f)return false;
            const bool ok=f.isFile();f.close();return ok;
        }
        bool rename(const char* a,const char* b) { return LittleFS.rename(a,b); }
    } fs;
    const bool busy=(showing&&currentName==name)||(overlay&&overlayName==name);
    const bool assigned=!assignedWeather.isEmpty()&&(assignedWeather==name||assignedWeather==newName);
    const auto result=MediaRename::run(fs,name.c_str(),name.length(),newName.c_str(),newName.length(),busy,assigned);
    if(result==MediaRename::Result::Success&&name!=newName) {
        if(lastName==name)lastName=newName;
        changed();
    }
    return result;
}
