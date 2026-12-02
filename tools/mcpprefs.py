"""mcpprefs.py PROJECT.mcp [NAME-FILTER] : the settings panels a CodeWarrior project ("cool" format) stores, as hex.

The file ends with a directory of 24-byte entries (offset, size, tag reversed, ?, id, ?): 'mstr' is the name
strings, 'mstl' the list of (name offset, id, 0) that names each id ("release:SH CodeGen"), and 'pref' one panel's
data per id. With a filter (e.g. "release:"), only matching panels are shown; with --dump DIR each is also
written to DIR/<name>.bin.
"""
import os
import struct
import sys

d = open(sys.argv[1], 'rb').read()
args = [a for a in sys.argv[2:] if not a.startswith('--')]
flt = args[0] if args else ''
dump = sys.argv[sys.argv.index('--dump') + 1] if '--dump' in sys.argv else None
if dump in args:
    args.remove(dump)
    flt = args[0] if args else ''
assert d[:4] == b'looc', 'not a CodeWarrior project'
dir_off = struct.unpack_from('<I', d, 0x10)[0]
chunks = []
for o in range(dir_off, len(d) - 23, 24):
    off, size, tag, u1, ident, u2 = struct.unpack_from('<II4sIII', d, o)
    chunks.append((tag[::-1].decode('latin-1'), off, size, ident))
mstr = next(c for c in chunks if c[0] == 'mstr')
mstl = next(c for c in chunks if c[0] == 'mstl')
names = {}
for o in range(mstl[1], mstl[1] + mstl[2], 12):
    noff, ident, _ = struct.unpack_from('<III', d, o)
    if ident == 0 and noff == 0 and o != mstl[1]:
        continue
    s = d[mstr[1] + noff:d.index(b'\0', mstr[1] + noff)].decode('latin-1')
    names[ident] = s
for tag, off, size, ident in chunks:
    if tag != 'pref':
        continue
    n = names.get(ident, f'#{ident}')
    if flt not in n:
        continue
    b = d[off:off + size]
    print(f'{n}  ({size} bytes at {off:#x})')
    for i in range(0, min(size, 256), 16):
        print(f'   {i:04x}  {b[i:i+16].hex(" ")}')
    if dump:
        os.makedirs(dump, exist_ok=True)
        open(os.path.join(dump, n.replace(':', '_').replace('/', '_') + '.bin'), 'wb').write(b)
