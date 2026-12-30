#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Exercise both encodings of the Win16 ES floating-point fixup."""

from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def guest(kind, prefix):
    # A two-segment NE with one additive operating-system fixup. The entry
    # returns 14 via DOS. The FWAIT / FLD dword at ES:[BX] needs relocation
    # at load time but does not depend on guest FPU state at run time.
    image = bytearray(512)
    image[:2] = b'MZ'
    struct.pack_into('<I', image, 0x3c, 64)
    header = memoryview(image)[64:]
    header[:2] = b'NE'
    header[0x36] = 2  # Windows
    struct.pack_into('<HH', header, 0x0c, 1, 2)  # single data segment, DGROUP
    struct.pack_into('<HHHHH', header, 0x14, 0, 1, 4096, 2, 2)  # IP, CS, SP, SS, count
    struct.pack_into('<H', header, 0x22, 64)  # segment table
    code = bytes((0xb8, 14, 0x4c, 0xcd, 0x21, 0x9b, prefix, 0xd9, 0x07))
    struct.pack_into('<4H', header, 64, 1, len(code), 0x100, len(code))
    struct.pack_into('<4H', header, 72, 0, 0, 1, 4096)
    return bytes(image) + code + struct.pack('<HBBHi', 1, 5, 7, 5, kind)


with tempfile.TemporaryDirectory() as work:
    path = Path(work) / 'float.exe'
    for kind, prefix, expected in [(4, 0x26, 14), (-4, 0x26, 14), (-4, 0x36, 2), (-5, 0x26, 2)]:
        path.write_bytes(guest(kind, prefix))
        run = subprocess.run([sys.argv[1], str(path)], cwd=work, capture_output=True, timeout=15)
        if run.returncode != expected:
            raise SystemExit(f'fixup {kind}, prefix {prefix:#x}, expected {expected}, got {run.returncode}: {run.stderr!r}')
