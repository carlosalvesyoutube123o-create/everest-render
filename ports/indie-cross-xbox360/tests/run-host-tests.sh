#!/usr/bin/env sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
OUT="/tmp/icx360-host-tests"

cc -std=c17 -Wall -Wextra -Werror \
  -I"$ROOT/include" \
  "$ROOT/tests/host_tests.c" \
  "$ROOT/src/icx360_input.c" \
  "$ROOT/src/icx360_assets.c" \
  "$ROOT/src/icx360_atlas.c" \
  "$ROOT/src/icx360_rhythm.c" \
  "$ROOT/src/icx360_chart.c" \
  "$ROOT/src/icx360_audio.c" \
  -o "$OUT"

"$OUT"
