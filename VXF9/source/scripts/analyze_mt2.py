#!/usr/bin/env python3
"""Analyze mt2client_main.exe the way the app's parser does.

Prints PE facts (bitness, sections, directories) and then replays the
import-table walk of imports.h against the real bytes, reporting every access
that leaves the file buffer or a section's raw data - the reads the C++ code
does unbounded (std::string from raw bytes, RVAs of packed sections).
"""
import struct
import sys

path = sys.argv[1] if len(sys.argv) > 1 else "/home/z/my-project/upload/mt2client_main.exe"
data = open(path, "rb").read()
N = len(data)
print(f"file: {path.split('/')[-1]}  {N} bytes")

e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
assert data[e_lfanew:e_lfanew + 4] == b"PE\0\0"
coff = e_lfanew + 4
machine, nsec, _, _, _, optsz, chars = struct.unpack_from("<HHIIIHH", data, coff)
is64 = optsz == 240  # PE32+ optional header size for this legacy check
opt = coff + 20
magic = struct.unpack_from("<H", data, opt)[0]
is64 = (magic == 0x20B)
imgbase, = struct.unpack_from("<I", data, opt + (28 if is64 else 28))[:1] if False else (0,)

imgbase = struct.unpack_from("<Q" if is64 else "<I", data, opt + 24)[0]  # after magic+linker
imgsz = struct.unpack_from("<I", data, opt + 56)[0]
hdrsz = struct.unpack_from("<I", data, opt + 60)[0]
print(f"machine 0x{machine:X}  sections {nsec}  {'PE32+ (64-bit)' if is64 else 'PE32 (32-bit)'}")
print(f"ImageBase 0x{imgbase:X}  SizeOfImage 0x{imgsz:X}  SizeOfHeaders 0x{hdrsz:X}")

# section table
sec_off = opt + optsz
secs = []
print("\nsections (name va vSz raw rawSz chars):")
for i in range(nsec):
    o = sec_off + i * 40
    name = data[o:o + 8].rstrip(b"\0").decode("latin1")
    vsz, va, rsz, raw = struct.unpack_from("<IIII", data, o + 8)
    ch = struct.unpack_from("<I", data, o + 36)[0]
    secs.append((name, va, vsz, raw, rsz, ch))
    print(f"  {name:<10} va 0x{va:08X}  vSz 0x{vsz:08X}  raw 0x{raw:08X}  rawSz 0x{rsz:08X}  chars 0x{ch:08X}"
          f"{'   <-- raw data smaller than virtual' if rsz < vsz else ''}"
          f"{'   <-- NO raw data (virtual only)' if rsz == 0 else ''}")


def rva_to_off(rva):
    """The app's conversion: find the section containing the RVA (va <= rva <
    va+vSz? or va+rawSz?) and subtract, no error path."""
    for (name, va, vsz, raw, rsz, ch) in secs:
        if va <= rva < va + max(vsz, rsz):
            return raw + (rva - va), name
    if rva < hdrsz:
        return rva, "<headers>"
    return None, None


# data directories
dd_off = opt + (112 if is64 else 96)  # after 96/112 bytes of optional header
IMP, IAT = 1, 12
dir_imp = struct.unpack_from("<II", data, dd_off + IMP * 8)
print(f"\nimport directory RVA 0x{dir_imp[0]:X} size 0x{dir_imp[1]:X}")
off, sec = rva_to_off(dir_imp[0])
print(f"  -> file offset 0x{off:X}" if off is not None else "  -> NOT inside any section (packed!)")

# walk descriptors exactly like imports.h: 20-byte descriptors until all-zero
def read_cstr(pos):
    """std::string((char*)(data + pos)) - unbounded strlen semantics."""
    if pos is None or pos < 0 or pos >= N:
        return None, "START OUT OF FILE"
    end = data.find(b"\0", pos)
    if end < 0:
        return None, f"NO NUL to end of file (reads 0x{N - pos:X} bytes past... then beyond)"
    if end - pos > 4096:
        return None, f"name is {end - pos} bytes long (suspicious)"
    return data[pos:end].decode("latin1"), None


problems = []
dlls = 0
funcs = 0
if off is not None:
    d = off
    while d + 20 <= N:
        oft, ts, fc, name_rva, ft = struct.unpack_from("<IIIII", data, d)
        if oft == 0 and name_rva == 0 and ft == 0:
            break
        dlls += 1
        noff, nsec2 = rva_to_off(name_rva)
        nm, err = read_cstr(noff)
        if err:
            problems.append(f"DLL #{dlls} name RVA 0x{name_rva:X} (section {nsec2}): {err}")
        if nm:
            pass
        thunk_rva = oft if oft else ft
        toff, tsec = rva_to_off(thunk_rva)
        if toff is None:
            problems.append(f"DLL {nm}: thunk RVA 0x{thunk_rva:X} not in any section")
            d += 20
            continue
        idx = 0
        while True:
            p = toff + idx * 4
            if p + 4 > N:
                problems.append(f"DLL {nm}: thunk entry {idx} reads past EOF (offset 0x{p:X})")
                break
            v, = struct.unpack_from("<I", data, p)
            if v == 0:
                break
            if v & 0x80000000:
                funcs += 1
                idx += 1
                continue
            hoff, hsec = rva_to_off(v)
            if hoff is None:
                problems.append(f"DLL {nm}: func by RVA 0x{v:X} maps to no section")
                idx += 1
                continue
            hint = data[hoff:hoff + 2]
            fname, ferr = read_cstr(hoff + 2 if hoff + 2 < N else None)
            funcs += 1
            if ferr:
                problems.append(f"DLL {nm}: import name at 0x{hoff + 2:X} (section {hsec}): {ferr}")
            idx += 1
        d += 20

print(f"\nimport walk: {dlls} DLLs, {funcs} functions")
if problems:
    print(f"BOUNDS PROBLEMS ({len(problems)}):")
    for p in problems[:20]:
        print("  " + p)
else:
    print("no out-of-bounds accesses in the import walk for this file")
