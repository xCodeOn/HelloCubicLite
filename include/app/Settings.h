// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <time.h>
#include "app/WidgetLayout.h"

struct Settings {
  String theme = "weather";
  uint8_t brightness = 80;
  int16_t timezone = 0;
  bool timezoneAuto = false;
  bool hour24 = true, celsius = true;
  String city = "", country = "";
  uint32_t cityId = 0;
  String weatherKey;
  String countdownDate = "2027-01-01", countdownLabel = "Новый год";
  bool autoSwitch = true;
  uint16_t photoSeconds = 10;
  bool nightEnabled = false;
  uint16_t nightStart = 1320, nightEnd = 420;
  uint8_t nightBrightness = 10;
  String accent = "#73A6FF";
  String hourColor = "#FFFFFF", minuteColor = "#FFFFFF", secondColor = "#73A6FF";
  String dateFormat = "DMY";
  bool blinkColon = true;
  String clockFont = "modern";
  bool themeAutoSwitch = false;
  uint16_t themeInterval = 30;
  uint16_t themeMask = 32767;
  uint8_t themeOrder[15]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14};
  uint8_t themeOrderCount=15;
  bool animationEnabled=true;
  uint8_t animationSpeed=2;
  bool showSeconds=true,showDate=true,showForecast=true;
  String palette="graphite", cardStyle="rounded", weatherLook="outline";
  uint8_t clockScale=100;
  bool showHumidity=true,showWeatherIcon=true;
  String clockTitle="";
  uint16_t weatherInterval=20;
  bool screenSleep=false;
  uint16_t timerMin=25;
  String weatherMedia;
  int16_t worldOffset=-300;
  String worldLabel="Нью-Йорк";
  String photoTransition="cut";
  WidgetLayout layout;
  bool load();
  bool textMatches(const Settings& other) const;
  bool save() const;
  bool apply(JsonObjectConst obj, String& error);
  void json(JsonObject obj) const;
  static constexpr uint8_t themeCount=15;
  static const char* const themes[themeCount];
  static uint8_t themeIndex(const String& key);
  uint8_t effectiveBrightness(const struct tm& local, bool synced) const;
  static bool validDate(const char* date);
  static bool validText(const char* raw,size_t n);
};
extern Settings settings;
