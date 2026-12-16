#!/bin/bash
# build_KlasikX.sh — MVPimguiForm_YeniNesilX_F9 (= KlasikX, tasarim 61) derlemesi
# Kullanim: ./build_KlasikX.sh [x64|x86]   (varsayilan: x64)
# Gereksinim: zig 0.11+ (PATH'te). Alternatif MSVC yolu icin README.md.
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

if [ "$ARCH" = "x64" ]; then TARGET=x86_64-windows-gnu; else TARGET=x86-windows-gnu; fi

CXXFLAGS="-target $TARGET -std=c++17 -O1 -DNOMINMAX -DWIN32_LEAN_AND_MEAN \
  -I$SHIM -I$SRC -I$SRC/ImGui -I$SHIM/capstone"

mkdir -p "$OUT/obj"

# ---- cekirdek TU'lar (tasarimdan bagimsiz)
CORE="main.cpp GUI_Skills.cpp stb_image.cpp \
  ui_designs_b.cpp ui_designs_c.cpp ui_designs_d.cpp ui_designs_e.cpp ui_designs_f.cpp \
  ui_designs_g.cpp ui_designs_h.cpp ui_designs_i.cpp ui_designs_j.cpp ui_designs_x.cpp \
  ui_features.cpp ui_features2.cpp ui_features_bp.cpp \
  ImGui/imgui.cpp ImGui/imgui_demo.cpp ImGui/imgui_draw.cpp ImGui/imgui_tables.cpp \
  ImGui/imgui_widgets.cpp ImGui/imgui_impl_dx11.cpp ImGui/imgui_impl_win32.cpp"
cd "$SRC"
FAIL=0
for f in $CORE; do
  o="$OUT/obj/$(echo "$f" | tr '/' '_').o"
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ]; then
    echo "== CC $f"
    if ! $ZIG c++ $CXXFLAGS -c -o "$o" "$f" 2> "$OUT/cc_err_$(basename $f).txt"; then
      echo "   FAILED:"; grep -E "error:" "$OUT/cc_err_$(basename $f).txt" | head -8; FAIL=1
    fi
  fi
done
[ $FAIL -eq 0 ] || { echo "COMPILE FAILED"; exit 1; }

# ---- tasarim TU'su: KLASIKX SECILI (tasarim 61)
# 61 = "KlasikX — KLASIK + x1 sol ray + x2 ciron daralt + x3 alan modlari"
# F9 ile acilan canli tasarim secicisinde bu indeks varsayilan secili gelir.
echo "== CC ui_designs.cpp (-DUI_DESIGN_BUILD=61: KlasikX secili)"
$ZIG c++ $CXXFLAGS -DUI_DESIGN_BUILD=61 -c -o "$OUT/obj/ui_designs.cpp.o" ui_designs.cpp \
  2> "$OUT/cc_err_ui_designs.txt" \
  || { echo "DESIGN FAILED"; grep error: "$OUT/cc_err_ui_designs.txt" | head -8; exit 1; }

# ---- link (cekirdek + tasarim 61) — orijinal build_ui_designs.sh sirasiyla
CORE_OBJS=$(ls "$OUT"/obj/*.o | grep -v "ui_designs.cpp.o" | tr '\n' ' ')
EXE="$OUT/MVPimguiForm_YeniNesilX_F9.exe"
echo "== LINK MVPimguiForm_YeniNesilX_F9 ($ARCH)"
$ZIG c++ -target $TARGET -o "$EXE" $CORE_OBJS "$OUT/obj/ui_designs.cpp.o" \
  -L$LIBS -lcapstone \
  -ld3d11 -ldxgi -ld3dcompiler_47 -ldwmapi -lpsapi -lcomdlg32 -luser32 -lgdi32 \
  -lopengl32 -limm32 -lwinmm -lversion -lole32 -loleaut32 -luuid -lsetupapi \
  -municode 2> "$OUT/link_err.txt" \
  || { echo "LINK FAILED:"; grep -E "error|undefined" "$OUT/link_err.txt" | head -12; exit 1; }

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
echo "Not: exe'de F9'e bas -> 82 duzenin canli secicisi acilir; secili tasarim KlasikX (61)."
