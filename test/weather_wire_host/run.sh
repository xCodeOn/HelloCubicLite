#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
deps=.pio/libdeps/esp12e/ArduinoJson/src
test -f "$deps/ArduinoJson.h"
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
g++ -std=c++17 -O1 -Wno-deprecated-declarations -Itest/settings_host -Iinclude -I"$deps" test/weather_wire_host/test.cpp src/app/WeatherParsing.cpp src/app/SettingsRules.cpp src/app/WidgetLayoutJson.cpp -o "$tmp/test"
"$tmp/test"
g++ -std=c++17 -O1 -Wno-deprecated-declarations -Itest/weather_wire_host/stubs -Iinclude -I"$deps" test/weather_wire_host/runtime.cpp src/app/Weather.cpp src/app/WeatherParsing.cpp src/app/WeatherCache.cpp src/app/WeatherExtras.cpp src/app/SettingsRules.cpp src/app/WidgetLayoutJson.cpp -lcrypto -o "$tmp/runtime"
"$tmp/runtime"

g++ -std=c++17 -O1 -Wno-deprecated-declarations -DXCODEON_TEST_SPLIT_HEAP -Itest/weather_wire_host/stubs -Iinclude -I"$deps" test/weather_wire_host/runtime.cpp src/app/Weather.cpp src/app/WeatherParsing.cpp src/app/WeatherCache.cpp src/app/WeatherExtras.cpp src/app/SettingsRules.cpp src/app/WidgetLayoutJson.cpp -lcrypto -o "$tmp/runtime-split"
"$tmp/runtime-split"
