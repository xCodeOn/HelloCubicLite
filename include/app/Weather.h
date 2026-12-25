// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/Settings.h"
#include "app/WeatherExtras.h"
struct ForecastDay {
  String day;
  float temp = 0;
  int code = 0;
  float minTemp = 0;
};
struct WeatherData {
  bool available = false;
  float temp = 0;
  int humidity = 0, code = 0;
  String description, city, status = "Нет настройки";
  ForecastDay forecast[3];
  uint8_t forecastCount = 0;
  uint32_t generation = 0;
  time_t updated = 0;
  bool timezoneAvailable = false;
  int16_t timezoneMinutes = 0;
  WeatherExtras extra{};
  bool stale=false;
};
class Weather {
 public:
  static void update(const Settings& s);
  static void refresh();
  static bool needsFetch(const Settings& s);
  static const WeatherData& data();
  static void extendedJson(JsonObject out);
};
