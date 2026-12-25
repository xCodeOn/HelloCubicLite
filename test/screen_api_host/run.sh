#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
c++ -std=c++17 -O1 -Wno-deprecated-declarations -Itest/screen_api_host -Itest/screen_library_host -Iinclude -I.pio/libdeps/esp12e/ArduinoJson/src test/screen_api_host/test.cpp src/web/ScreenApi.cpp src/app/{ScreenLibrary,ScreenLibraryRules,SettingsRules,SettingsWrite,WidgetLayoutJson}.cpp -o "$tmp/test"
"$tmp/test"
