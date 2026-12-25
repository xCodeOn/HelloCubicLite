// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/WidgetLayout.h"
namespace ScreenLibrary {
constexpr uint8_t count=6;
constexpr size_t encodedSize=42;
enum class Result:uint8_t { ok, missing, invalid, storage };
inline bool validSlot(uint8_t slot){return slot>=1&&slot<=count;}
bool encode(const WidgetLayout& layout,uint8_t* out,size_t size);
bool decode(const uint8_t* data,size_t size,WidgetLayout& layout);
Result read(uint8_t slot,WidgetLayout& layout);
Result save(uint8_t slot,const WidgetLayout& layout);
Result remove(uint8_t slot);
}
