#!/bin/bash
# build_F9.sh — MVPimguiForm_YeniNesilX_F9 derlemesi (v12)
# Kullanim: ./build_F9.sh [x64|x86]   (varsayilan: x64)
# Gereksinim: zig 0.11+ (PATH'te) — test edilmis derleme yolu.
# Alternatif: source/MVPimguiForm.vcxproj + VS2022 (README.md'ye bak).
set -e
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
SRC="$SCRIPT_DIR/source"
SHIM="$SCRIPT_DIR/zig_shims"
ARCH=${1:-x64}
OUT="$SCRIPT_DIR/build-$ARCH"
LIBS="$SCRIPT_DIR/Lib/$ARCH"

ZIG=$(command -v zig || true)
if [ -z "$ZIG" ]; then
  echo "HATA: zig bulunamadi. https://ziglang.org/download/ adresinden kurun"
  echo "veya README.md'deki MSVC (VS2022) yolunu kullanin."
  exit 1
fi

if [ "$ARCH" = "x64" ]; then TARGET=x86_64-windows-gnu; else TARGET=i686-windows-gnu; fi

CXXFLAGS="-target $TARGET -std=c++17 -O1 -DNOMINMAX -DWIN32_LEAN_AND_MEAN \
  -I$SHIM -I$SRC -I$SRC/ImGui -I$SHIM/capstone"

DEFS="-DMVP_NORMAL_FORM -DMVP_FORM_VARIANT=9"
mkdir -p "$OUT/obj"

# ---- paylasilan TU'lar
SHARED="ui_form.cpp ui_form_render.cpp ui_systemtab.cpp GUI_Skills.cpp stb_image.cpp ImGui/imgui.cpp ImGui/imgui_demo.cpp ImGui/imgui_draw.cpp ImGui/imgui_tables.cpp ImGui/imgui_widgets.cpp ImGui/imgui_impl_dx11.cpp ImGui/imgui_impl_win32.cpp"
cd "$SRC"
FAIL=0
for f in $SHARED; do
  o="$OUT/obj/$(echo "$f" | tr '/' '_').o"
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ]; then
    echo "== CC $f"
    if ! $ZIG c++ $CXXFLAGS -c -o "$o" "$f" 2> "$OUT/cc_err_$(basename $f).txt"; then
      echo "   FAILED:"; grep -E "error:" "$OUT/cc_err_$(basename $f).txt" | head -8; FAIL=1
    fi
  fi
done
[ $FAIL -eq 0 ] || { echo "COMPILE FAILED"; exit 1; }

# ---- main.cpp (F9 = Izgara, variant 9)
echo "== CC main.cpp (YeniNesilX_F9: variant 9 Izgara)"
$ZIG c++ $CXXFLAGS $DEFS -c -o "$OUT/obj/main_F9.o" main.cpp 2> "$OUT/cc_err_main_F9.txt" \
  || { echo "MAIN FAILED"; grep error: "$OUT/cc_err_main_F9.txt" | head -8; exit 1; }

EXE="$OUT/MVPimguiForm_YeniNesilX_F9.exe"
echo "== LINK MVPimguiForm_YeniNesilX_F9 ($ARCH)"
$ZIG c++ -target $TARGET -o "$EXE" \
  "$OUT/obj/main_F9.o" "$OUT"/obj/ui_form*.o "$OUT"/obj/ui_systemtab*.o "$OUT"/obj/GUI_Skills*.o \
  "$OUT"/obj/stb_image.cpp.o "$OUT"/obj/ImGui_*.o \
  -L$LIBS -lcapstone \
  -ld3d11 -ldxgi -ld3dcompiler_47 -ldwmapi -lpsapi -lcomdlg32 -luser32 -lgdi32 \
  -lopengl32 -limm32 -lwinmm -lversion -lole32 -loleaut32 -luuid -lsetupapi \
  -municode 2> "$OUT/link_err_F9.txt" \
  || { echo "LINK FAILED:"; grep -E "error|undefined" "$OUT/link_err_F9.txt" | head -12; exit 1; }

# ---- GUI subsystem yamasi: konsol(3) -> GUI(2)
if command -v python3 >/dev/null 2>&1; then
  python3 - "$EXE" <<'PYEOF'
import struct, sys
p = sys.argv[1]
data = bytearray(open(p, 'rb').read())
pe_off = struct.unpack('<I', data[0x3c:0x40])[0]
opt_off = pe_off + 24
struct.pack_into('<H', data, opt_off+68, 2)
open(p, 'wb').write(data)
PYEOF
else
  echo "UYARI: python3 yok — PE subsystem yamasi atlandi (konsol penceresi acilabilir)."
fi

echo "BUILD OK: $EXE"
