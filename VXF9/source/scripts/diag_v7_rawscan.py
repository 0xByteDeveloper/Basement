#!/usr/bin/env python3
"""Direct approach: dump raw bytes around the call site (RVA 0x19744 = the
call ending at return 0x19749) and scan the surrounding window for any
4-byte value that resolves to a printable .rdata string - that reveals the
snprintf format string and its neighbors without needing clean decode."""
import struct

EXE = "/home/z/my-project/work/build-x86/MVPimguiForm.exe"
IMG_BASE = 0x400000
TARGET = 0x19749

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
    end = data.find(b"\0", off, off + 300)
    if end < 0: return None
    s = data[off:end]
    if len(s) >= 3 and all(32 <= c < 127 for c in s): return s.decode()
    return None

off = rva2off(TARGET - 0x20)
print("raw 0x%04X..0x%04X:" % (TARGET - 0x20, TARGET + 0x10))
for i in range(0, 0x30, 16):
    chunk = data[off + i:off + i + 16]
    rva = TARGET - 0x20 + i
    print("  0x%05X: %s" % (rva, " ".join(f"{b:02x}" for b in chunk)))

# widen the window: any dword that is a valid .rdata/.data string VA
LO = TARGET - 0x400
off = rva2off(LO)
print("\nstring-referencing dwords in 0x%04X..0x%04X:" % (LO, TARGET))
seen = set()
for i in range(0, 0x400, 1):
    va = struct.unpack_from("<I", data, off + i)[0]
    if img_base + 0x5F7000 <= va < img_base + 0x880000:
        s = cstr_at_va(va)
        if s and s not in seen:
            seen.add(s)
            print("  0x%05X -> 0x%08X  \"%s\"" % (LO + i, va, s[:120]))
