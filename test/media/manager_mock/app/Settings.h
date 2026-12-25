#pragma once
#include "Arduino.h"
struct Settings{
 String theme="weather";bool autoSwitch=true;uint32_t photoSeconds=5;String photoTransition="cut";
 String weatherMedia;bool showWeatherIcon=true;
};
