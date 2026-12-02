"""fc_mode.py: with tools/fc_run.sh running, skip the boot wait, set g_mode to $MODE (default 3) once the title
runs, and sample every 5 seconds (2026-11-27: MODE=3 gave work/sample3.txt, MODE=6 work/sample_stage1.txt)."""
import sys, time, struct
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import fcsample as F
for _ in range(50):
    try: g = F.RSP(3263); break
    except OSError: time.sleep(1)
g.cmd('?'); g.cont()
poked = 0
for i in range(40):
    time.sleep(5)
    g.stop()
    mode, prev, frame, lists, pos = F.sample(g)
    if 0x8C080830 in lists[0][1] and poked == 0:
        t = F.u32(g.mem(0x8C174E58, 4))
        while t:
            if F.u32(g.mem(t + 4, 4)) == 0x8C080830: g.write32(t + 0x18 + 4, 1)
            t = F.u32(g.mem(t + 0x14, 4))
        poked = 1
    elif poked == 1 and prev == 2 and mode == 0:
        g.cmd('M8c174e28,1:%02x' % int(__import__('os').environ.get('MODE', '3'))); poked = 2; print('    g_mode set to', __import__('os').environ.get('MODE', '3'), flush=True)
    print(f"t={i*5:4d}s g_mode={mode} prev={prev} g_frame={frame} pos={pos:g} tasks=" + " ".join(str(n) for n, _ in lists), flush=True)
    for l, (n, kinds) in enumerate(lists):
        if n: print(f"    list {l}: " + ", ".join(f"{a:08X}x{c}" for a, c in kinds.most_common(12)), flush=True)
    g.cont()
