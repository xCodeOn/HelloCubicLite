#!/usr/bin/env bash
# Actual production SettingsRules + WeatherParsing with pinned ArduinoJson on host.
set -euo pipefail
cd "$(dirname "$0")/../.."
deps=.pio/libdeps/esp12e/ArduinoJson/src
test -f "$deps/ArduinoJson.h" || { echo "Install/build the pinned PlatformIO dependencies first"; exit 1; }
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
common=(-std=c++17 -O1 -Wno-deprecated-declarations -Itest/settings_host -Iinclude "-I$deps")
g++ "${common[@]}" test/settings_host/test.cpp src/app/SettingsRules.cpp src/app/WidgetLayoutJson.cpp -o "$tmp/settings"
"$tmp/settings"
g++ "${common[@]}" test/settings_host/weather.cpp src/app/WeatherParsing.cpp src/app/SettingsRules.cpp src/app/WidgetLayoutJson.cpp -o "$tmp/weather"
"$tmp/weather"
g++ "${common[@]}" test/settings_host/profiles.cpp src/app/SettingsRules.cpp src/app/WidgetLayoutJson.cpp src/app/AppearanceProfileRules.cpp src/app/SettingsBackup.cpp -o "$tmp/profiles"
"$tmp/profiles"
g++ "${common[@]}" -Itest/profiles_store_host test/profiles_store_host/test.cpp src/app/SettingsRules.cpp src/app/WidgetLayoutJson.cpp src/app/AppearanceProfileRules.cpp src/app/AppearanceProfiles.cpp -o "$tmp/store"
"$tmp/store"
g++ "${common[@]}" test/settings_host/screen_json.cpp src/app/WidgetLayoutJson.cpp -o "$tmp/screen-json"
"$tmp/screen-json"
