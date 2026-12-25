#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
deps=.pio/libdeps/esp12e/ArduinoJson/src
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
common=(-std=c++17 -O1 -Wno-deprecated-declarations -Itest/settings_host -Iinclude "-I$deps")
g++ "${common[@]}" test/smart_host/test.cpp src/app/SmartAutomationRules.cpp src/app/SmartTools.cpp src/app/Timer.cpp src/app/SettingsRules.cpp src/app/WidgetLayoutJson.cpp -o "$tmp/smart"
"$tmp/smart"
g++ "${common[@]}" -Itest/profiles_store_host test/smart_host/storage.cpp src/app/SmartAutomationRules.cpp src/app/SmartAutomation.cpp src/app/SettingsRules.cpp src/app/WidgetLayoutJson.cpp -o "$tmp/storage"
"$tmp/storage"
