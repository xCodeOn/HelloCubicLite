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

#pragma once
#include <Arduino.h>
#include <AnimatedGIF.h>
#include <LittleFS.h>
#include <array>
#include <algorithm>

struct GifMetrics {
    uint32_t previousEnd=0, periodQ8=0, renderQ8=0;
    uint16_t frames=0, targetMs=0, suspensions=0;
    void record(uint32_t start,uint32_t end,uint16_t target) {
        const uint32_t render=std::min<uint32_t>(65535,end-start)<<8;
        renderQ8=frames?(renderQ8*7u+render)/8u:render;
        if(frames) {
            const uint32_t period=std::min<uint32_t>(65535,end-previousEnd)<<8;
            periodQ8=frames>1?(periodQ8*7u+period)/8u:period;
        }
        previousEnd=end;targetMs=target;if(frames<65535)++frames;
    }
    uint32_t fps10() const { return frames>1&&periodQ8?2560000u/periodQ8:0; }
    uint32_t targetFps10() const { return targetMs?10000u/targetMs:0; }
    uint32_t renderMs() const { return (renderQ8+128u)>>8; }
};
class Gif {
 public:
    Gif();
    ~Gif();
    bool begin();
    bool playOne(const String& path);
    void update();
    bool playAllFromLittleFS();
    void stop();
    // Release heavy decode workspace without clearing existing pixels/selection.
    // The next regular update reopens animation if still playing.
    void suspendDecoder();
    bool hasDecoder() const { return decoder!=nullptr; }
    bool lastMemoryFailure() const { return memoryFailure; }
    bool isPlaying() const;
    const GifMetrics& metrics() const {return stats;}
    void setLoopEnabled(bool enabled);
    // GIF canvas is centered in this bounded rectangle, with no full-screen buffer.
    void setViewport(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t background);
 private:
    AnimatedGIF* decoder = nullptr;
    uint32_t* dictionary = nullptr;
    File file;
    bool fileOpen = false, decoderOpen = false;
    bool playing = false, looping = false, lastFrame = false, memoryFailure = false;
    bool frameStarted = false, frameWriting = false, havePrev = false;
    uint32_t due = 0;
    uint16_t decodedFrames = 0;
    int16_t vx = 0, vy = 0, vw = 240, vh = 240, ox = 0, oy = 0;
    uint16_t bg = 0, gifBg = 0, clearColor = 0;
    int16_t clearX=0, clearY=0, clearR=0, clearB=0;
    bool firstFrame=true;
    int16_t prevX = 0, prevY = 0, prevW = 0, prevH = 0;
    uint8_t prevDisposal = 0;
    bool prevTransparent = false;
    String currentPath;
    // SDK SPI.writeBytes reads aligned words, including the final padded word.
    alignas(4) std::array<uint16_t,240> line{};
    int16_t windowNextY=-1;
    uint32_t lastService=0;
    GifMetrics stats{};
    bool openCurrent();
    void closeCurrent();
    static Gif* instance;
    static void* gifOpenFile(const char*, int32_t*);
    static void gifCloseFile(void*);
    static int32_t gifReadFile(GIFFILE*, uint8_t*, int32_t);
    static int32_t gifSeekFile(GIFFILE*, int32_t);
    static void gifDraw(GIFDRAW*);
};
