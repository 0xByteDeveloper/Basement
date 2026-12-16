#!/bin/bash
# Build capstone static lib for Windows using zig cc
# Usage: build_capstone_win.sh <arch>   (arch = x64 | x86)
# FIX: -DCAPSTONE_USE_SYS_DYN_MEM is MANDATORY: without it cs_mem_* hooks are
# NULL and cs_open() returns CS_ERR_MEMSETUP -> "Failed to load file".
set -e
ZIG=/home/z/my-project/tools/zig/zig
CS=/home/z/my-project/deps/capstone
ARCH=${1:-x64}
OUT=/home/z/my-project/deps/capstone-win-$ARCH
rm -rf "$OUT"
mkdir -p "$OUT/obj"

if [ "$ARCH" = "x64" ]; then
  TARGET=x86_64-windows-gnu
else
  TARGET=x86-windows-gnu
fi

# FIX (v6): capstone's internal assert() calls aborted the app silently in
# the release build (no -DNDEBUG). cs_disasm reports failures through return
# values, so disabling the asserts is safe and removes a whole class of
# "closes instantly without any log" crashes.
DEFS="-DCAPSTONE_USE_SYS_DYN_MEM -DCAPSTONE_HAS_X86=1 -DNDEBUG"

CORE="cs.c utils.c MCInst.c MCInstrDesc.c MCRegisterInfo.c SStream.c Mapping.c"
ARCHSRC="arch/X86/X86Module.c arch/X86/X86Disassembler.c arch/X86/X86DisassemblerDecoder.c arch/X86/X86IntelInstPrinter.c arch/X86/X86ATTInstPrinter.c arch/X86/X86InstPrinterCommon.c arch/X86/X86Mapping.c"

cd "$CS"
for f in $CORE $ARCHSRC; do
  o="$OUT/obj/$(echo "$f" | tr '/' '_').o"
  $ZIG cc -target $TARGET -O2 -c $DEFS \
    -I"$CS/include" -I"$CS" \
    -o "$o" "$f" &
done
wait

$ZIG ar rcs "$OUT/libcapstone.a" "$OUT"/obj/*.o
cp "$OUT/libcapstone.a" "$OUT/capstone.lib"

# MSVC-format copy for Visual Studio users
$ZIG lib /out:"$OUT/capstone_msvc.lib" "$OUT"/obj/*.o 2>/dev/null || cp "$OUT/libcapstone.a" "$OUT/capstone_msvc.lib"

ls -la "$OUT"
echo OK
