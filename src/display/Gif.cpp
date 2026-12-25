// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * GeekMagic Open Firmware
 * Copyright (C) 2026 Times-Z
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "display/Gif.h"
#include "display/DisplayManager.h"
#include "display/MediaRuntimePolicy.h"
#include <new>
#include <algorithm>
#include <cstdlib>
#if defined(ESP8266)
#include <umm_malloc/umm_heap_select.h>
#include <mmu_iram.h>
#include <SPI.h>
#ifndef UMM_HEAP_IRAM
#error "xCodeOn GIF requires IRAM secondary heap"
#endif
#endif

namespace {
// AnimatedGIF supplies RGB565_BE palette words. The LCD bus is already
// selected, in data mode, at the same configured 40 MHz; stream the aligned
// line straight into the ESP8266 hardware FIFO, with no second byte swap or
// staging copy through Arduino_HWSPI::writePixels.
void writeGifPixels(Arduino_TFT* tft,uint16_t* pixels,uint32_t count) {
#if defined(ESP8266)
    (void)tft;
    SPI.writeBytes(reinterpret_cast<const uint8_t*>(pixels),count*2u);
#else
    // Native LCD test adapter interprets the wire-order bytes as RGB565.
    for(uint32_t i=0;i<count;++i)pixels[i]=__builtin_bswap16(pixels[i]);
    tft->writePixels(pixels,count);
#endif
}
}
Gif* Gif::instance = nullptr;
Gif::Gif() { instance = this; }
Gif::~Gif() { stop(); if(instance == this) instance = nullptr; }

bool Gif::begin() {
    memoryFailure=false;
    if(decoder)return true;
#if defined(ARDUINO_ARCH_ESP8266)
    // Keep an explicit minimum heap reserve for Wi-Fi/FS control structures.
    // Avoid an allocation whose contiguous block is too small (fragmentation).
    if(!MediaRuntime::allowGif(ESP.getFreeHeap(),ESP.getMaxFreeBlockSize(),sizeof(AnimatedGIF))){
        memoryFailure=true;return false;
    }
#endif
    // 16 KiB in IRAM, only the decoder shell in ordinary DRAM. The
    // packed table is accessed exclusively through aligned uint32_t loads/stores.
    constexpr size_t dictionaryBytes=4096u*sizeof(uint32_t);
#if defined(ESP8266)
    static_assert(sizeof(AnimatedGIF)<8000,"GIF decoder shell exceeds DRAM budget");
#endif
#if defined(ESP8266)
    {
        HeapSelectIram select;
        if(!MediaRuntime::allowGifIram(ESP.getFreeHeap(),ESP.getMaxFreeBlockSize(),dictionaryBytes)){
            memoryFailure=true;return false;
        }
        dictionary=static_cast<uint32_t*>(malloc(dictionaryBytes));
    }
    if(dictionary&&!mmu_is_iram(dictionary)){free(dictionary);dictionary=nullptr;}
#elif defined(XCODEON_GIF_HOST_SPLIT)
    extern size_t fakeIramHeap,fakeIramLargest;
    if(!MediaRuntime::allowGifIram(fakeIramHeap,fakeIramLargest,dictionaryBytes)){memoryFailure=true;return false;}
    dictionary=static_cast<uint32_t*>(malloc(dictionaryBytes));
#else
    dictionary=static_cast<uint32_t*>(malloc(dictionaryBytes));
#endif
    if(!dictionary){memoryFailure=true;return false;}
    decoder=new(std::nothrow) AnimatedGIF();
    if(!decoder) {
        free(dictionary);dictionary=nullptr;memoryFailure=true;return false;
    }
    memoryFailure=false;
    return true;
}
void Gif::setViewport(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t background) {
    vx=x; vy=y; vw=w; vh=h; bg=background;
}

void* Gif::gifOpenFile(const char* name, int32_t* size) {
    auto* s=instance;
    if(!s || s->fileOpen) return nullptr;
    s->file=LittleFS.open(name,"r");
    if(!s->file) return nullptr;
    s->fileOpen=true;
    *size=static_cast<int32_t>(s->file.size());
    return &s->file;
}
void Gif::gifCloseFile(void*) {
    if(instance && instance->fileOpen) { instance->file.close(); instance->fileOpen=false; }
}
int32_t Gif::gifReadFile(GIFFILE* src,uint8_t* buf,int32_t count) {
    auto* f=static_cast<File*>(src->fHandle);
    if(!f || !*f || count<=0) return 0;
    count=std::min(count,src->iSize-src->iPos);
    if(count<=0)return 0;
    auto read=static_cast<int32_t>(f->read(buf,size_t(count)));
    if(read>0) src->iPos+=read;
    yield(); // long/corrupt compressed streams still service background Wi-Fi/watchdog
    if(instance)instance->lastService=millis();
    return read;
}
int32_t Gif::gifSeekFile(GIFFILE* src,int32_t pos) {
    auto* f=static_cast<File*>(src->fHandle);
    if(!f || !*f) return -1;
    pos=std::max<int32_t>(0,std::min(pos,src->iSize));
    if(!f->seek(uint32_t(pos),SeekSet))return -1;
    return src->iPos=pos;
}
void Gif::gifDraw(GIFDRAW* p) {
    auto* s=instance;
    auto* tft=static_cast<Arduino_TFT*>(DisplayManager::getGfx());
    if(!s || !tft || !p)return;
    if(!s->frameStarted) {
        s->frameStarted=true;
        // A disposal-2 frame needs its former rectangle restored, not a
        // black flash across pixels the next frame is about to overwrite.
        // Clear only the non-overlapping strips; composite the intersection
        // into the existing 240-pixel scanline during the following writes.
        s->clearX=s->clearR=s->clearY=s->clearB=0;
        if(s->firstFrame || (s->havePrev && s->prevDisposal==2)) {
            const bool first=s->firstFrame;
            const int l=first?s->vx:s->prevX, t=first?s->vy:s->prevY;
            const int r=l+(first?s->vw:s->prevW), b=t+(first?s->vh:s->prevH);
            const int nx=s->ox+p->iX, ny=s->oy+p->iY;
            const int nr=nx+p->iWidth, nb=ny+p->iHeight;
            const int il=std::max(l,nx),it=std::max(t,ny);
            const int ir=std::min(r,nr),ib=std::min(b,nb);
            const uint16_t color=first||s->prevTransparent?s->bg:s->gifBg;
            auto clear=[&](int x,int y,int w,int h){if(w>0&&h>0)tft->fillRect(x,y,w,h,color);};
            if(il>=ir||it>=ib)clear(l,t,r-l,b-t);
            else {
                clear(l,t,r-l,it-t);clear(l,ib,r-l,b-ib);
                clear(l,it,il-l,ib-it);clear(ir,it,r-ir,ib-it);
                s->clearX=il;s->clearR=ir;s->clearY=it;s->clearB=ib;
                s->clearColor=color;
            }
        }
        s->firstFrame=false;
        s->prevX=s->ox+p->iX; s->prevY=s->oy+p->iY;
        s->prevW=p->iWidth; s->prevH=p->iHeight;
        s->prevDisposal=p->ucDisposalMethod;
        s->prevTransparent=p->ucHasTransparency!=0;
        s->havePrev=true;
        tft->startWrite(); s->frameWriting=true;s->windowNextY=-1;
    }

    const int x=s->ox+p->iX, y=s->oy+p->iY+p->y;
    if(y<s->vy || y>=s->vy+s->vh || y<0 || y>=tft->height())return;
    const int start=std::max(0,std::max<int>(s->vx-x,-x));
    const int end=std::min<int>(p->iWidth,std::min<int>(s->vx+s->vw-x,tft->width()-x));
    if(end<=start || end-start>static_cast<int>(s->line.size()))return;
    if(!p->ucHasTransparency) {
        for(int i=start;i<end;++i)s->line[i-start]=p->pPalette[p->pPixels[i]];
        // One address window for consecutive opaque scanlines. Interlaced
        // or out-of-order rows re-address the LCD exactly when required.
        if(s->windowNextY!=y) {
            const int bottom=std::min<int>(s->vy+s->vh,std::min<int>(s->oy+p->iY+p->iHeight,tft->height()));
            tft->writeAddrWindow(x+start,y,end-start,bottom-y);
        }
        writeGifPixels(tft,s->line.data(),end-start);
        s->windowNextY=y+1;
        if(millis()-s->lastService>=3){yield();s->lastService=millis();}
        return;
    }
    const bool clearRow=y>=s->clearY&&y<s->clearB;
    auto transparent=[&](int i){return p->ucHasTransparency&&p->pPixels[i]==p->ucTransparent;};
    auto restore=[&](int i){return clearRow&&x+i>=s->clearX&&x+i<s->clearR;};
    int i=start;
    while(i<end) {
        while(i<end&&transparent(i)&&!restore(i))++i;
        const int runStart=i;
        while(i<end&&(!transparent(i)||restore(i))) {
            s->line[i-runStart]=transparent(i)?__builtin_bswap16(s->clearColor):p->pPalette[p->pPixels[i]];
            ++i;
        }
        if(i>runStart) {
            tft->writeAddrWindow(x+runStart,y,i-runStart,1);
            writeGifPixels(tft,s->line.data(),i-runStart);
        }
    }
    // Bound the Wi-Fi/watchdog service interval without a scheduler call on
    // every one of the 240 scanlines.
    if(millis()-s->lastService>=3){yield();s->lastService=millis();}
}
void Gif::closeCurrent() {
    if(frameWriting) { static_cast<Arduino_TFT*>(DisplayManager::getGfx())->endWrite(); frameWriting=false; }
    if(decoderOpen && decoder) { decoder->close(); decoderOpen=false; }
    if(fileOpen) { file.close(); fileOpen=false; }
}
bool Gif::openCurrent() {
    // Close the previous decoder file first, and inspect the background
    // palette before opening a new decoder file. Never hold two LittleFS
    // read handles or allocate the fresh decoder for header I/O.
    closeCurrent();
    memoryFailure=false;
#if defined(ARDUINO_ARCH_ESP8266)
    if(!decoder&&!MediaRuntime::allowGif(ESP.getFreeHeap(),ESP.getMaxFreeBlockSize(),sizeof(AnimatedGIF))){
        memoryFailure=true;return false;
    }
#endif
    gifBg=bg;
    {
        auto head=LittleFS.open(currentPath,"r");
        if(!head)return false;
        uint8_t hdr[13],rgb[3];
        if(head.read(hdr,sizeof(hdr))==sizeof(hdr) && (hdr[10]&0x80) &&
           hdr[11]<(2u<<(hdr[10]&7)) && head.seek(13+3u*hdr[11],SeekSet) && head.read(rgb,3)==3)
            gifBg=(uint16_t(rgb[0]&0xF8)<<8)|(uint16_t(rgb[1]&0xFC)<<3)|(rgb[2]>>3);
        head.close();
    }
    if(!begin())return false;
    decoder->begin(GIF_PALETTE_RGB565_BE);
    decoder->setDictionary(dictionary);
    if(decoder->open(currentPath.c_str(),gifOpenFile,gifCloseFile,gifReadFile,gifSeekFile,gifDraw)<=0) {
        closeCurrent();return false;
    }
    decoderOpen=true;
    const int w=decoder->getCanvasWidth(),h=decoder->getCanvasHeight();
    if(w<=0||h<=0||w>vw||h>vh){closeCurrent();return false;}
    ox=vx+(vw-w)/2; oy=vy+(vh-h)/2;
    havePrev=false; firstFrame=true; frameStarted=false; lastFrame=false; decodedFrames=0; due=millis();
    return true;
}
bool Gif::playOne(const String& path) {
    currentPath=path;stats={};
    playing=openCurrent();
    if(!playing)stop();
    return playing;
}
void Gif::suspendDecoder() {
    if(playing&&decoder&&!(lastFrame&&decodedFrames==1)&&stats.suspensions<65535)++stats.suspensions;
    // All operations are serialized on the application loop/HTTP handler.
    // Close the file and reclaim heap, leaving the pixels and logical playback
    // intact. A later update may restart from frame one, after HTTP cleanup.
    closeCurrent();
    delete decoder; decoder=nullptr;
    free(dictionary);dictionary=nullptr;
}
void Gif::update() {
    if(!playing || int32_t(millis()-due)<0)return;
    if(lastFrame) {
        if(!looping) { stop();return; }
        // A still GIF is left on the LCD indefinitely; it needs no decoder heap
        // until another image is selected. If album looping is toggled off, the
        // next update above completes normally.
        if(decodedFrames==1){suspendDecoder();return;}
    }
    if(lastFrame&&decoder&&decoderOpen) {
        // The entire GIF was already validated, the open handle is unchanged.
        // Rewind in place instead of reparsing the FS header/reopening a file.
        decoder->reset();firstFrame=true;havePrev=false;lastFrame=false;decodedFrames=0;
    } else if(!decoder||lastFrame) {
        if(!openCurrent()) {
            // When reopening after bulk HTTP, retain the previous pixels and
            // logical selection and retry later rather than reallocate in a
            // tight loop or abandon the user's playing GIF due to fragmentation.
            if(memoryFailure){due=millis()+1000u;return;}
            stop();return;
        }
    }
    const uint32_t started=millis();lastService=started;
    int delayMs=0; frameStarted=false;
    const int result=decoder->playFrame(false,&delayMs,nullptr);
    if(frameWriting) { static_cast<Arduino_TFT*>(DisplayManager::getGfx())->endWrite(); frameWriting=false; }
    // A return of zero also means the last decoded frame, not failure.
    if(result<0 || !frameStarted){stop();return;}
    ++decodedFrames;
    lastFrame=(result==0);
    uint32_t hold=delayMs>20?uint32_t(delayMs):20u;
    if(hold>655350u)hold=655350u;
    const uint32_t elapsed=millis()-started;
    // No fixed 10-ms penalty on a slow frame. Main loop still services Wi-Fi
    // and other tasks between every frame; no catch-up burst or frame drops.
    due=millis()+std::max<uint32_t>(1u,elapsed<hold?hold-elapsed:0u);
    stats.record(started,millis(),uint16_t(std::min<uint32_t>(hold,65535)));
    // Once a single-frame loop has been drawn, release its workspace now.
    if(lastFrame&&looping&&decodedFrames==1)suspendDecoder();
}
bool Gif::playAllFromLittleFS() {
    // Nonblocking playlist sequencing is managed by MediaManager.
    return false;
}
void Gif::stop() {
    playing=false;
    suspendDecoder();lastFrame=false;havePrev=false;frameStarted=false;
}
bool Gif::isPlaying() const { return playing; }
void Gif::setLoopEnabled(bool enabled) { looping=enabled; }
