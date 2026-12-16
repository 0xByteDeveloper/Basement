#!/usr/bin/env python3
"""Scan the whole .text for call sites of the _vsnprintf bridge (0x19730) and
the direct __stdio_common_vsprintf import thunks (0x161D70/0x161DA0/0x161DD0).
For every call site, resolve the format string referenced in the preceding
instruction window. This names the exact printf-family call the crash came
from, with its format - to be matched against the source."""
import struct

EXE = "/home/z/my-project/work/build-x86/MVPimguiForm.exe"
IMG_BASE = 0x400000
TARGETS = {0x19730: "_vsnprintf_bridge", 0x161D70: "thunk_2", 0x161DA0: "thunk_0", 0x161DD0: "thunk_2b"}

data = open(EXE, "rb").read()
pe_off = struct.unpack_from("<I", data, 0x3C)[0]
nsec   = struct.unpack_from("<H", data, pe_off + 6)[0]
opt_sz = struct.unpack_from("<H", data, pe_off + 20)[0]
opt    = pe_off + 24
img_base = struct.unpack_from("<I", data, opt + 28)[0]
secs = []
for i in range(nsec):
    s = opt + opt_sz + i * 40
    name = data[s:s+8].rstrip(b"\0").decode()
    vsize, vaddr, rsize, roff = struct.unpack_from("<IIII", data, s + 8)
    secs.append((name, vaddr, vsize, roff, rsize))

def rva2off(rva):
    for _, vaddr, vsize, roff, rsize in secs:
        if vaddr <= rva < vaddr + max(vsize, rsize):
            off = roff + (rva - vaddr)
            return off if off < len(data) else None
    return None

def cstr_at_va(va):
    off = rva2off(va - img_base)
    if off is None: return None
    end = data.find(b"\0", off, off + 200)
    if end < 0: return None
    s = data[off:end]
    if len(s) >= 2 and all(32 <= c < 127 for c in s): return s.decode()
    return None

text = next(s for s in secs if s[0] == ".text")
_, tv, tsz, tro, trsz = text
sites = []
for off in range(tro, tro + trsz - 5):
    if data[off] == 0xE8:
        rel = struct.unpack_from("<i", data, off + 1)[0]
        rva = off - tro + tv
        tgt = rva + 5 + rel
        if tgt in TARGETS:
            sites.append((rva, TARGETS[tgt]))
print(f"{len(sites)} call sites found")

# resolve format strings near each site: any .rdata VA dword in the preceding 80 bytes
for rva, what in sites:
    w0 = rva - 80
    off = rva2off(w0)
    strs = []
    for i in range(0, 80, 1):
        va = struct.unpack_from("<I", data, off + i)[0]
        if img_base + 0x5F7000 <= va < img_base + 0x880000:
            s = cstr_at_va(va)
            if s and (s not in strs):
                strs.append(s)
    tag = "  <<< CONTAINS %s" if any("%s" in s for s in strs) else ""
    print(f"0x{rva:08X} -> {what:18s} near-strings: {strs[:4]}{tag}")
