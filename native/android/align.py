#!/usr/bin/env python3
"""align.py IN.apk OUT.apk : lays what is stored as it is where Android can read it in place: native code on 16 KB (tablets with pages of that size refuse to load it otherwise), the rest on 4 bytes.
   align.py -c APK         : only looks whether it lies there; stops with 1 when not.
zipalign does this from build tools 35 on; older ones know 4 KB only. The size asked for is noted in each entry, and apksigner keeps to it."""
import struct, sys, zipfile

def step(i): return 1 if i.compress_type else 16384 if i.filename.endswith('.so') else 4

def data(b, i):
    n, e = struct.unpack_from('<HH', b, i.header_offset + 26)
    return i.header_offset + 30 + n, i.header_offset + 30 + n + e

def check(p):
    b = open(p, 'rb').read(); v = zipfile.ZipFile(p).infolist()
    bad = [i.filename for i in v if data(b, i)[1] % step(i)]
    packed = [i.filename for i in v if i.filename.endswith('.so') and i.compress_type]
    if bad or packed or not any(i.filename.endswith('.so') for i in v): sys.exit(f'{p}: not where Android can read it in place: {", ".join(bad + packed) or "no native code"}')

def align(p, q):
    b = open(p, 'rb').read(); z = zipfile.ZipFile(p); out = bytearray(); toc = bytearray(); at = z.start_dir
    for i in z.infolist():
        if i.flag_bits & 8: sys.exit(f'{i.filename}: its size stands behind it, that is not known here')
        n, d = data(b, i); a = step(i); x = b''
        if a > 1: x = struct.pack('<HHH', 0xd935, 0, a); pad = -(len(out) + n - i.header_offset + len(x)) % a; x = struct.pack('<HHH', 0xd935, 2 + pad, a) + bytes(pad)
        head = bytearray(b[i.header_offset:n]); struct.pack_into('<H', head, 28, len(x))
        n1, e1, c1 = struct.unpack_from('<HHH', b, at + 28); entry = bytearray(b[at:at + 46 + n1]); struct.pack_into('<HH', entry, 30, 0, 0); struct.pack_into('<I', entry, 42, len(out)); at += 46 + n1 + e1 + c1
        toc += entry; out += head + x + b[d:d + i.compress_size]
    k = len(z.infolist()); end = struct.pack('<IHHHHIIH', 0x06054b50, 0, 0, k, k, len(toc), len(out), 0)
    open(q, 'wb').write(out + toc + end); check(q)

if sys.argv[1] == '-c': check(sys.argv[2])
else: align(sys.argv[1], sys.argv[2])
