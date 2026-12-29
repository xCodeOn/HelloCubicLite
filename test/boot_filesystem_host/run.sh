#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
g++ -std=c++17 -O2 -Iinclude test/boot_filesystem_host/test.cpp -o "$tmp/test"
"$tmp/test" test/boot_filesystem_host/fixtures/v1.1.8-index.html test/boot_filesystem_host/fixtures/v1.1.9-index.html data/web/index.html
