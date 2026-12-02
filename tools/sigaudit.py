"""sigaudit.py : do the tests' signatures note every argument the game's callees take?

A shallow test notes each call's arguments by its signature in SIGS ('f' for a float, 'i', 'p', 'c', 'h', 'bN',
'-' for an integer, the first four integers in r4-r7, the rest on the stack), and a _Calls recorder
(match/tests/model.py) by the one it is given. An argument the signature leaves out is not compared: C that passes
the wrong value, or none, passes the test (found twice for floats: shot_update_q's hit effect, ship_burst's burst;
once for an integer: stage4_part_init's call of stage4_gun_make, which reads r6 too). This reads each callee's code
in the game: the float argument registers fr4-fr11 and the integer ones r4-r7 it reads before it writes them, on
any path (branches followed, a tail jump followed into its target, a call taken as clobbering r0-r7 and
fr0-fr11). Where the callee reads more than the signature notes, it prints the signature, the registers read, and
the tests that use it. Its reading is a sketch (a computed jump ends a path; double-precision code is flagged;
an opcode int_use does not know is flagged): look at each.

Exit 1 if any is short. Writes nothing.
"""
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
argv, sys.argv = sys.argv[1:], [sys.argv[0]]
import difftest as dt  # noqa: E402
import lst  # noqa: E402

FARGS = set(range(4, 12))           # fr4-fr11
IARGS = set(range(4, 8))            # r4-r7
# callees whose reads are not arguments, each with the reason (looked at in their listings)
KNOWN = {
    0x8C056C98: 'njDrawTexture2DExSetData: fr7 is the spare half of a pair store (dr6) into the vertex buffer',
    0x8C03E178: 'the same routine in the test program (IKA_PROG=test)',
}
SIG_INT = re.compile(r'b\d*|[ipch-]')   # the integer letters of a signature (f is a float)


def w16(a):
    return struct.unpack_from('<H', lst.b, a - lst.BASE)[0]


def pair(r):
    """a register of a move in FPSCR.SZ = 1: an even one is the pair DRr (r, r+1), an odd one is XD (the other
    bank, not an argument)"""
    return set() if r & 1 else {r, r + 1}


def fpu_use(op, sz=False):
    """(read, written) float registers of an FPU instruction, or None if it is not one; 'fschg' and 'frchg'
    for the mode switches. sz: FPSCR.SZ is set (fmov moves pairs)"""
    if op == 0xF3FD:
        return 'fschg'
    if op == 0xFBFD:
        return 'frchg'
    n, m, lo = (op >> 8) & 15, (op >> 4) & 15, op & 15
    if op >> 12 == 0xF and lo == 0xB and n == 15:
        return set(), set()                         # fmov frm,@-r15: a register saved, not an argument used
    if op >> 12 == 0xF and sz and lo in (6, 7, 8, 9, 0xA, 0xB, 0xC):
        if lo == 0xC:
            return pair(m), pair(n)
        if lo in (6, 8, 9):
            return set(), pair(n)
        return pair(m), set()
    if op >> 12 == 0xF:
        if lo in (0, 1, 2, 3):
            return {m, n}, {n}
        if lo in (4, 5):
            return {m, n}, set()
        if lo == 0xC:
            return {m}, {n}
        if lo in (6, 8, 9):
            return set(), {n}
        if lo in (7, 0xA, 0xB):
            return {m}, set()
        if lo == 0xE:
            return {0, m, n}, {n}
        if lo == 0xD:
            if m in (0, 2, 8, 9):
                return set(), {n}
            if m in (1, 3):
                return {n}, set()
            if m in (4, 5, 6, 7):
                return {n}, {n}
            if m == 0xE:                                # fipr fvm,fvn
                fm, fn = ((op >> 8) & 3) * 4, ((op >> 10) & 3) * 4
                return set(range(fm, fm + 4)) | set(range(fn, fn + 4)), {fn + 3}
            if m == 0xF:
                if n & 3 == 1:                          # ftrv xmtrx,fvn
                    fv = (n & 12)
                    return set(range(fv, fv + 4)), set(range(fv, fv + 4))
                return set(), {n & 14, (n & 14) + 1}    # fsca
    return None


def int_use(op):
    """(read, written) integer registers r0-r15 of an SH-4 instruction, or None if the opcode is not one this knows.
    The FPU's loads and stores count their address registers (fmov.s @Rm,FRn reads Rm). Branches and calls are not
    here: reads() follows them. A save, mov.l Rm,@-r15, reads only the stack pointer (the value saved is not a
    use); a register copied to itself (mov rN,rN) is not a use either. Each row follows the SH-4 manual's
    instruction formats: n is bits 11-8, m bits 7-4, lo bits 3-0."""
    hi, n, m, lo = op >> 12, (op >> 8) & 15, (op >> 4) & 15, op & 15
    if n == m and (hi, lo) in ((2, 0xA), (3, 0), (3, 2), (3, 3), (3, 6), (3, 7), (3, 8), (3, 0xA), (3, 0xB)):
        # xor, cmp/eq, cmp/hs, cmp/ge, cmp/hi, cmp/gt, sub, subc, subv of a register with itself: the result does
        # not depend on the register's value (a zeroing idiom, or a constant flag), so it is not a use
        return set(), {n} if hi == 2 or (hi == 3 and lo in (8, 0xA, 0xB)) else set()
    if hi == 0:
        if lo in (2, 0xA):                              # stc, sts: Xm -> Rn
            return set(), {n}
        if lo == 3:                                     # bsrf, braf Rn; pref, ocbi, ocbp, ocbwb @Rn; movca.l
            if m in (0, 2, 8, 9, 0xA, 0xB):
                return {n}, set()
            if m == 0xC:                                # movca.l R0,@Rn
                return {0, n}, set()
            return None
        if lo in (4, 5, 6):                             # mov.b/w/l Rm,@(R0,Rn)
            return {0, m, n}, set()
        if lo == 7:                                     # mul.l Rm,Rn
            return {m, n}, set()
        if lo == 8:                                     # clrt, sett, clrmac, ldtlb
            return set(), set()
        if lo == 9:                                     # nop, div0u; movt Rn
            return (set(), {n}) if m == 2 else (set(), set())
        if lo == 0xB:                                   # rts, sleep, rte (the walk ends them)
            return set(), set()
        if lo in (0xC, 0xD, 0xE):                       # mov.b/w/l @(R0,Rm),Rn
            return {0, m}, {n}
        if lo == 0xF:                                   # mac.l @Rm+,@Rn+
            return {m, n}, {m, n}
        return None
    if hi == 1:                                         # mov.l Rm,@(disp,Rn)
        return {m, n}, set()
    if hi == 2:
        if lo < 3:                                      # mov.b/w/l Rm,@Rn
            return {m, n}, set()
        if lo in (4, 5, 6):                             # mov.b/w/l Rm,@-Rn
            if lo == 6 and n == 15:                     # a save
                return {n}, {n}
            return {m, n}, {n}
        if lo in (7, 8, 0xC, 0xE, 0xF):                 # div0s, tst, cmp/str, mulu.w, muls.w
            return {m, n}, set()
        if lo in (9, 0xA, 0xB, 0xD):                    # and, xor, or, xtrct
            return {m, n}, {n}
        return None
    if hi == 3:
        if lo in (0, 2, 3, 5, 6, 7, 0xD):               # cmp/eq, cmp/hs, cmp/ge, dmulu.l, cmp/hi, cmp/gt, dmuls.l
            return {m, n}, set()
        if lo in (4, 8, 0xA, 0xB, 0xC, 0xE, 0xF):       # div1, sub, subc, subv, add, addc, addv
            return {m, n}, {n}
        return None
    if hi == 4:
        if lo in (0, 1, 4, 5, 8, 9):                    # shll, dt, shal, shlr, shar, rotl, rotr, shll2, shlr2...
            if m == 1 and lo in (1, 5):                 # cmp/pz, cmp/pl Rn
                return {n}, set()
            return {n}, {n}
        if lo in (2, 3, 6, 7):                          # sts.l, stc.l @-Rn (a store); lds.l, ldc.l @Rn+ (a load)
            return {n}, {n}
        if lo in (0xA, 0xE):                            # lds Rn,X; ldc Rn,X
            return {n}, set()
        if lo == 0xB:                                   # jsr @Rn, tas.b @Rn, jmp @Rn
            return {n}, set()
        if lo in (0xC, 0xD):                            # shad, shld Rm,Rn
            return {m, n}, {n}
        if lo == 0xF:                                   # mac.w @Rm+,@Rn+
            return {m, n}, {m, n}
        return None
    if hi == 5:                                         # mov.l @(disp,Rm),Rn
        return {m}, {n}
    if hi == 6:
        if lo == 3:                                     # mov Rm,Rn
            return (set(), set()) if n == m else ({m}, {n})
        if lo in (0, 1, 2, 7, 8, 9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF):   # loads, not, swap, neg, extu, exts
            return {m}, {n}
        if lo in (4, 5, 6):                             # mov.b/w/l @Rm+,Rn: Rm is incremented
            return {m}, {n, m}
        return None
    if hi == 7:                                         # add #imm,Rn
        return {n}, {n}
    if hi == 8:
        sub = n
        if sub in (0, 1):                               # mov.b/w R0,@(disp,Rm)
            return {0, m}, set()
        if sub in (4, 5):                               # mov.b/w @(disp,Rm),R0
            return {m}, {0}
        if sub == 8:                                    # cmp/eq #imm,R0
            return {0}, set()
        if sub in (9, 0xB, 0xD, 0xF):                   # bt, bf, bt/s, bf/s: the walk follows them
            return set(), set()
        return None
    if hi == 9:                                         # mov.w @(disp,PC),Rn
        return set(), {n}
    if hi in (0xA, 0xB):                                # bra, bsr: the walk follows them
        return set(), set()
    if hi == 0xC:
        if n in (0, 1, 2):                              # mov.b/w/l R0,@(disp,GBR)
            return {0}, set()
        if n == 3:                                      # trapa
            return set(), set()
        if n in (4, 5, 6, 7):                           # mov.b/w/l @(disp,GBR),R0; mova @(disp,PC),R0
            return set(), {0}
        if n in (8, 0xC):                               # tst #imm,R0; tst.b #imm,@(R0,GBR)
            return {0}, set()
        if n in (9, 0xA, 0xB):                          # and, xor, or #imm,R0
            return {0}, {0}
        if n in (0xD, 0xE, 0xF):                        # and.b, xor.b, or.b #imm,@(R0,GBR)
            return {0}, set()
        return None
    if hi == 0xD:                                       # mov.l @(disp,PC),Rn
        return set(), {n}
    if hi == 0xE:                                       # mov #imm,Rn
        return set(), {n}
    # hi == 0xF: the FPU; its loads and stores read integer registers as addresses
    if lo == 6:                                         # fmov.s @(R0,Rm),FRn
        return {0, m}, set()
    if lo == 7:                                         # fmov.s FRm,@(R0,Rn)
        return {0, n}, set()
    if lo == 8:                                         # fmov.s @Rm,FRn
        return {m}, set()
    if lo == 9:                                         # fmov.s @Rm+,FRn
        return {m}, {m}
    if lo == 0xA:                                       # fmov.s FRm,@Rn
        return {n}, set()
    if lo == 0xB:                                       # fmov.s FRm,@-Rn
        return {n}, {n}
    return set(), set()


def run(op, pc, st, res):
    """the registers one instruction (a delay slot too) reads and writes, into the walk: the float and integer
    argument registers read before written go to res, the state st (written sets, the constants the walk knows,
    FPSCR.SZ and FR) changes"""
    u = fpu_use(op, st['sz'] & 1)                       # sz: bit 0 FPSCR.SZ (moves of pairs), bit 1 FPSCR.FR
    if u == 'fschg':                                    # (frchg: the fr names are the other bank, not the
        st['sz'] ^= 1                                   # arguments, until it is swapped back)
    elif u == 'frchg':
        st['sz'] ^= 2
    elif u is not None and not st['sz'] & 2:
        res['outf'] |= (u[0] & FARGS) - st['wf']
        st['wf'] |= u[1]
    iu = int_use(op)
    if iu is None:
        res['flags'].add(f'opcode {op:04X} at {pc:08X} not decoded')
        return
    r, w = iu
    res['outi'] |= (r & IARGS) - st['wi']
    st['wi'] |= w
    if w or op & 0xF000 == 0xD000:                      # the constants a jump through a register may use
        consts = dict(st['consts'])
        for x in w:
            consts.pop(x, None)
        if op & 0xF000 == 0xD000:                       # mov.l @(disp,pc),rn
            consts[(op >> 8) & 15] = struct.unpack_from('<I', lst.b, (pc & ~3) + 4 + (op & 0xFF) * 4 - lst.BASE)[0]
        st['consts'] = consts


def reads(start):
    """the float (fr4-fr11) and integer (r4-r7) argument registers the routine at start reads before writing them,
    on any path: (set, set, flags)"""
    res = {'outf': set(), 'outi': set(), 'flags': set()}
    todo, visited = [(start, frozenset(), frozenset(), {}, 0)], set()
    while todo:
        pc, wf, wi, consts, sz = todo.pop()
        key = (pc, wf, wi, sz)
        if key in visited or len(visited) > 4000:
            continue
        visited.add(key)
        st = {'wf': set(wf), 'wi': set(wi), 'consts': consts, 'sz': sz}
        for _ in range(2000):
            if not (lst.BASE <= pc < lst.BASE + len(lst.b) - 4):
                res['flags'].add(f'left the program at {pc:08X}')
                break
            op = w16(pc)

            def branch_to(target):
                todo.append((target, frozenset(st['wf']), frozenset(st['wi']), st['consts'], st['sz']))

            def slot():
                run(w16(pc + 2), pc + 2, st, res)           # the delay slot runs before the branch
            hi = op & 0xFF00
            if hi in (0x8900, 0x8B00):                      # bt, bf
                branch_to(pc + 4 + lst.sext(op & 0xFF, 8) * 2)
                pc += 2
                continue
            if hi in (0x8D00, 0x8F00):                      # bt/s, bf/s
                slot()
                branch_to(pc + 4 + lst.sext(op & 0xFF, 8) * 2)
                pc += 4
                continue
            if op & 0xF000 == 0xA000:                       # bra (maybe a tail branch to another routine)
                slot()
                pc = pc + 4 + lst.sext(op & 0xFFF, 12) * 2
                continue
            if op & 0xF000 == 0xB000 or op & 0xF0FF in (0x400B, 0x0003):   # bsr, jsr, bsrf: a call
                slot()
                run(op, pc, st, res)                        # jsr @Rn, bsrf Rn read their register first
                st['wi'] |= set(range(8))                   # a call clobbers r0-r7 and fr0-fr11
                st['wf'] |= FARGS
                st['consts'] = {}
                pc += 4
                continue
            if op & 0xF0FF == 0x402B:                       # jmp @rn: a tail jump, followed when rn is known
                slot()
                run(op, pc, st, res)
                t = st['consts'].get((op >> 8) & 15)
                if t is not None and 0x8C020000 <= t < 0x8C200000:
                    pc = t
                    continue
                if t is None:
                    res['flags'].add(f'jump through r{(op >> 8) & 15} at {pc:08X} not followed')
                break
            if op in (0x000B, 0x002B) or op & 0xF0FF == 0x0023:     # rts, rte, braf
                slot()
                run(op, pc, st, res)
                break
            run(op, pc, st, res)
            pc += 2
    return res['outf'], res['outi'], res['flags']


def sigs_in_use():
    """{(callee address, signature): [tests]} from SIGS and from the _Calls recorders the tests set up"""
    tests, _ = dt.load_tests()
    found = {}
    import model                                        # match/tests/model.py, on the path after load_tests
    seen = []
    real_replace, real_table = model._Calls.replace, model._Calls.table

    def rep(self, addr, sig='', *a, **k):
        seen.append((addr, sig))
        return real_replace(self, addr, sig, *a, **k)
    model._Calls.replace = rep
    for name, fn in tests.items():
        for k, sig in dt.FILE_SIGS.get(name, {}).items():
            a = lst.names.get(k) or (int(k[4:], 16) if k.startswith('FUN_') else None)
            if a is not None:
                found.setdefault((a, sig, k), set()).add(name)
        seen.clear()
        try:
            fn(dt.T(1))
        except Exception:
            pass
        for a, sig in seen:
            found.setdefault((a, sig, f'{a:08X} (recorder)'), set()).add(name)
    model._Calls.replace, model._Calls.table = real_replace, real_table
    for k, sig in dt.COMMON_SIGS.items():
        a = lst.names.get(k) or (int(k[4:], 16) if k.startswith('FUN_') else None)
        if a is not None:
            found.setdefault((a, sig, k), set()).add('(common.py)')
    return found


def counts(sig):
    """(integer arguments noted, float arguments noted) by a signature: the integers past the fourth are stack
    words, so at most four"""
    args = sig.split('>')[0]
    return min(len(SIG_INT.findall(args)), 4), args.count('f')


def main():
    short = 0
    cache = {}
    for (addr, sig, label), users in sorted(sigs_in_use().items(), key=lambda x: x[0][0]):
        if not (0x8C020000 <= addr < 0x8C200000) or addr in KNOWN:
            continue
        if addr not in cache:
            cache[addr] = reads(addr)
        rf, ri, flags = cache[addr]
        ni, nf = counts(sig)
        short_f = bool(rf) and max(rf) - 3 > nf
        short_i = bool(ri) and max(ri) - 3 > ni
        if not (short_f or short_i):
            continue
        short += 1
        regs = ','.join([f'fr{r}' for r in sorted(rf)] + [f'r{r}' for r in sorted(ri)])
        print(f'{label:32} {addr:08X} sig {sig!r} notes {ni} int(s), {nf} float(s); the game reads {regs}'
              + (f' [{"; ".join(sorted(flags))}]' if flags else '')
              + f'\n    used by: {", ".join(sorted(users))}')
    print(f'{short} signature(s) short of the callee\'s arguments')
    sys.exit(1 if short else 0)


if __name__ == '__main__':
    main()
