#!/bin/bash
# Assemble the v5 package (source + binaries + docs) and zip it into download/.
# Usage: package_v5.sh        (run after build_project_win.sh x64 and x86)
set -u
ROOT=/home/z/my-project
SRC=$ROOT/work/MVPimguiForm
REL=$ROOT/work/MVPimguiForm_release
ZIP=$ROOT/download/MVPimguiForm_source_and_exe.zip
ERR=0

echo "== source -> $REL/source"
mkdir -p "$REL/source/scripts"
# every source file of the working tree; the project files in the package keep
# their MVPimguiForm.* names, so the i4MGUILoader.* ones are not copied
for f in "$SRC"/*; do
  b=$(basename "$f")
  case "$b" in i4MGUILoader.vcxproj*) continue;; esac
  cp -a "$f" "$REL/source/" || ERR=1
done
cp -a "$ROOT"/scripts/*.sh "$ROOT"/scripts/*.py "$REL/source/scripts/" || ERR=1
grep -q "PanelLayout.h" "$REL/source/MVPimguiForm.vcxproj" || \
  sed -i 's|<ClInclude Include="GUI_Skills.h" />|<ClInclude Include="GUI_Skills.h" />\n    <ClInclude Include="PanelLayout.h" />|' "$REL/source/MVPimguiForm.vcxproj"

echo "== binaries (checked against the NEWEST source file, not just one)"
STAMP=0
for f in "$SRC"/*.cpp "$SRC"/*.h; do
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
rm -f "$REL/binary/MVPimguiForm.exe"          # unsuffixed copy of an old build

echo "== docs"
if [ -f "$REL/CHANGELOG_v5_head.txt" ]; then
  cat "$REL/CHANGELOG_v5_head.txt" "$REL/CHANGELOG_BUGFIXES.txt" > "$REL/CHANGELOG_BUGFIXES.new"
  mv -f "$REL/CHANGELOG_BUGFIXES.new" "$REL/CHANGELOG_BUGFIXES.txt"
  rm -f "$REL/CHANGELOG_v5_head.txt"
fi
if [ -f "$REL/README_v5_head.txt" ] && ! grep -q "MVPimguiForm v5" "$REL/README.txt"; then
  cat "$REL/README_v5_head.txt" "$REL/README.txt" > "$REL/README.new" && mv -f "$REL/README.new" "$REL/README.txt"
  rm -f "$REL/README_v5_head.txt"
fi
sed -i 's/^Bu surum (v4): .*/Bu surum (v5): x1 kok neden duzeltmesi (dosya acma artik kareler arasinda) + crash_log.txt. Detay: CHANGELOG_BUGFIXES.txt./' "$REL/README.txt"

echo "== zip"
rm -f "$ZIP"
( cd "$ROOT/work" && zip -r -q "$ZIP" MVPimguiForm_release -x "*/source/imgui.ini" ) || ERR=1
ls -la "$ZIP"
unzip -l "$ZIP" | tail -1
md5sum "$REL"/binary/*.exe | sed 's|/home/z/my-project/work/MVPimguiForm_release/||'
for f in GUI_Skills.cpp GUI_Skills.h main.cpp GUI_Manager.h PanelLayout.h; do
  cmp -s "$SRC/$f" "$REL/source/$f" || { echo "   DIFFERS: $f"; ERR=1; }
done
[ "$ERR" -eq 0 ] && echo "PACKAGE OK" || { echo "PACKAGE INCOMPLETE (see above)"; exit 1; }
