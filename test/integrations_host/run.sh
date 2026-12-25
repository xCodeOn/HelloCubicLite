#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
deps=.pio/libdeps/esp12e/ArduinoJson/src
test -f "$deps/ArduinoJson.h" || { echo "Missing pinned ArduinoJson"; exit 1; }
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
g++ -std=c++17 -O1 -Wno-deprecated-declarations -Itest/settings_host -Iinclude -I"$deps" test/integrations_host/test.cpp src/app/IntegrationRules.cpp src/app/SettingsRules.cpp src/app/WidgetLayoutJson.cpp src/app/WeatherParsing.cpp src/app/WeatherCache.cpp src/app/WeatherExtras.cpp -o "$tmp/test"
"$tmp/test"
g++ -std=c++17 -O1 -Wno-deprecated-declarations -Itest/integrations_host/stubs -Itest/profiles_store_host -Itest/settings_host -Iinclude -I"$deps" test/integrations_host/runtime.cpp src/app/Integrations.cpp src/app/IntegrationRules.cpp src/app/SettingsRules.cpp src/app/WidgetLayoutJson.cpp -o "$tmp/runtime"
"$tmp/runtime"
