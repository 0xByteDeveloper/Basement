#!/bin/bash
# Compile MVPimguiForm project -> MVPimguiForm.exe (x86_64-windows-gnu)
set -e
ZIG=/home/z/my-project/tools/zig/zig
SRC=/home/z/my-project/work/MVPimguiForm
SHIM=/home/z/my-project/work/shims
OUT=/home/z/my-project/work/build
LIBS=/home/z/my-project/deps/capstone-build
mkdir -p "$OUT/obj"

CXXFLAGS="-target x86_64-windows-gnu -std=c++17 -O1 -g -DNOMINMAX -DWIN32_LEAN_AND_MEAN -DUNICODE -D_UNICODE \
  -I$SHIM -I$SRC -I$SRC/ImGui -I$SHIM/capstone"

SRCS="main.cpp GUI_Skills.cpp stb_image.cpp ImGui/imgui.cpp ImGui/imgui_demo.cpp ImGui/imgui_draw.cpp ImGui/imgui_tables.cpp ImGui/imgui_widgets.cpp ImGui/imgui_impl_dx11.cpp ImGui/imgui_impl_win32.cpp"

cd "$SRC"
for f in $SRCS; do
  o="$OUT/obj/$(echo "$f" | tr '/' '_').o"
  echo "== CC $f"
  $ZIG c++ $CXXFLAGS -c -o "$o" "$f" 2>&1 | head -40
done

echo "== LINK"
$ZIG c++ -target x86_64-windows-gnu -o "$OUT/MVPimguiForm.exe" \
  "$OUT"/obj/*.o \
  -L$LIBS -lcapstone \
  -ld3d11 -ldxgi -ld3dcompiler_47 -ldwmapi -lpsapi -lcomdlg32 -luser32 -lgdi32 -lopengl32 -limm32 -lwinmm -lversion -lole32 -loleaut32 -luuid -lsetupapi -municode 2>&1 | head -40

# Patch PE subsystem: console(3) -> windows GUI(2), so no console window opens
python3 - "$OUT/MVPimguiForm.exe" <<'PYEOF'
import struct, sys
p = sys.argv[1]
data = bytearray(open(p,'rb').read())
pe_off = struct.unpack('<I', data[0x3c:0x40])[0]
opt_off = pe_off + 24
sub = struct.unpack('<H', data[opt_off+68:opt_off+70])[0]
print('old subsystem:', sub)
struct.pack_into('<H', data, opt_off+68, 2)  # IMAGE_SUBSYSTEM_WINDOWS_GUI
open(p,'wb').write(data)
print('new subsystem: 2 (GUI)')
PYEOF
file "$OUT/MVPimguiForm.exe"
