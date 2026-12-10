#!/usr/bin/env python3
"""Turn the 128 KB AM29F010 dump of the DIM into the 64 KB image the CPU sees.

The board only uses flash addresses where A0 == A2; the rest is FF padding.
    python compactar.py Volvo_29f010.BIN image_64k.bin
"""
import sys

if len(sys.argv) < 3:
    sys.exit(__doc__)
raw = open(sys.argv[1], "rb").read()
out = bytes(raw[a] for a in range(len(raw)) if ((a >> 0) & 1) == ((a >> 2) & 1))
open(sys.argv[2], "wb").write(out)
print(f"{len(raw)} -> {len(out)} bytes")
# check: on the 1999 DIM the reset vector (0xFFFE) points to 0xF01B
if len(out) == 0x10000:
    rv = (out[0xFFFE] << 8) | out[0xFFFF]
    print(f"reset vector = {rv:04X}", "(OK)" if rv == 0xF01B else "(unexpected: check the dump or the A0/A2 rule)")
