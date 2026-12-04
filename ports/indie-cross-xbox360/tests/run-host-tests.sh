#!/usr/bin/env sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
OUT="/tmp/icx360-host-tests"
OBJ="/tmp/icx360-host-objects"
mkdir -p "$OBJ"

CFLAGS="-std=c17 -Wall -Wextra -Werror -I$ROOT/include"

# Compile the target entry point against minimal XSDK declarations so syntax
# and warning regressions in main.c are caught by the host workflow as well.
cc $CFLAGS -I"$ROOT/tests/stubs" -fsyntax-only "$ROOT/src/main.c"
cc $CFLAGS -I"$ROOT/tests/stubs" -fsyntax-only "$ROOT/src/icx360_character.c"

cc $CFLAGS -c "$ROOT/tests/host_tests.c" -o "$OBJ/tests.o"
cc $CFLAGS -c "$ROOT/src/icx360_hud.c" -o "$OBJ/hud.o"
cc $CFLAGS -c "$ROOT/src/icx360_catalog.c" -o "$OBJ/catalog.o"
cc $CFLAGS -c "$ROOT/src/icx360_input.c" -o "$OBJ/input.o"
cc $CFLAGS -c "$ROOT/src/icx360_assets.c" -o "$OBJ/assets.o"
cc $CFLAGS -c "$ROOT/src/icx360_atlas.c" -o "$OBJ/atlas.o"
cc $CFLAGS -c "$ROOT/src/icx360_rhythm.c" -o "$OBJ/rhythm.o"
cc $CFLAGS -c "$ROOT/src/icx360_chart.c" -o "$OBJ/chart.o"
cc $CFLAGS -c "$ROOT/src/icx360_timeline.c" -o "$OBJ/timeline.o"
cc $CFLAGS -c "$ROOT/src/icx360_camera.c" -o "$OBJ/camera.o"
cc $CFLAGS -c "$ROOT/src/icx360_battle.c" -o "$OBJ/battle.o"
cc $CFLAGS -c "$ROOT/src/icx360_dodge.c" -o "$OBJ/dodge.o"
cc $CFLAGS -c "$ROOT/src/icx360_save.c" -o "$OBJ/save.o"
cc $CFLAGS -c "$ROOT/src/icx360_script.c" -o "$OBJ/script.o"
cc $CFLAGS -c "$ROOT/src/icx360_scripts_data.c" -o "$OBJ/scripts_data.o"
cc $CFLAGS -c "$ROOT/src/icx360_audio.c" -o "$OBJ/audio.o"
cc $CFLAGS -c "$ROOT/src/icx360_song.c" -o "$OBJ/song.o"
cc $CFLAGS -c "$ROOT/src/icx360_session.c" -o "$OBJ/session.o"
cc -std=c17 -w -I"$ROOT/include" -c "$ROOT/src/icx360_ogg.c" -o "$OBJ/ogg.o"

cc "$OBJ/tests.o" "$OBJ/hud.o" "$OBJ/catalog.o" "$OBJ/input.o" "$OBJ/assets.o" "$OBJ/atlas.o" \
  "$OBJ/rhythm.o" "$OBJ/chart.o" "$OBJ/timeline.o" "$OBJ/camera.o" "$OBJ/battle.o" "$OBJ/dodge.o" "$OBJ/save.o" "$OBJ/script.o" "$OBJ/scripts_data.o" "$OBJ/audio.o" "$OBJ/song.o" \
  "$OBJ/session.o" "$OBJ/ogg.o" -lm -o "$OUT"

"$OUT"

python3 -m unittest discover -s "$ROOT/tools" -p "test_*.py"
