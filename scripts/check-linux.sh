#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
cmake -S linux -B linux/build -DCMAKE_BUILD_TYPE=Release
cmake --build linux/build -j2
ctest --test-dir linux/build --output-on-failure
if [ "${1:-}" = --real ]; then
    xvfb-run -a linux/build/test-app --real
fi
