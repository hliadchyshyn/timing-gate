#!/bin/sh
# Tests of lib/core on a PC. Needs g++ and git.
set -eu
cd "$(dirname "$0")/.."
json=.pio/test/ArduinoJson
[ -d "$json" ] || git clone -q -c advice.detachedHead=false --depth 1 -b v7.4.2 https://github.com/bblanchon/ArduinoJson "$json"
g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined -Ilib/core -isystem "$json/src" \
  test/core_test.cpp lib/core/*.cpp -o .pio/test/core_test
.pio/test/core_test
