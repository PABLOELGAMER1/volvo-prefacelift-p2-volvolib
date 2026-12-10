#!/usr/bin/env python3
"""Tiny 68HC08 disassembler helper used to reverse-engineer the DIM firmware.

Works on the 64 KB CPU image (Volvo_29f010_compactado_64k.bin in this folder, or your own
dump compacted with compactar.py).

    pip install capstone
    python d68.py Volvo_29f010_compactado_64k.bin 85A0 40   # 40 instructions from 0x85A0
"""
import sys
import capstone

if len(sys.argv) < 4:
    sys.exit(__doc__)
data = open(sys.argv[1], "rb").read()
addr = int(sys.argv[2], 16)
count = int(sys.argv[3])
md = capstone.Cs(capstone.CS_ARCH_M680X, capstone.CS_MODE_M680X_6808)
for i, ins in enumerate(md.disasm(data[addr:addr + 600], addr)):
    print(f"{ins.address:04X} {ins.mnemonic} {ins.op_str}")
    if i + 1 >= count:
        break
