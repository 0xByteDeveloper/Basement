#!/bin/bash
# UI10 paketi: 10 tasarım exe'si (x64+x86) + klasik v9 exe'leri + README.
# Kullanım: package_ui10.sh
set -e
REL=/home/z/my-project/work/MVPimguiForm_release
STAGE=/home/z/my-project/work/ui10_stage
DL=/home/z/my-project/download
B64=/home/z/my-project/work/build-x64
B86=/home/z/my-project/work/build-x86

rm -rf "$STAGE"; mkdir -p "$STAGE/x64" "$STAGE/x86"

cp "$B64/designs"/MVPimguiForm_[DTU]*.exe "$STAGE/x64/"
cp "$B86/designs"/MVPimguiForm_[DTU]*.exe "$STAGE/x86/"
cp "$B64/MVPimguiForm.exe" "$STAGE/x64/MVPimguiForm_Klasik.exe"
cp "$B86/MVPimguiForm.exe" "$STAGE/x86/MVPimguiForm_Klasik.exe"
cp "$REL/README_UI10.txt" "$STAGE/README.txt"
cp /home/z/my-project/download/MVPimguiForm_Sistem_Analizi.docx "$STAGE/" 2>/dev/null || true

echo "== exe dogrulama (GUI subsystem + boyut)"
python3 - "$STAGE" <<'PYEOF'
import struct, sys, os, glob
ok = True
exes = glob.glob(sys.argv[1] + '/*/*.exe')
for p in sorted(exes):
    data = open(p, 'rb').read(4096)
    pe = struct.unpack('<I', data[0x3c:0x40])[0]
    subs = struct.unpack('<H', data[pe+24+68:pe+24+70])[0]
    sz = os.path.getsize(p)
    good = subs == 2 and sz > 1000000
    ok = ok and good
    print(('  OK ' if good else '  BAD') + f' {p}  subsystem={subs}  {sz} bytes')
print('EXE CHECK', 'OK' if ok else 'FAILED')
sys.exit(0 if ok else 1)
PYEOF

cd "$STAGE"
rm -f "$DL/MVPimguiForm_UI10.zip"
zip -r -q "$DL/MVPimguiForm_UI10.zip" . -x '*.DS_Store'
echo "== zip"
ls -la "$DL/MVPimguiForm_UI10.zip"
unzip -l "$DL/MVPimguiForm_UI10.zip" | tail -3
echo "PACKAGE OK"
