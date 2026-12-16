#!/bin/bash
# Assemble the v8 package (source + binaries + docs) and zip it into download/.
# Usage: package_v8.sh        (run after build_project_win.sh x64 and x86)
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
if [ -f "$REL/CHANGELOG_v8_head.txt" ]; then
  cat "$REL/CHANGELOG_v8_head.txt" "$REL/CHANGELOG_BUGFIXES.txt" > "$REL/CHANGELOG_BUGFIXES.new"
  mv -f "$REL/CHANGELOG_BUGFIXES.new" "$REL/CHANGELOG_BUGFIXES.txt"
  rm -f "$REL/CHANGELOG_v8_head.txt"
fi
if ! grep -q "MVPimguiForm v8" "$REL/README.txt"; then
  { cat <<'EOF'
================================================================================
MVPimguiForm v8  -  kok neden bulundu: x86'da %llX + size_t va_arg kaymasi
================================================================================
Sections renderer'inin "Base: ... Size: 0x%llX" satiri, 32-bit derlemede 4
baytlik size_t'yi 8 bayt okuyordu: takip eden %s yigindaki cop degeri
isaretci sanarak okunuyor ve ucrtbase.dll icinde strnlen cokmesi yapiyordu.
v6/v7 loglari bunu ispatladi; v8'de donusum eklendi ve ayni hata sinifi
koda tarandi (2 yer daha duzeltildi). Ayrica layout.cfg (CRLF) geri yukleme
her panelin son sekmesini yutuyordu - duzeltildi. Detay:
CHANGELOG_BUGFIXES.txt.

Onceki README (v7):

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
  grep -q "MVPimguiForm crash log (v8)" "$REL/binary/MVPimguiForm_$A.exe" || { echo "   $A lacks the v7 crash log code"; ERR=1; }
done
[ "$ERR" -eq 0 ] && echo "PACKAGE OK" || { echo "PACKAGE INCOMPLETE (see above)"; exit 1; }
