"""List or extract the ISO9660 volume the game image holds at 0x800000 (read by Sega's rmFs/gdRmc
as if it were a GD-ROM). usage: romfs.py IMAGE.dec [OUTDIR]"""
import struct, sys
from pathlib import Path
BASE = 0x800000

def walk(d, lba0, lba, size, path, out):
    data = d[BASE + (lba - lba0) * 2048:][:size]; o = 0
    while o < len(data):
        if not data[o]:
            o = (o // 2048 + 1) * 2048; continue
        rec = data[o:o + data[o]]; name = rec[33:33 + rec[32]]
        flba, fsize = struct.unpack_from('<I', rec, 2)[0], struct.unpack_from('<I', rec, 10)[0]
        if name not in (b'\0', b'\1'):
            nm = path + name.decode().split(';')[0]
            if rec[25] & 2: walk(d, lba0, flba, fsize, nm + '/', out)
            else: out.append((nm, flba, fsize))
        o += len(rec)

def files(d):
    pvd = d[BASE + 16 * 2048:][:2048]; assert pvd[1:6] == b'CD001'
    root = pvd[156:156 + 34]; rlba, rsize = struct.unpack_from('<I', root, 2)[0], struct.unpack_from('<I', root, 10)[0]
    # the volume's LBAs may be absolute (a GD's high area): the PVD is sector 16 of the volume,
    # and the root directory follows the path tables, so take lba0 from the root's own record
    for lba0 in (0, 45000, 45150):
        if b'\x01' in d[BASE + (rlba - lba0) * 2048:][:34] or True:
            pass
    lba0 = rlba - next(s for s in range(17, 4096) if d[BASE + s * 2048] == 0x22 and
                       struct.unpack_from('<I', d, BASE + s * 2048 + 2)[0] == rlba)
    out = []; walk(d, lba0, rlba, rsize, '', out)
    return lba0, [(n, BASE + (l - lba0) * 2048, s) for n, l, s in out]

if __name__ == '__main__':
    d = Path(sys.argv[1]).read_bytes(); lba0, fl = files(d)
    print(f'volume LBA base {lba0}, {len(fl)} files')
    for n, off, s in fl: print(f'{off:08x} {s:10} {n}')
    if len(sys.argv) > 2:
        o = Path(sys.argv[2])
        for n, off, s in fl:
            p = o / n; p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(d[off:off + s])
