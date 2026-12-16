#!/bin/bash
# Build and run the native regression test for PanelLayout.h (the column /
# splitter arithmetic GUISkills uses). No Windows needed.
# Usage: test_panel_layout.sh
SRC=/home/z/my-project/work/MVPimguiForm
OUT=/home/z/my-project/work/testbuild
mkdir -p "$OUT"
BIN="$OUT/panel_layout_test"
WARN="-std=c++17 -O1 -Wall -Wextra -pedantic"
if g++ $WARN -g -fsanitize=address,undefined -fno-omit-frame-pointer -o "$BIN" "$SRC/tests/panel_layout_test.cpp" 2> "$OUT/build_err.txt"; then
  echo "== built with address+undefined sanitizers"
elif g++ $WARN -g -o "$BIN" "$SRC/tests/panel_layout_test.cpp" 2> "$OUT/build_err.txt"; then
  echo "== built without sanitizers (not available in this toolchain)"
else
  echo "== BUILD FAILED"; head -40 "$OUT/build_err.txt"; exit 1
fi
grep -E "warning|error" "$OUT/build_err.txt" | head -20
"$BIN"
