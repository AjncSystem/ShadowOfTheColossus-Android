#!/usr/bin/env bash
# Local trophies (runtime_trophy.c) on a Linux host or WSL: bash tools/test_trophy.sh
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
gcc -std=c11 -O1 -g -fsanitize=address,undefined -Wall -Wextra -pthread -Iapp/src/main/cpp/runtime \
    tests/test_trophy.c app/src/main/cpp/runtime/runtime_event.c -o "$out/trophy-test"
ASAN_OPTIONS=detect_leaks=0 "$out/trophy-test"
gcc -std=gnu11 -O1 -g -w -pthread -Iapp/src/main/cpp/runtime tests/test_save_quiesce.c -o "$out/quiesce-test"
"$out/quiesce-test"
