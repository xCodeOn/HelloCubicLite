#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
core=${PLATFORMIO_CORE_DIR:-../.pio-core}
sdk="$core/packages/framework-arduinoespressif8266/tools/sdk/ssl/bearssl"
if [[ ! -f "$sdk/src/x509/x509_decoder.c" ]];then sdk="$HOME/.platformio/packages/framework-arduinoespressif8266/tools/sdk/ssl/bearssl";fi
test -f "$sdk/src/x509/x509_decoder.c"
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
python scripts/generate_weather_trust.py data/certs.ar "$tmp/anchors.h"
cmp include/app/WeatherTrustData.h "$tmp/anchors.h"
cc -std=c99 -O2 -Itest/weather_trust_host/stubs -I"$sdk/inc" -I"$sdk/src" -c "$sdk/src/x509/x509_decoder.c" -o "$tmp/decoder.o"
c++ -std=c++17 -O2 -Wno-deprecated-declarations -Itest/weather_trust_host/stubs -Iinclude -I"$sdk/inc" test/weather_trust_host/verify.cpp "$tmp/decoder.o" -lcrypto -o "$tmp/verify"
"$tmp/verify"
