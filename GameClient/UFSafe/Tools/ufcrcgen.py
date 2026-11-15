#!/usr/bin/env python3
"""Same CRC32 as ufcrcgen.cpp / UFExeCRC.cpp (poly 0xEDB88320)."""
import os
import sys

def crc32_table():
    tab = []
    for i in range(256):
        c = i
        for _ in range(8):
            c = (0xEDB88320 ^ (c >> 1)) if (c & 1) else (c >> 1)
        tab.append(c & 0xFFFFFFFF)
    return tab

TAB = crc32_table()

def crc32_buf(data):
    c = 0xFFFFFFFF
    for b in data:
        c = TAB[(c ^ b) & 0xFF] ^ (c >> 8)
    return (c ^ 0xFFFFFFFF) & 0xFFFFFFFF

def base_name(path):
    return os.path.basename(path.replace('/', '\\'))

def main():
    if len(sys.argv) < 2:
        print('usage: ufcrcgen.py <MiniA.exe> [more files...]', file=sys.stderr)
        return 1

    ok = False
    for arg in sys.argv[1:]:
        try:
            with open(arg, 'rb') as f:
                data = f.read()
        except OSError:
            print('// SKIP (cannot open): %s' % arg)
            continue
        if not data:
            print('// SKIP (empty): %s' % arg)
            continue

        c = crc32_buf(data)
        name = base_name(arg)
        print('    { "%s", 0x%08X },' % (name, c))
        print()
        print('Agent cfg: client_exe_crc 0x%08X' % c)
        ok = True

    return 0 if ok else 1

if __name__ == '__main__':
    sys.exit(main())
