"""objdis.py OBJ [FUNC=ADDR ...] : disassemble each function of an SH ELF object (capstone), and with FUNC=ADDR
beside it the game's routine at ADDR (work/main.bin, base 8C020000), marking the words that differ (x) and
those a relocation covers (r, not compared)."""
import struct
import sys

import capstone
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

md = capstone.Cs(capstone.CS_ARCH_SH, capstone.CS_MODE_SH4 | capstone.CS_MODE_LITTLE_ENDIAN)
game = open('work/main.bin', 'rb').read()
want = dict(a.split('=') for a in sys.argv[2:])


def dis1(b, o, addr):
    for i in md.disasm(b[o:o + 2], addr):
        return f'{i.mnemonic} {i.op_str}'
    return f'.word {struct.unpack_from("<H", b, o)[0]:#06x}'


with open(sys.argv[1], 'rb') as f:
    e = ELFFile(f)
    secs = list(e.iter_sections())
    rel = {}
    for s in secs:
        if isinstance(s, RelocationSection):
            t = secs[s['sh_info']]
            for r in s.iter_relocations():
                rel.setdefault(t.name, set()).update(range(r['r_offset'], r['r_offset'] + 4))
    sym = e.get_section_by_name('.symtab')
    for s in sym.iter_symbols():
        if s['st_info']['type'] != 'STT_FUNC' or not s['st_size']:
            continue
        sec = secs[s['st_shndx']]
        b = sec.data()
        o0, n = s['st_value'], s['st_size']
        name = s.name.lstrip('_')
        ga = int(want[name], 16) if name in want else None
        same = 0
        print(f'== {s.name} ({n} bytes)' + (f'  vs game {ga:08X}' if ga else ''))
        for o in range(o0, o0 + n, 2):
            mine = dis1(b, o, o - o0)
            line = f'  {o - o0:04X} {struct.unpack_from("<H", b, o)[0]:04x} {mine:<28}'
            if ga:
                g = ga - 0x8C020000 + (o - o0)
                gw = struct.unpack_from('<H', game, g)[0]
                mark = 'r' if o in rel.get(sec.name, ()) else (' ' if gw == struct.unpack_from('<H', b, o)[0] else 'x')
                same += mark != 'x'
                line += f' {mark} {gw:04x} {dis1(game, g, ga + o - o0)}'
            print(line)
        if ga:
            print(f'  {same} of {n // 2} words the same')
