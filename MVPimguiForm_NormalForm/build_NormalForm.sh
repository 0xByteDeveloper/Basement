#!/bin/bash
# build_NormalForm.sh — MVPimguiForm_NormalForm (v11.3) derlemesi
# Kullanim: ./build_NormalForm.sh [x64|x86] [variant]
#   variant: 0 = NormalForm (varsayilan), 1..20 = F01..F20 yapisal variantlar
# Gereksinim: zig 0.11+ (PATH'te). Alternatif MSVC yolu icin README.md.
set -e
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
SRC="$SCRIPT_DIR/source"
SHIM="$SCRIPT_DIR/zig_shims"
ARCH=${1:-x64}
V=${2:-0}
OUT="$SCRIPT_DIR/build-$ARCH"
LIBS="$SCRIPT_DIR/Lib/$ARCH"

ZIG=$(command -v zig || true)
if [ -z "$ZIG" ]; then
  echo "HATA: zig bulunamadi. https://ziglang.org/download/ adresinden kurun"
  echo "veya README.md'deki MSVC (VS2022) yolunu kullanin."
  exit 1
fi

if [ "$ARCH" = "x64" ]; then TARGET=x86_64-windows-gnu; else TARGET=x86-windows-gnu; fi

CXXFLAGS="-target $TARGET -std=c++17 -O1 -DNOMINMAX -DWIN32_LEAN_AND_MEAN \
  -I$SHIM -I$SRC -I$SRC/ImGui -I$SHIM/capstone"

NAMES=( "NormalForm" "F01_KoparTak" "F02_Bolge" "F03_ArayaEkle" "F04_Sirala" "F05_Ayirici" \
  "F06_Yuzen" "F07_Havuz" "F08_Yigin" "F09_Izgara" "F10_Aynala" "F11_Katlanir" "F12_Buyut" \
  "F13_OnAyar" "F14_Kalici" "F15_Sabit" "F16_Coklu" "F17_Zincir" "F18_TekTik" "F19_SerbestMDI" "F20_YapiKopya" )
NM=${NAMES[$V]}

DEFS="-DMVP_NORMAL_FORM"
if [ "$V" -gt 0 ]; then DEFS="$DEFS -DMVP_FORM_VARIANT=$V"; fi
mkdir -p "$OUT/obj"

# ---- paylasilan TU'lar (variant'tan bagimsiz, bir kez derlenir)
SHARED="ui_form.cpp ui_form_render.cpp ui_systemtab.cpp GUI_Skills.cpp stb_image.cpp \
  ImGui/imgui.cpp ImGui/imgui_demo.cpp ImGui/imgui_draw.cpp ImGui/imgui_tables.cpp \
  ImGui/imgui_widgets.cpp ImGui/imgui_impl_dx11.cpp ImGui/imgui_impl_win32.cpp"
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

# ---- main.cpp (variant'a ozel: V=0 NormalForm)
echo "== CC main.cpp (variant $V: $NM)"
MO="$OUT/obj/main_v$V.o"
$ZIG c++ $CXXFLAGS $DEFS -c -o "$MO" main.cpp 2> "$OUT/cc_err_main_$V.txt" \
  || { echo "MAIN FAILED v$V"; grep error: "$OUT/cc_err_main_$V.txt" | head -8; exit 1; }

EXE="$OUT/MVPimguiForm_$NM.exe"
echo "== LINK $NM ($ARCH)"
$ZIG c++ -target $TARGET -o "$EXE" \
  "$MO" "$OUT"/obj/ui_form*.o "$OUT"/obj/ui_systemtab*.o "$OUT"/obj/GUI_Skills*.o \
  "$OUT"/obj/stb_image.cpp.o "$OUT"/obj/ImGui_*.o \
  -L$LIBS -lcapstone \
  -ld3d11 -ldxgi -ld3dcompiler_47 -ldwmapi -lpsapi -lcomdlg32 -luser32 -lgdi32 \
  -lopengl32 -limm32 -lwinmm -lversion -lole32 -loleaut32 -luuid -lsetupapi \
  -municode 2> "$OUT/link_err_$V.txt" \
  || { echo "LINK FAILED:"; grep -E "error|undefined" "$OUT/link_err_$V.txt" | head -12; exit 1; }

# ---- GUI subsystem yamasi: konsol(3) -> GUI(2)
if command -v python3 >/dev/null 2>&1; then
  python3 - "$EXE" <<'PYEOF'
import struct, sys
p = sys.argv[1]
data = bytearray(open(p, 'rb').read())
pe_off = struct.unpack('<I', data[0x3c:0x40])[0]
struct.pack_into('<H', data, pe_off + 24 + 68, 2)  # GUI subsystem
open(p, 'wb').write(data)
PYEOF
else
  echo "UYARI: python3 yok — PE subsystem yamasi atlandi."
fi

echo "BUILD OK: $EXE"
