// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include "app/Settings.h"
#include "display/MediaValidation.h"
#include "display/MediaRename.h"

struct GifMetrics;
class MediaManager {
 public:
    static void begin();
    static bool play(const String& name);
    static void stop();
    static void update(const Settings& settings);
    static bool active();
    static bool manualActive();
    static void resetAlbum();
    static void stopWeather();
    // Bulk HTTP/low-memory network cooperation: reclaim only GIF workspace,
    // preserve displayed pixels, defer reopening for a short quiet window.
    static void suspendForTransfer();
    static void suspendForNetworkPressure();
    static void updateWeather(const Settings& settings, bool redraw);
    static bool validWeatherMedia(const String& name);
    static String pathFor(const String& name);
    static bool inspect(const String& path, MediaValidation::Kind kind, MediaValidation::ImageInfo& info);
    static bool validateDecode(const String& path, MediaValidation::Kind kind);
    static bool lastMemoryPressure();
    static const GifMetrics& gifMetrics();
    static bool gifActive();
    static String current();
    static String currentWeather();
    static uint16_t count();
    static MediaRename::Result rename(const String& name, const String& newName, const String& assignedWeather);
    static void changed();
    static void beforeRemove(const String& name);
    static const char* directory() { return "/gif"; }
};
