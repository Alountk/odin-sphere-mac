#!/usr/bin/env python3
"""Print the image offsets (hex, one per line) that the relocations of a prepared boot.bin point to.

Input is the boot.bin written by `--prepare-image`; the output feeds `dcp_recompile --entries`, which keeps the
16-byte aligned ones that fall in a gap of the .eh_frame code (unwind-less functions reached through pointers).
Nothing of the game is printed except offsets.
"""
import struct
import sys


def main(path):
    with open(path, "rb") as f:
        if f.read(8) != b"OSLBOOT1":
            sys.exit("not a boot file")
        u = lambda: struct.unpack("<Q", f.read(8))[0]
        size, entry, ns, nr, import_count, capabilities, procparam = (u() for _ in range(7))
        for _ in range(4):
            u()  # main TLS
        for _ in range(u()):  # modules
            for _ in range(7):
                u()
        for _ in range(u()):  # native bindings
            for _ in range(3):
                u()
        f.read(ns * 24)  # segments
        f.read(import_count * 128)  # import names
        seen = set()
        for _ in range(nr):
            target, kind, value, addend = (u() for _ in range(4))
            if kind == 0 and value not in seen:
                seen.add(value)
        for v in sorted(seen):
            print(f"{v:x}")


if __name__ == "__main__":
    main(sys.argv[1])
