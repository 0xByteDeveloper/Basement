#!/bin/bash
# Compile MVPimguiForm project -> MVPimguiForm.exe (Windows GUI)
# Usage: build_project_win.sh <arch>   (arch = x64 | x86)
set -e
ZIG=/home/z/my-project/tools/zig/zig
SRC=/home/z/my-project/work/MVPimguiForm
SHIM=/home/z/my-project/work/shims
ARCH=${1:-x64}
OUT=/home/z/my-project/work/build-$ARCH
LIBS=/home/z/my-project/deps/capstone-win-$ARCH
mkdir -p "$OUT/obj"

if [ "$ARCH" = "x64" ]; then
  TARGET=x86_64-windows-gnu
else
  TARGET=x86-windows-gnu
fi

CXXFLAGS="-target $TARGET -std=c++17 -O1 -DNOMINMAX -DWIN32_LEAN_AND_MEAN \
  -I$SHIM -I$SRC -I$SRC/ImGui -I$SHIM/capstone"

SRCS="main.cpp GUI_Skills.cpp ui_designs.cpp ui_designs_b.cpp ui_designs_c.cpp ui_designs_d.cpp ui_designs_e.cpp ui_designs_f.cpp ui_designs_g.cpp ui_designs_h.cpp ui_features.cpp ui_features2.cpp ui_features_bp.cpp stb_image.cpp ImGui/imgui.cpp ImGui/imgui_demo.cpp ImGui/imgui_draw.cpp ImGui/imgui_tables.cpp ImGui/imgui_widgets.cpp ImGui/imgui_impl_dx11.cpp ImGui/imgui_impl_win32.cpp"

cd "$SRC"
FAIL=0
for f in $SRCS; do
  o="$OUT/obj/$(echo "$f" | tr '/' '_').o"
  echo "== CC $f"
  if ! $ZIG c++ $CXXFLAGS -c -o "$o" "$f" 2> "$OUT/cc_err_$(basename $f).txt"; then
    echo "   FAILED - errors:"
    grep -E "error:" "$OUT/cc_err_$(basename $f).txt" | head -10
    FAIL=1
  fi
done
[ $FAIL -eq 0 ] || { echo "COMPILE FAILED"; exit 1; }

echo "== LINK ($ARCH)"
if ! $ZIG c++ -target $TARGET -o "$OUT/MVPimguiForm.exe" \
  "$OUT"/obj/*.o \
  -L$LIBS -lcapstone \
  -ld3d11 -ldxgi -ld3dcompiler_47 -ldwmapi -lpsapi -lcomdlg32 -luser32 -lgdi32 \
  -lopengl32 -limm32 -lwinmm -lversion -lole32 -loleaut32 -luuid -lsetupapi \
  -municode 2> "$OUT/link_err.txt"; then
  echo "LINK FAILED:"
  grep -E "error|undefined" "$OUT/link_err.txt" | head -15
  exit 1
fi

# Patch PE subsystem: console(3) -> windows GUI(2)
python3 - "$OUT/MVPimguiForm.exe" <<'PYEOF'
import struct, sys
p = sys.argv[1]
data = bytearray(open(p,'rb').read())
pe_off = struct.unpack('<I', data[0x3c:0x40])[0]
opt_off = pe_off + 24
struct.pack_into('<H', data, opt_off+68, 2)  # IMAGE_SUBSYSTEM_WINDOWS_GUI
open(p,'wb').write(data)
print('subsystem patched -> GUI')
PYEOF
file "$OUT/MVPimguiForm.exe"
ls -la "$OUT/MVPimguiForm.exe"
echo "BUILD OK ($ARCH)"
