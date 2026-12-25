#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")/../.."
sdk=${ESP8266_FRAMEWORK_DIR:-${PLATFORMIO_CORE_DIR:-$HOME/.platformio}/packages/framework-arduinoespressif8266}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base="$sdk/libraries/ESP8266WiFi/src"
python3 scripts/patch_sdk_esp8266.py --standalone "$base/ESP8266WiFiScan.cpp" "$work/patched-scan.cpp"
python3 scripts/patch_sdk_esp8266.py --standalone "$base/WiFiClientSecureBearSSL.cpp" "$work/patched-tls.cpp"
python3 scripts/patch_sdk_esp8266.py --standalone "$base/WiFiClient.cpp" "$work/patched-tcp.cpp"
python3 test/sdk_patch_host/test_sdk_patch.py "$work/patched-scan.cpp" "$work/patched-tls.cpp" "$work/patched-tcp.cpp"
