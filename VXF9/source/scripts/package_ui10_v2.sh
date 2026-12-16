#!/bin/bash
# UI10v2 paketi: yeni nesil 10 tasarım exe'si (D11-D20, x64+x86) + README.
# Kullanım: package_ui10_v2.sh
set -e
REL=/home/z/my-project/work/MVPimguiForm_release
STAGE=/home/z/my-project/work/ui10v2_stage
DL=/home/z/my-project/download
B64=/home/z/my-project/work/build-x64
B86=/home/z/my-project/work/build-x86

rm -rf "$STAGE"; mkdir -p "$STAGE/x64" "$STAGE/x86"

for N in D11 D12 D13 D14 D15 D16 D17 D18 D19 D20; do
  cp "$B64/designs"/MVPimguiForm_${N}_*.exe "$STAGE/x64/"
  cp "$B86/designs"/MVPimguiForm_${N}_*.exe "$STAGE/x86/"
done
cp "$B64/MVPimguiForm.exe" "$STAGE/x64/MVPimguiForm_Klasik.exe"
cp "$B86/MVPimguiForm.exe" "$STAGE/x86/MVPimguiForm_Klasik.exe"
cp "$REL/README_UI10_2.txt" "$STAGE/README.txt"
cp /home/z/my-project/download/MVPimguiForm_Sistem_Analizi.docx "$STAGE/" 2>/dev/null || true

echo "== exe dogrulama (GUI subsystem + boyut + tekil md5)"
python3 - "$STAGE" <<'PYEOF'
import struct, sys, os, glob, hashlib
ok = True
exes = sorted(glob.glob(sys.argv[1] + '/*/*.exe'))
seen = set()
for p in exes:
    data = open(p, 'rb').read(4096)
    pe = struct.unpack('<I', data[0x3c:0x40])[0]
    subs = struct.unpack('<H', data[pe+24+68:pe+24+70])[0]
    sz = os.path.getsize(p)
    md5 = hashlib.md5(open(p, 'rb').read()).hexdigest()
    seen.add(md5)
    good = subs == 2 and sz > 1000000
    ok = ok and good
    print(('  OK ' if good else '  BAD') + f' {os.path.basename(p):<42} {sz} bytes')
print(f'  tekil md5 sayisi: {len(seen)} / {len(exes)} exe')
if len(seen) != len(exes): ok = False
print('EXE CHECK', 'OK' if ok else 'FAILED')
sys.exit(0 if ok else 1)
PYEOF

cd "$STAGE"
rm -f "$DL/MVPimguiForm_UI10_YeniNesil.zip"
zip -r -q "$DL/MVPimguiForm_UI10_YeniNesil.zip" .
echo "== zip"
ls -la "$DL/MVPimguiForm_UI10_YeniNesil.zip"
unzip -l "$DL/MVPimguiForm_UI10_YeniNesil.zip" | tail -2
echo "PACKAGE OK"
