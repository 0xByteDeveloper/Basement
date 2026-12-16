#!/bin/bash
# Assemble the v4 package (source + binaries + docs) and zip it into download/.
# Usage: package_v4.sh        (run after build_project_win.sh x64 and x86)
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
rm -f "$REL/source/i4MGUILoader.vcxproj" "$REL/source/i4MGUILoader.vcxproj.filters" "$REL/source/i4MGUILoader.vcxproj.user"
cp -a "$ROOT"/scripts/*.sh "$ROOT"/scripts/*.py "$REL/source/scripts/" || ERR=1
grep -q "PanelLayout.h" "$REL/source/MVPimguiForm.vcxproj" || \
  sed -i 's|<ClInclude Include="GUI_Skills.h" />|<ClInclude Include="GUI_Skills.h" />\n    <ClInclude Include="PanelLayout.h" />|' "$REL/source/MVPimguiForm.vcxproj"

echo "== binaries"
STAMP=$(stat -c %Y "$SRC/GUI_Skills.cpp")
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
cat "$REL/CHANGELOG_v4_head.txt" >  "$REL/CHANGELOG_BUGFIXES.new"
grep -v "^MVPimguiForm HATA DUZELTME KAYDI$" "$REL/CHANGELOG_BUGFIXES.txt" | tail -n +2 >> "$REL/CHANGELOG_BUGFIXES.new"
mv -f "$REL/CHANGELOG_BUGFIXES.new" "$REL/CHANGELOG_BUGFIXES.txt"
if ! grep -q "v4  -  sag panel" "$REL/README.txt"; then cat "$REL/README_v4_head.txt" "$REL/README.txt" > "$REL/README.new" && mv -f "$REL/README.new" "$REL/README.txt"; fi
sed -i 's/^Bu surum (v3): .*/Bu surum (v4): sag panel surukleme (x2) duzeltmesi + CHANGELOG_BUGFIXES.txt icindeki ek hatalar. (Asagidaki v3 bilgileri gecmistir; v3 x2 duzeltmesi yanlisti.)/' "$REL/README.txt"
rm -f "$REL/CHANGELOG_v4_head.txt" "$REL/README_v4_head.txt"

echo "== zip"
rm -f "$ZIP"
( cd "$ROOT/work" && zip -r -q "$ZIP" MVPimguiForm_release -x "*/source/imgui.ini" ) || ERR=1
ls -la "$ZIP"
unzip -l "$ZIP" | tail -1
md5sum "$REL"/binary/*.exe "$REL/source/GUI_Skills.cpp" "$REL/source/PanelLayout.h" | sed 's|/home/z/my-project/work/MVPimguiForm_release/||'
diff -q "$SRC/GUI_Skills.cpp" "$REL/source/GUI_Skills.cpp" && diff -q "$SRC/PanelLayout.h" "$REL/source/PanelLayout.h" && echo "   package source == working source"
[ "$ERR" -eq 0 ] && echo "PACKAGE OK" || { echo "PACKAGE INCOMPLETE (see above)"; exit 1; }
