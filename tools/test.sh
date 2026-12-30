#!/bin/sh
set -eu
mkdir -p .pio/host
for source in test/*.cpp; do
    bin=".pio/host/$(basename "$source" .cpp)"
    set -- "$source"
    if [ "$source" = test/poll.cpp ]; then set -- "$@" src/weather.cpp -Itest/fakes; fi
    "${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -pedantic -Iinclude "$@" -o "$bin"
    "$bin"
done
