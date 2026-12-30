#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/src"
mkdir -p ../plugins
python -m ziglang cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Werror -shared -s plugin.c -o ../plugins/Gentle.asi -luser32
