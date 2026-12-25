#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
deps=.pio/libdeps/esp12e/ArduinoJson/src
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
g++ -std=c++17 -O1 -Wno-deprecated-declarations -Itest/network_host/stubs -Iinclude "-I$deps" test/network_host/test.cpp src/wireless/WiFiManager.cpp src/ntp/NTPClient.cpp -o "$tmp/network"
"$tmp/network"
