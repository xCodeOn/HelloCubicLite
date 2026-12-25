// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include <time.h>
#include "app/Settings.h"
#include "app/Weather.h"

class ClockFace {
public:
    // Draws directly to the ST7789 without a framebuffer. The caller supplies local time.
    static void draw(const Settings& settings, const struct tm& local, bool synced,
                     const WeatherData& weather, const String& ip, bool fullRedraw = false);
    // Low-cost glint for the built-in weather icon (call only while clock owns the LCD).
    static void animate(const Settings& settings, const WeatherData& weather, uint32_t now);
    // Connected startup panel, without displaying Wi-Fi password or API token.
    static void drawWelcome(const String& ip);
    // Draw the first-run panel, with the actual WPA2 SoftAP credentials and local URL.
    static void drawSetup(const String& ip, const String& ssid, const String& apPassword);
    // Call after a different owner has drawn on the panel (OTA, GIF, rotation, etc.).
    static void invalidate();
};
