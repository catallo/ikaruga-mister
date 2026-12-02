"""fc_play.py SCRIPT : play Ikaruga in a running Flycast (tools/fc_run.sh) by feeding it inputs.

How: the game turns the raw JVS switch bytes of each player (at 8C14B8A0 + port*0x10, bytes 0 and 1) into its
pad words in 8C0788F4, which finds them through one pool word at 8C0789B8. That word is pointed at a buffer of
our own, 8C021020 (in the boot code, `start`, which never runs again), so whatever is written there is what
the players hold. The JVS bits (byte 0, byte 1 << 8), and what the game makes of them (pad +8 held, +0x10
pressed, +0x14 released):
    start 0x0080 -> 8    up 0x0020 -> 0x10    down 0x0010 -> 0x20    left 0x0008 -> 0x40    right 0x0004 -> 0x80
    b1 0x0002 -> 4       b2 0x0001 -> 2       b3 0x8000 -> 1         (service 0x0040, returned to the caller)

SCRIPT is a file (or - for stdin) of lines, one step each; # starts a comment:
    skipboot             wait for the boot wait (an 18000-frame countdown) and cut it to 1
    wait SECONDS         let it run
    waitmode M [PREV]    run until g_mode == M (and g_mode_prev == PREV)
    hold P BUTTONS       player P (1, 2) now holds BUTTONS (start+b1+left ..., or none), until the next hold
    tap P BUTTONS [S]    hold for S seconds (default 0.2), then release
    poke ADDR SIZE VALUE write memory (hex address, 1/2/4 bytes, value as Python reads it)
    sample [N]           print the state (mode, players, tasks by update routine; the N most common, default 12)
    every S N            print a short state line every S seconds, N times (keeps the held buttons)
    dump NAME            write all 32 MB of RAM (8C000000-8E000000) to work/ram/NAME.bin, with the state line in
                         NAME.txt: a snapshot for tools/difftest.py's tests (t.snapshot = 'NAME')
Each step prints what it did. The emulator runs between steps; it is stopped only to read and write.
"""
import os
import struct
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fcsample as F  # noqa: E402

POOL, BUF, ORIG = 0x8C0789B8, 0x8C021020, 0x8C14B8A0
BITS = {'start': 0x80, 'up': 0x20, 'down': 0x10, 'left': 0x08, 'right': 0x04,
        'b1': 0x02, 'b2': 0x01, 'b3': 0x8000, 'service': 0x40, 'none': 0}
names = {}
for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'names_game.tsv')):
    if line.strip() and not line.startswith('#'):
        p = line.split('\t')
        names[int(p[0], 16)] = p[1]


def nm(a):
    return names.get(a, f'{a:08X}')


class Game:
    def __init__(self, port=3263):
        for _ in range(60):
            try:
                self.g = F.RSP(port)
                break
            except OSError:
                time.sleep(1)
        self.g.cmd('?')
        self.held = [0, 0]
        self.patched = False
        self.g.cont()

    # every access: stop, do it, run on
    def stopped(self, fn):
        self.g.stop()
        try:
            return fn(self.g)
        finally:
            self.g.cont()

    def patch(self, g):
        if not self.patched and F.u32(g.mem(POOL, 4)) == ORIG:
            g.cmd(f'M{BUF:x},20:' + '00' * 0x20)
            g.write32(POOL, BUF)
            self.patched = True
            print('    input buffer in place', flush=True)
        if self.patched:
            for p in (0, 1):
                g.cmd(f'M{BUF + p * 0x10:x},2:' + struct.pack('<H', self.held[p]).hex())

    def set_held(self, p, mask):
        self.held[p] = mask
        self.stopped(self.patch)

    def state(self, g):
        mode, prev, frame, lists, pos = F.sample(g)
        p1, p2 = g.mem(0x8C174D8C, 1)[0], g.mem(0x8C174D9C, 1)[0]
        attract = g.mem(0x8C174E48, 1)[0]
        return mode, prev, frame, lists, pos, p1, p2, attract

    def line(self, st):
        mode, prev, frame, lists, pos, p1, p2, attract = st
        return (f'g_mode={mode} prev={prev} g_frame={frame} attract={attract} p1={p1} p2={p2} pos={pos:g} '
                f'held={self.held[0]:04x},{self.held[1]:04x} tasks=' + ' '.join(str(n) for n, _ in lists))


def buttons(s):
    m = 0
    for b in s.split('+'):
        m |= BITS[b]
    return m


def run(script):
    G = Game()
    t0 = time.time()
    for raw in script:
        line = raw.split('#')[0].split()
        if not line:
            continue
        op, a = line[0], line[1:]
        tag = f'[{time.time() - t0:6.1f}s] {" ".join(line)}'
        if op == 'skipboot':
            done = False
            while not done:
                time.sleep(1)

                def f(g):
                    G.patch(g)
                    t = F.u32(g.mem(0x8C174E58, 4))
                    while t:
                        if F.u32(g.mem(t + 4, 4)) == 0x8C080830:
                            g.write32(t + 0x18 + 4, 1)
                            return True
                        t = F.u32(g.mem(t + 0x14, 4))
                    return False
                done = G.stopped(f)
            print(tag, flush=True)
        elif op == 'wait':
            time.sleep(float(a[0]))
            print(tag, flush=True)
        elif op == 'waitmode':
            want = int(a[0]), (int(a[1]) if len(a) > 1 else None)
            for _ in range(600):
                st = G.stopped(lambda g: (G.patch(g), G.state(g))[1])
                if st[0] == want[0] and (want[1] is None or st[1] == want[1]):
                    break
                time.sleep(0.5)
            print(tag, '->', G.line(st), flush=True)
        elif op == 'hold':
            G.set_held(int(a[0]) - 1, buttons(a[1]))
            print(tag, flush=True)
        elif op == 'tap':
            G.set_held(int(a[0]) - 1, buttons(a[1]))
            time.sleep(float(a[2]) if len(a) > 2 else 0.2)
            G.set_held(int(a[0]) - 1, 0)
            print(tag, flush=True)
        elif op == 'poke':
            n = int(a[1])
            v = int(a[2], 0)
            G.stopped(lambda g: g.cmd(f'M{int(a[0], 16):x},{n:x}:' + v.to_bytes(n, 'little').hex()))
            print(tag, flush=True)
        elif op == 'sample':
            k = int(a[0]) if a else 12
            st = G.stopped(G.state)
            print(tag, '->', G.line(st), flush=True)
            for l, (n, kinds) in enumerate(st[3]):
                if n:
                    print(f'    list {l}: ' + ', '.join(f'{nm(r)}x{c}' for r, c in kinds.most_common(k)), flush=True)
        elif op == 'dump':
            def f(g):
                st = G.state(g)
                data = b''
                for a in range(0x8C000000, 0x8E000000, 0x10000):
                    data += g.mem(a, 0x10000)
                return st, data
            st, data = G.stopped(f)
            out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'work', 'ram')
            os.makedirs(out, exist_ok=True)
            open(os.path.join(out, a[0] + '.bin'), 'wb').write(data)
            lines = [G.line(st)] + [f'list {l}: ' + ', '.join(f'{nm(r)}x{c}' for r, c in kinds.most_common())
                                    for l, (n, kinds) in enumerate(st[3]) if n]
            open(os.path.join(out, a[0] + '.txt'), 'w').write('\n'.join(lines) + '\n')
            print(tag, '->', len(data), 'bytes;', G.line(st), flush=True)
        elif op == 'every':
            for _ in range(int(a[1])):
                time.sleep(float(a[0]))
                print(f'[{time.time() - t0:6.1f}s]', G.line(G.stopped(G.state)), flush=True)
        else:
            raise SystemExit(f'unknown step: {raw!r}')
    G.g.stop()


if __name__ == '__main__':
    run(sys.stdin if sys.argv[1] == '-' else open(sys.argv[1]))
