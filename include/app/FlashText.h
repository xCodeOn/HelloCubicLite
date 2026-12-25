// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
// ESP8266 keeps ordinary string constants in DRAM. Only use this with APIs
// that explicitly support __FlashStringHelper; never pass to plain char* APIs.
#ifdef ESP8266
#define XC_FLASH(s) F(s)
#else
#define XC_FLASH(s) s
#endif
