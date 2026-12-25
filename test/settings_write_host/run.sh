#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
deps=.pio/libdeps/esp12e/ArduinoJson/src
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
g++ -std=c++17 -O1 -Wno-deprecated-declarations -Itest/settings_write_host/stubs -Itest/profiles_store_host -Iinclude "-I$deps" test/settings_write_host/test.cpp src/app/SettingsWrite.cpp src/app/Settings.cpp src/app/SettingsRules.cpp src/app/WidgetLayoutJson.cpp src/config/SecureStorage.cpp -lcrypto -o "$tmp/test"
"$tmp/test"
