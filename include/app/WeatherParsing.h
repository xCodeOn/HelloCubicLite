// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/Weather.h"
namespace WeatherParsing {
bool coordinates(JsonObjectConst root,float& latitude,float& longitude,String& name);
bool meteo(JsonObjectConst root,WeatherData& output);
bool openWeatherCurrent(JsonObjectConst root,WeatherData& output);
bool openWeatherForecast(JsonObjectConst root,WeatherData& output);
int wmoFromOpenWeather(int code);
String description(int code);
}
