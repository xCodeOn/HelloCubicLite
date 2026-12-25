// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/Weather.h"
namespace WeatherCache {
// No key/password, no history. Single bounded last reading, checksummed and atomically replaced.
struct Day {char name[5];float temp,minTemp;int16_t code;};
struct Record {
  uint32_t magic,updated,cityId;
  uint8_t keyed,forecastCount;
  int16_t humidity,code;
  float temp;
  char requestedCity[81],country[3],displayCity[81];
  Day day[3];
  WeatherExtras extra;
  uint32_t checksum;
};
bool pack(const Settings& s,const WeatherData& data,Record& out);
bool decode(const Record& r,const Settings& s,uint32_t now,WeatherData& out);
bool valid(const Record& r);
}
