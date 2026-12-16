#!/bin/bash
# Assemble the v7 package (source + binaries + docs) and zip it into download/.
# Usage: package_v7.sh        (run after build_project_win.sh x64 and x86)
set -u
ROOT=/home/z/my-project
SRC=$ROOT/work/MVPimguiForm
REL=$ROOT/work/MVPimguiForm_release
ZIP=$ROOT/download/MVPimguiForm_source_and_exe.zip
ERR=0

echo "== source -> $REL/source"
mkdir -p "$REL/source/scripts"
for f in "$SRC"/*; do
  b=$(basename "$f")
  case "$b" in i4MGUILoader.vcxproj*) continue;; esac
  cp -a "$f" "$REL/source/" || ERR=1
done
cp -a "$ROOT"/scripts/*.sh "$ROOT"/scripts/*.py "$REL/source/scripts/" || ERR=1
grep -q "PanelLayout.h" "$REL/source/MVPimguiForm.vcxproj" || \
  sed -i 's|<ClInclude Include="GUI_Skills.h" />|<ClInclude Include="GUI_Skills.h" />\n    <ClInclude Include="PanelLayout.h" />|' "$REL/source/MVPimguiForm.vcxproj"

echo "== binaries (checked against the NEWEST source file, imgui config included)"
STAMP=0
for f in "$SRC"/*.cpp "$SRC"/*.h "$SRC"/ImGui/imconfig.h "$SRC"/ImGui/imgui.h; do
  m=$(stat -c %Y "$f")
  [ "$m" -gt "$STAMP" ] && STAMP=$m
done
for A in x64 x86; do
  IN=$ROOT/work/build-$A/MVPimguiForm.exe
  OUT=$REL/binary/MVPimguiForm_$A.exe
  if [ -f "$IN" ] && [ "$(stat -c %Y "$IN")" -ge "$STAMP" ]; then
    cp -a "$IN" "$OUT" || ERR=1
    echo "   $A: $(file -b "$OUT" | cut -c1-70)  $(stat -c '%s bytes, %y' "$OUT" | cut -c1-46)"
  else
    echo "   $A: NO FRESH BUILD (not packaged)"; rm -f "$OUT"; ERR=1
  fi
done
rm -f "$REL/binary/MVPimguiForm.exe"

echo "== docs"
if [ -f "$REL/CHANGELOG_v7_head.txt" ]; then
  cat "$REL/CHANGELOG_v7_head.txt" "$REL/CHANGELOG_BUGFIXES.txt" > "$REL/CHANGELOG_BUGFIXES.new"
  mv -f "$REL/CHANGELOG_BUGFIXES.new" "$REL/CHANGELOG_BUGFIXES.txt"
  rm -f "$REL/CHANGELOG_v7_head.txt"
fi
if ! grep -q "MVPimguiForm v7" "$REL/README.txt"; then
  { cat <<'EOF'
================================================================================
MVPimguiForm v7  -  crash_log artik cagri zincirini de gosteriyor
================================================================================
Gonderdiginiz iki kayit: cokme EXE'nin degil bir sistem DLL'inin icinde,
strlen-turunde bir tarama bozuk isaretciyle sayfa disina cikiyor (0x00D4F343,
0x00208000). v7'de tanı ağı genisletildi: VEH + yazmaclar + modul adlari +
kod baytlari + yigin taramasi + flight recorder (hangi sekme render
ediliyordu). Cokerse yeni crash_log.txt'i gonderin; offsetleri koda cozup tam
satiri bulurum.

Onceki README:

================================================================================

EOF
  cat "$REL/README.txt"; } > "$REL/README.new" && mv -f "$REL/README.new" "$REL/README.txt"
fi
sed -i 's/^Bu surum (v6): .*/Bu surum (v7): crash_log cagri zinciri + flight recorder ekler (v6 raporlarinin takibi). Detay: CHANGELOG_BUGFIXES.txt./' "$REL/README.txt"

echo "== zip"
rm -f "$ZIP"
( cd "$ROOT/work" && zip -r -q "$ZIP" MVPimguiForm_release -x "*/source/imgui.ini" ) || ERR=1
ls -la "$ZIP"
unzip -l "$ZIP" | tail -1
md5sum "$REL"/binary/*.exe | sed 's|/home/z/my-project/work/MVPimguiForm_release/||'
for f in GUI_Skills.cpp GUI_Skills.h main.cpp GUI_Manager.h PanelLayout.h ImGui/imconfig.h; do
  cmp -s "$SRC/$f" "$REL/source/$f" || { echo "   DIFFERS: $f"; ERR=1; }
done
for A in x64 x86; do
  grep -q "MVPimguiForm crash log (v7)" "$REL/binary/MVPimguiForm_$A.exe" || { echo "   $A lacks the v7 crash log code"; ERR=1; }
done
[ "$ERR" -eq 0 ] && echo "PACKAGE OK" || { echo "PACKAGE INCOMPLETE (see above)"; exit 1; }
