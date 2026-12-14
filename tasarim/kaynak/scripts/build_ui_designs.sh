#!/bin/bash
# 10 farklı UI tasarım exe'si (x3). Çekirdek bir kez derlenir; her tasarım
# için yalnızca ui_designs.cpp -DUI_DESIGN_BUILD=N ile yeniden derlenir ve
# nesneler yeniden bağlanır. Kullanım: build_ui_designs.sh <arch>
set -e
ZIG=/home/z/my-project/tools/zig/zig
SRC=/home/z/my-project/work/MVPimguiForm
SHIM=/home/z/my-project/work/shims
ARCH=${1:-x64}
OUT=/home/z/my-project/work/build-$ARCH
LIBS=/home/z/my-project/deps/capstone-win-$ARCH

if [ "$ARCH" = "x64" ]; then TARGET=x86_64-windows-gnu; else TARGET=x86-windows-gnu; fi
CXXFLAGS="-target $TARGET -std=c++17 -O1 -DNOMINMAX -DWIN32_LEAN_AND_MEAN \
  -I$SHIM -I$SRC -I$SRC/ImGui -I$SHIM/capstone"

# çekirdek nesneleri garanti et (ui_designs.cpp varsayılan=0 ile derlenir)
if [ ! -f "$OUT/obj/main.cpp.o" ]; then
  bash /home/z/my-project/scripts/build_project_win.sh "$ARCH"
fi

cd "$SRC"
NAMES=( x "D1_KlasikPlus" "D2_SeritAtolyesi" "D3_KomutGuvertesi" "D4_AgacGezgini" "D5_TerminalKokpiti" "D6_BolgeKokpiti" "D7_SekmeTarayici" "D8_IstifAlanlari" "D9_KartAtolyesi" "D10_AnalistIzgarasi" \
  "D11_OdakAkisi" "D12_ZekiAsistan" "D13_SitripPanosu" "D14_HolografikGraf" "D15_KanitMasasi" "D16_KomutaIzgarasi" "D17_DalgaKokpiti" "D18_RadyalKatmanlar" "D19_SenkronLensler" "D20_NebulaHUD" \
  "T1_BuzulVadisi" "T2_ObsidyenArsivi" "T3_AmberCRT" "T4_MakineDairesi" "T5_Origami" "T6_GeceSurusu" "T7_KayitStudyosu" "T8_MetroAgi" "T9_GazeteBaskisi" "T10_KarbonYarisi" \
  "T11_DenizFeneri" "T12_RadyoFrekansi" "T13_Labirent" "T14_KutupIstasyonu" "T15_SinemaPerdesi" \
  "T16_MaviSablonBP" "T17_DevreKartiBP" "T18_ModulerSentezBP" "T19_KuantumGrafikBP" "T20_FabrikaHattiBP" \
  "U1_DengeAtolyesi" "U2_IsiHaritasi" "U3_KurguOdasi" "U4_KomutFeneri" "U5_SozlukIndeksi" \
  "U6_Tekerlek" "U7_KaranlikOda" "U8_Gezgin" "U9_GozetimDuvari" "U10_BasamakPanosu" \
  "U11_GokyuzuTerasi" "U12_SunumSahnesi" "U13_VintageRadyo" "U14_GeceLambasi" "U15_BuluntuPanosu" \
  "U16_RadarGezgini" "U17_Masaustu" "U18_PanoramaVadisi" "U19_AynaSalonu" "U20_KomutaKursesu" )
mkdir -p "$OUT/designs"

# tasarım bağımsız nesneler: ui_designs.cpp.o hariç hepsi
CORE_OBJS=$(ls "$OUT"/obj/*.o | grep -v "ui_designs.cpp.o" | tr '\n' ' ')

for N in $(seq 1 60); do
  NAME=${NAMES[$N]}
  OBJ="$OUT/designs/ui_designs_$N.o"
  EXE="$OUT/designs/MVPimguiForm_$NAME.exe"
  echo "== DESIGN $N: $NAME"
  $ZIG c++ $CXXFLAGS -DUI_DESIGN_BUILD=$N -c -o "$OBJ" ui_designs.cpp 2> "$OUT/designs/cc_err_$N.txt"
  $ZIG c++ -target $TARGET -o "$EXE" $CORE_OBJS "$OBJ" \
    -L$LIBS -lcapstone \
    -ld3d11 -ldxgi -ld3dcompiler_47 -ldwmapi -lpsapi -lcomdlg32 -luser32 -lgdi32 \
    -lopengl32 -limm32 -lwinmm -lversion -lole32 -loleaut32 -luuid -lsetupapi \
    -municode 2> "$OUT/designs/link_err_$N.txt"
  python3 - "$EXE" <<'PYEOF'
import struct, sys
p = sys.argv[1]
data = bytearray(open(p,'rb').read())
pe_off = struct.unpack('<I', data[0x3c:0x40])[0]
struct.pack_into('<H', data, pe_off + 24 + 68, 2)  # GUI subsystem
open(p,'wb').write(data)
PYEOF
  ls -la "$EXE" | awk '{print "   " $9 " " $5 " bytes"}'
done
echo "== all 60 design exes in $OUT/designs/"
