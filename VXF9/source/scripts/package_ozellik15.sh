#!/bin/bash
# 15Ozellik paketi: Ozellik Merkezi (F8) tasiyan exe'ler (x64+x86).
# Klasik exe + ornek olarak 3 tasarim exe'si + README.
set -e
REL=/home/z/my-project/work/MVPimguiForm_release
STAGE=/home/z/my-project/work/ozellik15_stage
DL=/home/z/my-project/download
B64=/home/z/my-project/work/build-x64
B86=/home/z/my-project/work/build-x86

rm -rf "$STAGE"; mkdir -p "$STAGE/x64" "$STAGE/x86"

cp "$B64/MVPimguiForm.exe" "$STAGE/x64/"
cp "$B86/MVPimguiForm.exe" "$STAGE/x86/"
# tasarim exe'lerinden ornekler (F8 onlarda da calisir)
for N in D13_SitripPanosu D17_DalgaKokpiti D20_NebulaHUD; do
  cp "$B64/designs/MVPimguiForm_${N}.exe" "$STAGE/x64/" 2>/dev/null || true
  cp "$B86/designs/MVPimguiForm_${N}.exe" "$STAGE/x86/" 2>/dev/null || true
done
cp "$REL/README_15Ozellik.txt" "$STAGE/README.txt"
cp /home/z/my-project/download/MVPimguiForm_Sistem_Analizi.docx "$STAGE/" 2>/dev/null || true

echo "== exe dogrulama"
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
print(f'  tekil md5: {len(seen)} / {len(exes)}')
if len(seen) != len(exes): ok = False
print('EXE CHECK', 'OK' if ok else 'FAILED')
sys.exit(0 if ok else 1)
PYEOF

cd "$STAGE"
rm -f "$DL/MVPimguiForm_15Ozellik.zip"
zip -r -q "$DL/MVPimguiForm_15Ozellik.zip" .
echo "== zip"
ls -la "$DL/MVPimguiForm_15Ozellik.zip"
unzip -l "$DL/MVPimguiForm_15Ozellik.zip" | tail -2
echo "PACKAGE OK"
