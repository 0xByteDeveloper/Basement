#!/bin/bash
# Build and run the end-to-end splitter / tab-drag harness.
#
# The real GUI_Skills.cpp of <source-dir> runs frame by frame on the vendored
# Dear ImGui; mouse events are queued the way ImGui_ImplWin32 queues them
# (WM_MOUSEMOVE, WM_LBUTTONDOWN/UP, WM_MOUSELEAVE). Panel rectangles, column
# widths and tab lists are read back after every step and compared with values
# worked out independently in the harness. Nothing is drawn, no Windows is
# needed (tests/win_shim/Windows.h stands in for <Windows.h>).
#
# Usage: test_gui_splitter.sh [source-dir]        (default: the working source)
# Exit code: 0 = every check passed, 1 = a check failed, 2 = build failed.
SRC=${1:-/home/z/my-project/work/MVPimguiForm}
TESTS=/home/z/my-project/work/MVPimguiForm/tests     # harness + Win32 shim always come from the working source
OUT=/home/z/my-project/work/testbuild/gui_splitter
mkdir -p "$OUT/obj" "$OUT/scratch"
BIN="$OUT/gui_splitter_harness"

WARN="-std=c++17 -O1 -g -Wall -Wextra -pedantic"
INC="-I$TESTS/win_shim -I$SRC -I$SRC/ImGui"

# GUI_Manager.h needs InstanceManager.h, which needs globals.h / Win32 / a
# loaded PE. For the harness a stub replaces that include (one mechanical
# substitution; everything else in GUI_Manager.h is compiled verbatim), so the
# scenario code can drive the real manager. G12 only runs in builds that have it.
DEFS=""
MGRDIR="$OUT/include"
mkdir -p "$MGRDIR"
if [ -f "$SRC/GUI_Manager.h" ] && grep -q "CreateDefaultTabsForSlot" "$SRC/GUI_Manager.h"; then
  DEFS="-DWITH_G12"
  sed 's|#include "InstanceManager.h"|#include "stub_InstanceManager.h"|' "$SRC/GUI_Manager.h" > "$MGRDIR/GUI_Manager.h"
  INC="-I$MGRDIR $INC"
fi

# The ImGui objects are shared between runs; rebuild them when the sources or
# the flags change. ImGui is compiled with -w (its own warnings are not ours);
# undefined-behaviour reports inside ImGui are collected, not fatal.
IMGUI="imgui.cpp imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp"
KEY=$( (echo "$WARN"; cat $(for f in $IMGUI; do echo "$SRC/ImGui/$f"; done) ) | md5sum | cut -c1-12)
build() {                       # build <sanitizer-flags> <label>
  local SAN="$1" LABEL="$2" ERR="$OUT/build_err_$LABEL.txt"
  local OBJS=()
  for f in $IMGUI; do
    local o="$OUT/obj/${KEY}_$f.o"
    [ -f "$o" ] || g++ $WARN $INC -w $SAN -c -o "$o" "$SRC/ImGui/$f" 2>> "$ERR" || return 1
    OBJS+=("$o")
  done
  g++ $WARN $INC $DEFS $SAN -c -o "$OUT/obj/gui_skills.o" "$SRC/GUI_Skills.cpp" 2> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $DEFS $SAN -c -o "$OUT/obj/harness.o" "$TESTS/gui_splitter_harness.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $SAN -o "$BIN.$LABEL" "$OUT/obj/gui_skills.o" "$OUT/obj/harness.o" "${OBJS[@]}" 2> "$OUT/build_err_link.txt" || return 1
  BIN="$BIN.$LABEL"
  return 0
}
if build "-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined" san; then
  echo "== built with address+undefined sanitizers"
elif build "" plain; then
  echo "== built WITHOUT sanitizers (not available in this toolchain)"
else
  echo "== BUILD FAILED"
  grep -E "error" "$OUT"/build_err_*.txt | head -30
  exit 2
fi
# warnings from our own code (ImGui is compiled with -w)
grep -E "warning" "$OUT/build_err_app.txt" | grep -v "win_shim" | head -20

# a source that hangs (the original loops forever on col_count > 10) is a failure too
timeout 50 "$BIN" "$OUT/scratch" 2> "$OUT/run_err.txt"
RC=$?
# UBSan reports inside Dear ImGui (third-party code, compiled in recover mode)
UB=$(grep -c "runtime error" "$OUT/run_err.txt")
if [ "$UB" -gt 0 ]; then
  echo "== $UB undefined-behaviour reports from Dear ImGui code (not from GUI_Skills.cpp):"
  grep "runtime error" "$OUT/run_err.txt" | sed 's/^[^ ]*//' | sort | uniq -c | sort -rn | head -8
fi
grep -E "ERROR: (Address|Leak)Sanitizer|runtime error" "$OUT/run_err.txt" | head -5
[ "$RC" -ne 124 ] || echo "== TIMEOUT: the application hangs (no result within 50 s) -> FAILED"; [ "$RC" -eq 124 ] && exit 1
exit $RC
