#!/usr/bin/env python3
"""Diagnose the v7 crash logs: disassemble the two exe frames from the EBP
chain (return addresses RVA 0x161DEA and 0x19749) of the exact build the user
ran, resolve every referenced .rdata/.data string, so the printf call site and
its %s argument can be matched to a source line."""
import struct, sys
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

EXE = "/home/z/my-project/work/build-x86/MVPimguiForm.exe"
FRAMES = [0x161DEA, 0x19749]          # return addresses from the EBP chain
IMG_BASE = 0x400000

data = open(EXE, "rb").read()
pe_off = struct.unpack_from("<I", data, 0x3C)[0]
assert data[pe_off:pe_off+4] == b"PE\0\0"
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
    print(f"section {name:10s} VA=0x{img_base+vaddr:08X} vsize=0x{vsize:X} raw=0x{roff:X}+0x{rsize:X}")
print(f"ImageBase 0x{img_base:X}")

def rva2off(rva):
    for _, vaddr, vsize, roff, rsize in secs:
        if vaddr <= rva < vaddr + max(vsize, rsize):
            off = roff + (rva - vaddr)
            return off if off < len(data) else None
    return None

def cstr_at_va(va):
    rva = va - img_base
    off = rva2off(rva)
    if off is None: return None
    end = data.find(b"\0", off, off + 400)
    if end < 0: return None
    s = data[off:end]
    if len(s) >= 2 and all(32 <= c < 127 for c in s): return s.decode()
    return None

md = Cs(CS_ARCH_X86, CS_MODE_32)
md.detail = False

def disas(rva, back, fwd, title):
    print("\n" + "=" * 78)
    print(f"{title}: disassembly around RVA 0x{rva:X} (return address)")
    print("=" * 78)
    start = rva - back
    off = rva2off(start)
    if off is None:
        print("  <unmapped>"); return
    code = data[off:off + back + fwd]
    for ins in md.disasm(code, img_base + start):
        marker = "  <-- RETURN ADDR" if ins.address == img_base + rva else ""
        # resolve immediate/absolute references into readable C strings
        ref = None
        if ins.op_str.startswith("dword ptr [") and ", 0x" in ins.op_str:
            try: ref = int(ins.op_str.rsplit(", 0x", 1)[1].rstrip("]"), 16)
            except ValueError: pass
        elif ins.mnemonic in ("push", "mov", "lea") and ins.op_str.startswith("0x"):
            try: ref = int(ins.op_str.split(",")[0], 16)
            except ValueError: pass
        s = cstr_at_va(ref) if ref else None
        if s:
            print(f"  0x{ins.address - img_base:08X}  {ins.mnemonic:8s} {ins.op_str:44s}  ; \"{s}\"{marker}")
        else:
            print(f"  0x{ins.address - img_base:08X}  {ins.mnemonic:8s} {ins.op_str}{marker}")

disas(FRAMES[0], 0x90, 0x18, "FRAME 04 (printf-family call site)")
disas(FRAMES[1], 0x2C0, 0x28, "FRAME 05 (the app function that called it)")

# also: strings inside a wider window of frame 05's function for context
print("\n-- all strings referenced within frame05 window --")
off = rva2off(FRAMES[1] - 0x2C0)
code = data[off:off + 0x2C0 + 0x28]
for ins in md.disasm(code, img_base + FRAMES[1] - 0x2C0):
    for tok in ins.op_str.replace(",", " ").split():
        if tok.startswith("0x") and not tok.startswith("0x0"):
            try: va = int(tok, 16)
            except ValueError: continue
            if img_base < va < img_base + 0x600000:
                s = cstr_at_va(va)
                if s: print(f"  0x{ins.address - img_base:08X} -> \"{s}\"")
