#!/bin/bash
# Build and run the real-renderer harness: the app's own PE parser, instance
# manager, GUIManager and ImportParser renderer run frame by frame on the
# vendored Dear ImGui with the file the user uploaded. Sanitizers on.
# Usage: test_real_renderers.sh [pe-file]   (default: the uploaded mt2client)
SRC=/home/z/my-project/work/MVPimguiForm
TESTS=$SRC/tests
OUT=/home/z/my-project/work/testbuild/real_renderer
PE=${1:-/home/z/my-project/upload/mt2client_main.exe}
mkdir -p "$OUT/obj" "$OUT/scratch"
BIN="$OUT/real_renderer_harness"

WARN="-std=c++17 -O1 -g -Wall -Wextra -pedantic"
INC="-I$TESTS/win_shim -I$SRC -I$SRC/ImGui -I/home/z/my-project/deps/capstone/include"

IMGUI="imgui.cpp imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp"
KEY=$( (echo "$WARN $INC"; cat $(for f in $IMGUI; do echo "$SRC/ImGui/$f"; done) ) | md5sum | cut -c1-12)

# regenerate the verbatim extraction of main.cpp's renderer layer first
python3 /home/z/my-project/scripts/extract_app_renderers.py > "$OUT/extract.log" 2>&1 || { cat "$OUT/extract.log"; exit 2; }

# the real capstone, built natively once (X86 only, like the Windows build)
CS=/home/z/my-project/deps/capstone
CSLIB="$OUT/capstone/libcapstone.a"
if [ ! -f "$CSLIB" ]; then
  mkdir -p "$OUT/capstone"
  ( cd "$CS" && for f in cs.c utils.c MCInst.c MCInstrDesc.c MCRegisterInfo.c SStream.c Mapping.c \
        arch/X86/X86Module.c arch/X86/X86Disassembler.c arch/X86/X86DisassemblerDecoder.c \
        arch/X86/X86IntelInstPrinter.c arch/X86/X86ATTInstPrinter.c arch/X86/X86InstPrinterCommon.c \
        arch/X86/X86Mapping.c; do
        gcc -O1 -g -c -DCAPSTONE_USE_SYS_DYN_MEM -DCAPSTONE_HAS_X86=1 \
            -I"$CS/include" -I"$CS" -w -o "$OUT/capstone/$(echo "$f" | tr '/' '_').o" "$f" &
    done; wait )
  ar rcs "$CSLIB" "$OUT"/capstone/*.o || exit 2
fi

build() {                       # build <sanitizer-flags> <label>
  local SAN="$1" LABEL="$2" ERR="$OUT/build_err_$LABEL.txt"
  local OBJS=()
  for f in $IMGUI; do
    local o="$OUT/obj/${KEY}_$f.o"
    [ -f "$o" ] || g++ $WARN $INC -w $SAN -c -o "$o" "$SRC/ImGui/$f" 2>> "$ERR" || return 1
    OBJS+=("$o")
  done
  g++ $WARN $INC $SAN -c -o "$OUT/obj/gui_skills.o" "$SRC/GUI_Skills.cpp" 2> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $SAN -c -o "$OUT/obj/ui_designs.o" "$SRC/ui_designs.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $SAN -c -o "$OUT/obj/ui_designs_b.o" "$SRC/ui_designs_b.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $SAN -c -o "$OUT/obj/ui_designs_c.o" "$SRC/ui_designs_c.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $SAN -c -o "$OUT/obj/ui_designs_d.o" "$SRC/ui_designs_d.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $SAN -c -o "$OUT/obj/ui_designs_e.o" "$SRC/ui_designs_e.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $SAN -c -o "$OUT/obj/ui_designs_f.o" "$SRC/ui_designs_f.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $SAN -c -o "$OUT/obj/ui_designs_g.o" "$SRC/ui_designs_g.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $SAN -c -o "$OUT/obj/ui_designs_h.o" "$SRC/ui_designs_h.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $SAN -c -o "$OUT/obj/ui_features.o" "$SRC/ui_features.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $SAN -c -o "$OUT/obj/ui_features2.o" "$SRC/ui_features2.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $SAN -c -o "$OUT/obj/ui_features_bp.o" "$SRC/ui_features_bp.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $WARN $INC $SAN -c -o "$OUT/obj/harness.o" "$TESTS/real_renderer_harness.cpp" 2>> "$OUT/build_err_app.txt" || return 1
  g++ $SAN -o "$BIN.$LABEL" "$OUT/obj/harness.o" "$OUT/obj/gui_skills.o" "$OUT/obj/ui_designs.o" "$OUT/obj/ui_designs_b.o" "$OUT/obj/ui_designs_c.o" "$OUT/obj/ui_designs_d.o" "$OUT/obj/ui_designs_e.o" "$OUT/obj/ui_designs_f.o" "$OUT/obj/ui_designs_g.o" "$OUT/obj/ui_designs_h.o" "$OUT/obj/ui_features.o" "$OUT/obj/ui_features2.o" "$OUT/obj/ui_features_bp.o" "${OBJS[@]}" "$CSLIB" 2> "$OUT/build_err_link.txt" || return 1
  BIN="$BIN.$LABEL"
  return 0
}

if build "-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined" san; then
  echo "== built with address+undefined sanitizers"
elif build "" plain; then
  echo "== built WITHOUT sanitizers"
else
  echo "== BUILD FAILED"
  grep -E "error" "$OUT"/build_err_*.txt | head -40
  exit 2
fi
grep -E "error|warning" "$OUT/build_err_app.txt" | grep -vE "win_shim|shims|pragma comment" | head -25

timeout 120 "$BIN" "$PE" "$OUT/scratch"
RC=$?
[ "$RC" -ne 124 ] || echo "== TIMEOUT -> FAILED"
exit $RC
