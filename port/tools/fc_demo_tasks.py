"""fc_demo_tasks.py PORT PORTLOG FROM TO AFTER : the arcade's program in a running Flycast, at the frames of demonstration 7
that are the port's frames FROM to TO (found by how far the stream of pad bytes is: PORTLOG is the port's IKA_DEMOLOG):
every task then (its list, its update routine, its work's first 0x50 bytes), as the port's IKA_DEMOTASKS lines.
AFTER: only an occurrence of the scene that begins after that frame of the arcade's own counter."""
import os, struct, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools'))
import fcsample as F

port, log, lo, hi, after = int(sys.argv[1]), sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5])
where = {}
for l in open(log):
    a = l.split()
    if a and a[0] == '7':
        where[a[3][0x52 * 2:0x5c * 2]] = int(a[1])
g = None
for _ in range(60):
    try:
        g = F.RSP(port)
        break
    except OSError:
        time.sleep(1)
u32 = F.u32
g.cmd("?")
g.cont()
t0 = time.time()
near = False
done = set()
while time.time() - t0 < 1400:
    time.sleep(0.02 if near else 1.5)
    g.stop()
    prev = u32(g.mem(0x8C174E24, 4))
    frame = u32(g.mem(0x8C174E00, 4))
    at = None
    if prev == 7 and frame > after:
        st = g.mem(0x8C1E7D24, 0x60)
        at = where.get(st.hex()[0x52 * 2:0x5c * 2])
        if at is not None:
            near = at >= lo - 40
            if lo <= at <= hi and at not in done:
                done.add(at)
                seed = u32(g.mem(0x8C174E90, 4))
                print("7 %d %08x %s | fc frame %d" % (at, seed, st.hex(), frame), flush=True)
                heads = g.mem(0x8C174E58, 7 * 8)
                for l in range(7):
                    t, n = u32(heads, l * 8), 0
                    while 0x8C000000 <= t < 0x8E000000 and n < 400:
                        h = g.mem(t, 0x18 + 0x50)
                        print("T %d %d %08x %08x %s" % (at, l, t, u32(h, 4), h[0x18:].hex()), flush=True)
                        t = u32(h, 0x14)
                        n += 1
    g.cont()
    if at is not None and at > hi:
        break
print("# %d frames sampled: %s" % (len(done), sorted(done)), flush=True)
