// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <Arduino.h>
#include <ArduinoJson.h>
struct WeatherExtras {
  // Fixed small binary state. Signed sentinels keep unknown values distinct.
  uint16_t windTenths=65535,pressureTenths=65535;
  uint8_t uvTenths=255,precipStartHour=255,precipCount=0;
  uint8_t precip[12]{};
  uint16_t sunrise=65535,sunset=65535;
};
namespace WeatherExtrasRules {
void parse(JsonObjectConst doc,WeatherExtras& out);
void toJson(const WeatherExtras& e,JsonObject out);
}
