"""ikpack.py [MAIN.bin] : the disc's game file, built again: the decrypted image (work/disc/IKARUGA.BIN.dec) with
MAIN.bin (default build/main.bin, the game program, the image's first megabyte) laid in, encrypted as the DIMM
board expects (DES with the PIC's key: tools/ikrom.py's decrypt, the other way), written to build/IKARUGA.BIN and
compared with the disc's own file (work/disc/IKARUGA.BIN). Exit 0 only if they are the same.
"""
import hashlib
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import ikrom  # noqa: E402


def encrypt(pic, data):
    n = len(data) // 8 * 8
    return ikrom.des(pic).encrypt(data[:n][::-1])[::-1] + data[n:]


def main():
    main_bin = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / 'build/main.bin'
    image = bytearray((ROOT / 'work/disc/IKARUGA.BIN.dec').read_bytes())
    program = main_bin.read_bytes()
    image[0:len(program)] = program
    out = encrypt(ikrom.read_pic(ROOT / 'rom'), bytes(image))
    (ROOT / 'build').mkdir(exist_ok=True)
    (ROOT / 'build/IKARUGA.BIN').write_bytes(out)
    disc = (ROOT / 'work/disc/IKARUGA.BIN').read_bytes()
    a, b = hashlib.sha1(out).hexdigest(), hashlib.sha1(disc).hexdigest()
    same = a == b
    print(f'build/IKARUGA.BIN: {len(out):,} bytes, sha1 {a}: ' +
          ('identical to the disc\'s file' if same else f'NOT the disc\'s file ({b})'))
    sys.exit(0 if same else 1)


if __name__ == '__main__':
    main()
