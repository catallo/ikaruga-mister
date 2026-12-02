"""Read Ikaruga's NAOMI GD-ROM (GDL-0010, MAME's `ikaruga`) and write the decrypted game image.

usage: ikrom.py ROMDIR OUTDIR

ROMDIR holds gdl-0010.chd and ikaruga.zip (or 317-5081-jpn.pic). The disc's track 3 has an ISO9660
volume whose one big file is the game image, DES-encrypted with the key in the DIMM board's PIC
(the same scheme as CvS2's: see cvs2-naomi-dc/tools/cvs2rom.py, which this follows).
Written to OUTDIR: every file of the volume as it is, and IMAGE.dec, the game image decrypted.
"""
import hashlib
import struct
import sys
import zipfile
from pathlib import Path

from Crypto.Cipher import DES

sys.path.insert(0, str(Path(__file__).resolve().parent))
import chd  # noqa: E402  (copied from cvs2-naomi-dc/tools)

CHD = "gdl-0010.chd"
PIC = "317-5081-jpn.pic"
HIGH = 45000  # the high-density area's first LBA: track 3


def iso_files(disc, track):
    sector = lambda lba, n=1: disc.user_data(track + lba - HIGH, n)
    pvd = sector(HIGH + 16)
    assert pvd[1:6] == b"CD001", "no ISO9660 volume"
    lba, size = struct.unpack_from("<I", pvd, 158)[0], struct.unpack_from("<I", pvd, 166)[0]
    data, out, o = sector(lba, -(-size // 2048)), {}, 0
    while o < len(data):
        if not data[o]:
            o = (o // 2048 + 1) * 2048
            continue
        rec = data[o:o + data[o]]
        name = rec[33:33 + rec[32]]
        if name not in (b"\0", b"\1") and not rec[25] & 2:
            out[name.decode().split(";")[0]] = struct.unpack_from("<I", rec, 2)[0], struct.unpack_from("<I", rec, 10)[0]
        o += len(rec)
    return pvd[40:72].decode().strip(), out


def des(pic):
    return DES.new((bytes(pic[0x780 + 2 * i] for i in range(7)) + bytes([pic[0x7A0]]))[::-1], DES.MODE_ECB)


def decrypt(pic, data):
    n = len(data) // 8 * 8
    return des(pic).decrypt(data[:n][::-1])[::-1] + data[n:]


def read_pic(folder):
    p = folder / PIC
    if p.is_file():
        return p.read_bytes()
    with zipfile.ZipFile(folder / "ikaruga.zip") as z:
        return z.read(PIC)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    folder, out = Path(sys.argv[1]), Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    disc = chd.CHD(folder / CHD)
    print("tracks:", list(disc.tracks()))
    track = next(first for num, kind, first, n in disc.tracks() if num == 3)
    volume, files = iso_files(disc, track)
    print("volume:", volume)
    pic = read_pic(folder)
    biggest = None
    for name, (lba, size) in sorted(files.items()):
        data = disc.user_data(track + lba - HIGH, -(-size // 2048))[:size]
        (out / name).write_bytes(data)
        print(f"  {name:16} lba {lba:6} size {size:10,}  sha1 {hashlib.sha1(data).hexdigest()}")
        if biggest is None or size > biggest[1]:
            biggest = (name, size, data)
    name, size, data = biggest
    dec = decrypt(pic, data)
    (out / (name + ".dec")).write_bytes(dec)
    print(f"decrypted {name}: sha1 {hashlib.sha1(dec).hexdigest()}  head {dec[:16].hex()}")


if __name__ == "__main__":
    main()
