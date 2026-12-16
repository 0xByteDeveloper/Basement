#!/bin/bash
# Build capstone static lib for x86_64-windows-gnu using zig cc
set -e
ZIG=/home/z/my-project/tools/zig/zig
CS=/home/z/my-project/deps/capstone
OUT=/home/z/my-project/deps/capstone-build
rm -rf "$OUT"
mkdir -p "$OUT/obj"

# Build core + x86 arch sources (project only uses x86 32/64 disasm)
CORE="cs.c utils.c MCInst.c MCInstrDesc.c MCRegisterInfo.c SStream.c Mapping.c"
ARCH="arch/X86/X86Module.c arch/X86/X86Disassembler.c arch/X86/X86DisassemblerDecoder.c arch/X86/X86IntelInstPrinter.c arch/X86/X86ATTInstPrinter.c arch/X86/X86Mapping.c arch/X86/X86InstPrinterCommon.c"

cd "$CS"
for f in $CORE $ARCH; do
  o="$OUT/obj/$(echo "$f" | tr '/' '_').o"
  $ZIG cc -target x86_64-windows-gnu -O2 -c \
    -I"$CS/include" -I"$CS" \
    -DCAPSTONE_X86_DISASSEMBLER -DCAPSTONE_HAS_X86=1 \
    -o "$o" "$f" &
done
wait

$ZIG ar rcs "$OUT/libcapstone.a" "$OUT"/obj/*.o
ls -la "$OUT/libcapstone.a"
echo OK
