#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
d="$(mktemp -d)"
trap 'rm -f "$d/radar"; rmdir "$d"' EXIT
"${CC:-cc}" -std=c11 -O2 -Isrc tests/minimap_route_test.c \
  src/hud/minimap.c src/hud/minimap_route.c -lm -o "$d/radar"
"$d/radar"
