"""patch_cspec.py GHIDRA_DIR : make Ghidra's SuperH4 compiler spec (SuperH4_le.cspec) say what the SH ABI does,
so calls stop making the decompiler forget the FPU's state. Adds to the default prototype's <unaffected>:
  fr12-fr15            callee-saved in the Renesas/Hitachi SH ABI (without them: in_fr15, in_xd12 ...)
  FPSCR_SZ, FPSCR_PR,  the compiler's code runs with them 0 and every routine that changes them puts them
  FPSCR_FR             back; without them, after any call the decompiler takes them for unknown and writes
                       both ways of every fmov and FPU op (cVar = '\\0'; if (cVar == '\\0') ... else ...)
and removes the double-register pentries (dr4-dr10 in, dr0 out): with FPSCR.PR = 0 the code never passes
doubles in FPU registers, and with them two floats in fr4, fr5 (or a float result in fr0 beside a stray fr1)
are taken for one double (undefined8 param_1, CONCAT44(...)).
Idempotent; the stock file is kept as SuperH4_le.cspec.orig, and each run starts from it.
"""
import os
import re
import sys

p = os.path.join(sys.argv[1], 'Ghidra/Processors/SuperH4/data/languages/SuperH4_le.cspec')
if not os.path.exists(p + '.orig'):
    open(p + '.orig', 'w').write(open(p).read())
s = open(p + '.orig').read()
ADD = ['fr12', 'fr13', 'fr14', 'fr15', 'FPSCR_SZ', 'FPSCR_PR', 'FPSCR_FR']
s, n = re.subn(r'\s*<pentry minsize="5" maxsize="8" metatype="float">\s*<register name="dr\d+"/>\s*</pentry>', '', s)
assert n == 5, n
anchor = '        <register name="r8"/>\n      </unaffected>'
assert anchor in s, 'unexpected cspec layout'
s = s.replace(anchor, '        <register name="r8"/>\n' +
              ''.join(f'        <register name="{r}"/>\n' for r in ADD) + '      </unaffected>')
open(p, 'w').write(s)
print('patch_cspec: added', ' '.join(ADD), 'to <unaffected>; removed', n, 'double-register pentries')
