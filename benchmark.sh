#!/bin/sh
set -eu
cd "$(dirname "$0")"
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
sed 's@#include "test.hpp"@#include "benchmark.hpp"@' main.cpp > "$dir/benchmark.cpp"
g++ -O2 -I. -std=c++17 -pthread -Iharfbuzz-10.4.0/src font.cpp -Iffmpeg-7.1.1 "$dir/benchmark.cpp" -l:libharfbuzz.so.0 image.cpp -l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 decoder.cpp -o "$dir/bench"
"$dir/bench"
