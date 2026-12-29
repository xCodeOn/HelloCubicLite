#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
deps=.pio/libdeps/esp12e/ArduinoJson/src
if [[ ! -d "$deps" ]]; then deps="${ARDUINOJSON_SRC:?Set ARDUINOJSON_SRC to pinned ArduinoJson 7.4.2 src}"; fi
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
for f in Arduino.h BearSSLHelpers.h EEPROM.h ESP8266WiFi.h Logger.h user_interface.h; do cp "test/settings_write_host/stubs/$f" "$tmp/"; done
g++ -std=c++17 -O1 -Wno-deprecated-declarations -Itest/wifi_persistence_host/stubs -I"$tmp" -Iinclude -I"$deps" test/wifi_persistence_host/test.cpp src/config/ConfigManager.cpp src/config/SecureStorage.cpp -lcrypto -o "$tmp/test"
"$tmp/test"
