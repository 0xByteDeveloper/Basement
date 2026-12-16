#!/usr/bin/env python3
"""Find the exact function containing the crash call site (RVA 0x19749-5)
via .eh_frame FDE records, then disassemble it cleanly and resolve every
referenced string so the snprintf format + %s argument can be matched to a
source line."""
import struct
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

EXE = "/home/z/my-project/work/build-x86/MVPimguiForm.exe"
IMG_BASE = 0x400000
TARGET = 0x19749          # return address into the app frame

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
    end = data.find(b"\0", off, off + 400)
    if end < 0: return None
    s = data[off:end]
    if len(s) >= 2 and all(32 <= c < 127 for c in s): return s.decode()
    return None

# ---- walk .eh_frame: every FDE gives an exact function [start, start+range)
fsec = next(s for s in secs if s[0] == ".eh_fram")
name, vaddr, vsize, roff, rsize = fsec
buf = data[roff:roff + rsize]
funcs = []
pos = 0
while pos + 8 <= len(buf):
    ln = struct.unpack_from("<I", buf, pos)[0]
    if ln == 0 or pos + 4 + ln > len(buf): break
    rec = pos + 4
    cie_ptr = struct.unpack_from("<I", buf, rec)[0]
    if cie_ptr != 0:                      # FDE: pc_begin is pcrel sdata32
        begin_rel = struct.unpack_from("<i", buf, rec + 4)[0]
        rng = struct.unpack_from("<I", buf, rec + 8)[0]
        start_va = (img_base + vaddr + rec + 4) + begin_rel
        funcs.append((start_va, rng))
    pos = rec + ln
funcs.sort()
print(f"{len(funcs)} FDEs parsed")

best = None
for start_va, rng in funcs:
    if start_va - img_base <= TARGET - 5 < start_va - img_base + rng:
        best = (start_va, rng); break
if not best:
    # fallback: nearest function whose range covers the call target
    for start_va, rng in funcs:
        if start_va - img_base <= TARGET <= start_va - img_base + rng:
            best = (start_va, rng); break
assert best, "function not found in eh_frame"
start_va, rng = best
fs, fl = start_va - img_base, rng
print(f"function: RVA 0x{fs:X} .. 0x{fs+fl:X}  (len {fl})")
print(f"raw bytes at call site 0x{TARGET-0x10:X}..0x{TARGET+8:X}:")
off = rva2off(TARGET - 0x10)
print("  " + data[off:off+0x20].hex(" "))

md = Cs(CS_ARCH_X86, CS_MODE_32)
off = rva2off(fs)
code = data[off:off + min(fl, 0x4000)]
print("\n-- disassembly (string refs resolved) --")
for ins in md.disasm(code, start_va):
    rva = ins.address - img_base
    mark = ""
    if rva == TARGET: mark = "   <<<< RETURN ADDR (crash frame 05)"
    elif rva == TARGET - 5: mark = "   <<<< THE CALL"
    ref = None
    ops = ins.op_str.replace(",", " ").split()
    if ops and ops[-1].startswith("0x"):
        try: ref = int(ops[-1], 16)
        except ValueError: ref = None
    s = cstr_at_va(ref) if ref and img_base < ref < img_base + 0x600000 else None
    extra = f'   ; "{s}"' if s else ""
    # stop after a bit past the crash call
    if rva > TARGET + 0x30 and mark == "": 
        if rva - TARGET > 0x30: break
    print(f"0x{rva:08X}  {ins.mnemonic:8s} {ins.op_str:46s}{extra}{mark}")
    if rva > TARGET + 0x28: break
