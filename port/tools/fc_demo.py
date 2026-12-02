"""fc_demo.py PORT SCENE FROM TO GAP : the arcade's program in a running Flycast (tools/fc_run.sh), for a stretch of a
demonstration (the port's IKA_DEMOLOG, host/lib.c, writes the same each frame): once SCENE plays, nothing
is read until its frame FROM, then until its frame TO a sample every GAP seconds: the frame counter, the stream of pad
bytes, the random seed, the stage's state (0x60 bytes), the tasks of each list, the first ship's work (0x60 bytes)."""
import os, struct, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools'))
import fcsample as F

port, scene, lo, hi, gap = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), float(sys.argv[5])
for _ in range(60):
    try:
        g = F.RSP(port)
        break
    except OSError:
        time.sleep(1)
u32 = F.u32
g.cmd("?")
g.cont()
start = None
t0 = time.time()
while True:
    time.sleep(2.0 if start is None else 0.5)
    g.stop()
    prev = u32(g.mem(0x8C174E24, 4))
    frame = u32(g.mem(0x8C174E00, 4))
    if start is None:
        t = u32(g.mem(0x8C174E58, 4))
        n = 0
        while 0x8C000000 <= t < 0x8E000000 and n < 20:      # the boot wait cut short
            h = g.mem(t, 0x18)
            if u32(h, 4) == 0x8C080830:
                g.write32(t + 0x18 + 4, 1)
                break
            t = u32(h, 0x14)
            n += 1
    if prev == scene and start is None:
        # the stream's bytes left say how far the demonstration is: found from the port's log afterwards
        start = frame
        print("# scene %d at frame about %d, after %.0f s" % (scene, frame, time.time() - t0), flush=True)
    g.cont()
    if start is not None and frame - start >= lo:
        break
    if time.time() - t0 > 1500:
        print("# the scene never came (scene %d)" % prev, flush=True)
        sys.exit(1)
while True:
    time.sleep(gap)
    g.stop()
    prev = u32(g.mem(0x8C174E24, 4))
    frame = u32(g.mem(0x8C174E00, 4))
    st = g.mem(0x8C1E7D24, 0x60)
    seed = u32(g.mem(0x8C174E90, 4))
    heads = g.mem(0x8C174E58, 7 * 8)
    ship = u32(g.mem(0x8C1E7E88, 4))
    work = g.mem(ship, 0x60) if 0x8C000000 <= ship < 0x8E000000 else b''
    g.cont()
    if prev != scene or frame - start > hi:
        break
    print("%u %u %08x %s | %s | %s" % (prev, frame, seed, st.hex(), heads.hex(), work.hex()), flush=True)
