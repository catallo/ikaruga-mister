"""fc_claws.py OUT [SECONDS] [DUMPDIR] : the arcade's program in a running Flycast (tools/fc_run.sh), played into chapter 5
with nobody at the controls, as the port is by IKA_MENU=2 IKA_TEST_LIVES=1 IKA_AUTOFIRE (the title's menu opened by a
poke, PRACTICE of stage 5, the stock put back to 3, the shot held), stopped by a breakpoint as each of the last boss's
claws is made (fig8_spark_make, just after task_create, 8C0C9D50): OUT gets a line B (the frame, the task, 0x220 bytes
of memory from 0xA0 before it: what the heap had left in its work) and a line T for every task then (list, address,
update, the tasks before and after, its block's units); the first four times all of RAM goes to DUMPDIR. The port's side
is IKA_SPARKLOG and IKA_TASKLOG (host/lib.c). This is how the claws' fault was found: the arcade's make stores 0 in the
turn step (+0x38) that the heap leaves as a dead task's link, and ours did not."""
import os, sys, time, struct
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import fcsample as F
import fc_play as P
out = open(sys.argv[1], 'w')
secs = float(sys.argv[2]) if len(sys.argv) > 2 else 330
dumpdir = sys.argv[3] if len(sys.argv) > 3 else None
G = P.Game()
u32 = F.u32
t0 = time.time()
def say(*a): print('[%6.1f]' % (time.time() - t0), *a, flush=True)
# the boot wait cut short
while True:
    time.sleep(1)
    def f(g):
        G.patch(g)
        t = u32(g.mem(0x8C174E58, 4))
        while 0x8C000000 <= t < 0x8E000000:
            if u32(g.mem(t + 4, 4)) == 0x8C080830:
                g.write32(t + 0x18 + 4, 1); return True
            t = u32(g.mem(t + 0x14, 4))
        return False
    if G.stopped(f): break
say('boot wait cut')
def scene(g): return u32(g.mem(0x8C174E24, 4)), g.mem(0x8C1E7D1D, 2)
G.set_held(0, P.BITS['start']); time.sleep(0.3); G.set_held(0, 0)
while True:
    time.sleep(0.3)
    sc, m = G.stopped(scene)
    if sc == 2 and m[1] == 0: break
    if sc == 3: G.set_held(0, P.BITS['start']); time.sleep(0.1); G.set_held(0, 0)
say('title')
time.sleep(0.5)
def openmenu(g):
    g.cmd('M%x,1:00' % 0x8C1E7D1D); g.cmd('M%x,1:01' % 0x8C1E7D1E)
G.stopped(openmenu)
time.sleep(0.6)
def tap(b, s=0.12):
    G.set_held(0, P.BITS[b]); time.sleep(s); G.set_held(0, 0); time.sleep(0.25)
    say(b, G.stopped(scene))
tap('down')
for _ in range(4): tap('right')
G.set_held(0, P.BITS['start']); time.sleep(0.1); G.set_held(0, 0)
t1 = time.time()
while time.time() - t1 < 20:
    def f(g):
        sc, m = scene(g)
        if sc == 2 and m[1] in (6, 7): g.cmd('M%x,1:00' % 0x8C174E48)
        return sc, m, g.mem(0x8C174E48, 1)[0]
    sc, m, at = G.stopped(f)
    if sc != 2: break
    time.sleep(0.02)
say('scene', sc, 'menu', m.hex(), 'attract', at)

import select, glob
names = {}
for fn in glob.glob(os.path.join(ROOT, 'match/names/*.tsv')) + [os.path.join(ROOT, 'names_game.tsv')]:
    for l in open(fn):
        p = l.rstrip('\n').split('\t')
        if len(p) > 2 and p[2] == 'func':
            try: names[int(p[0], 16)] = p[1]
            except ValueError: pass
def nm(a): return names.get(a, '%08x' % a)
BP = 0x8C0C9D50
g = G.g
g.stop()
say('breakpoint', g.cmd('Z0,%x,2' % BP))
g.cont()
n = 0; births = 0
tend = time.time() + secs
while time.time() < tend:
    pkt = None; t_end = time.time() + 0.25
    while pkt is None:
        if b'$' in g.buf:
            pkt = g._read_packet(); break
        g.buf = b''
        left = t_end - time.time()
        if left <= 0: break
        if select.select([g.s], [], [], left)[0]: g.buf += g.s.recv(65536)
    if pkt is None:
        pkt = g.stop()
    regs = bytes.fromhex(g.cmd('g').decode())
    r0 = u32(regs, 0); pc = u32(regs, 16 * 4)
    fr = u32(g.mem(0x8C174E00, 4)); sc = u32(g.mem(0x8C174E24, 4))
    if pc == BP:
        S = r0 - 0x18
        births += 1
        blk = g.mem(S - 0xA0, 0x220)
        out.write('B %u %08x %s\n' % (fr, S, blk.hex()))
        # every task: list, address, update, prev, next, units
        for l in range(7):
            t = u32(g.mem(0x8C174E58 + 8 * l, 4)); k = 0
            while 0x8C000000 <= t < 0x8E000000 and k < 3000:
                h = g.mem(t - 0x20, 0x38); k += 1
                out.write('T %u %u %08x %08x %08x %08x %u\n' % (fr, l, t, u32(h, 0x24), u32(h, 0x30), u32(h, 0x34), u32(h, 4)))
                t = u32(h, 0x34)
        out.flush()
        w = lambda o: u32(blk, 0xA0 + o)
        say('spark made frame', fr, 'at %08x' % S, 'units', w(-0x1C), '| +0x50: %08x %08x' % (w(0x50), w(0x54)),
            '| words at +0x40: ' + ' '.join('%08x' % w(0x40 + 4 * i) for i in range(6)), '=', nm(w(0x44)))
        if dumpdir and births <= 4:
            data = b''.join(g.mem(a, 0x10000) for a in range(0x8C000000, 0x8E000000, 0x10000))
            open(os.path.join(dumpdir, 'bp_%d_%08x.bin' % (fr, S)), 'wb').write(data)
        g.cmd('z0,%x,2' % BP)
        g.cmd('s')
        g.cmd('Z0,%x,2' % BP)
    n += 1
    G.held[0] = P.BITS['b1'] if (n % 16) else 0
    G.patch(g)
    if 6 <= sc <= 12: g.cmd('M%x,1:03' % 0x8C1E7D26)
    if n % 80 == 0: say('scene', sc, 'frame', fr, 'births', births)
    g.cont()
    if sc == 2 and n > 200: break
g.stop()
