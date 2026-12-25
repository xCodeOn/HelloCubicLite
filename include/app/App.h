// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
struct Settings;
class App {
public:
 static void begin();
 static void update(bool networkWorkAllowed=true);
 static void settingsChanged();
 static void invalidate();
 static const String& activeTheme();
 static const Settings& effectiveSettings();
 static uint8_t actualBrightness();
};
