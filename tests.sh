#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/src"
if grep -En "BitBlt|StretchBlt|GetPixel|GetDIBits|CreateDIBSection|PrintWindow|DuplicateOutput|CAPTUREBLT" *.h plugin.c; then
  echo "Desktop capture operation found" >&2
  exit 1
fi
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for profile in 184995840 185020416; do
  for suite in test test_signals test_power test_pose test_panel test_pressure test_mouse test_gym test_parity test_startup test_bridge test_activation test_fallback; do
    gcc -std=c11 -O0 -DTEST_SIZE="$profile" "$suite.c" -lm -o "$out/$suite"
    "$out/$suite" > "$out/$suite.log"
    tail -1 "$out/$suite.log"
    if [ "$suite" = test_bridge ]; then "$out/$suite" early; fi
  done
done
