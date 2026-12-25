#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
g++ -std=c++17 -O1 -fsanitize=undefined -Itest/optional_auth_host -Iinclude test/optional_auth_host/test.cpp src/app/OptionalAuth.cpp -o "$work/test"
"$work/test"
