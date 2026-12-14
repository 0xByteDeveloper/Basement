#!/usr/bin/env python3
"""Footer PAGE alanlarina WPS-uyumlu format anahtari ekle (toc.md kurali).
TOC bolumunun dipnotu ROMAN, govde dipnotu arabic olur.
Kullanim: patch_footers.py <docx>"""
import re, shutil, sys, zipfile, os, tempfile

path = sys.argv[1]
tmp = tempfile.mkdtemp()
with zipfile.ZipFile(path) as z:
    z.extractall(tmp)

doc_xml = open(os.path.join(tmp, "word/document.xml"), encoding="utf-8").read()
rels = open(os.path.join(tmp, "word/_rels/document.xml.rels"), encoding="utf-8").read()
rel_map = dict(re.findall(r'Id="([^"]+)"[^>]*Target="([^"]+)"', rels))

# sectPr sirasi: dokumandaki gorunus sirasi (TOC bolumu once, govde sonra)
footer_ids = re.findall(r'<w:footerReference[^>]*r:id="([^"]+)"', doc_xml)
footer_files = []
for fid in footer_ids:
    tgt = rel_map.get(fid, "")
    if "footer" in tgt:
        f = os.path.join(tmp, "word", os.path.basename(tgt))
        if f not in footer_files:
            footer_files.append(f)

fmt = ["ROMAN", "arabic"]  # TOC bolumu, govde
for i, f in enumerate(footer_files[:2]):
    xml = open(f, encoding="utf-8").read()
    new = re.sub(r'(<w:instrText[^>]*>)\s*PAGE\s*(</w:instrText>)',
                 r'\1 PAGE \\* %s \\* MERGEFORMAT \2' % fmt[i], xml)
    new = new.replace('w:instr="PAGE"', 'w:instr="PAGE \\* %s \\* MERGEFORMAT"' % fmt[i])
    if new != xml:
        open(f, "w", encoding="utf-8").write(new)
        print("patched", os.path.basename(f), "->", fmt[i])

out = zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED)
for root, _, files in os.walk(tmp):
    for name in files:
        full = os.path.join(root, name)
        out.write(full, os.path.relpath(full, tmp))
out.close()
shutil.rmtree(tmp)
print("footer patch done")
