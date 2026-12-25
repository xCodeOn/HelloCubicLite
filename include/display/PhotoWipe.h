// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// JPEG decoder emits MCU blocks row-major. Use the existing pixels on LCD
// as outgoing image; incoming MCU rows reveal from top to bottom. No extra
// framebuffer, artificial delay, or dependence on screen backlight settings.
struct PhotoWipe {
    bool active=false;
    int16_t left=0,top=0,width=0,height=0,lastRow=-1;
    void begin(bool enabled,int16_t x,int16_t y,int16_t w,int16_t h){
        active=enabled&&w>0&&h>0;
        left=x;top=y;width=w;height=h;lastRow=-1;
    }
    bool enterRow(int16_t y){
        if(!active||y<top||y>=top+height||y<=lastRow)return false;
        lastRow=y;return true;
    }
    void end(){active=false;}
};
