#!/bin/sh
# Desktop C++ logic test only. Does not build or upload an ESP32 app.
set -eu
cd "$(dirname "$0")/.."
temp_dir=$(mktemp -d)
trap 'rm -rf "$temp_dir"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -Itests/arduino_shim -I"$temp_dir" tests/test_runtime.cpp -o "$temp_dir/run"
"$temp_dir/run"
