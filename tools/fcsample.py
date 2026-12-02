"""fcsample.py PORT SECONDS COUNT [--skip-boot] : sample Ikaruga's own state from a running Flycast through its GDB stub
(Flycast built with ENABLE_GDB_SERVER, run with -config Debug:GDBEnabled=yes,Debug:GDBPort=PORT).

Every SECONDS it stops the game (^C), reads the mode, the frame counter, the 7 task lists (each task's update
routine, from its header) and the stage script's state, prints one line, and lets it run on. Names are from
names_game.tsv. Only memory is read, except with --skip-boot: then the boot wait's countdown (the work of the
task on list 0 whose update is boot_wait_update, 8C080830, +4) is set to 1 once it exists, so the attract
starts at once instead of after 5 minutes.
"""
import socket
import struct
import sys
import time
from collections import Counter


class RSP:
    def __init__(self, port):
        self.s = socket.create_connection(("127.0.0.1", port), timeout=10)
        self.s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)    # else each request waits 40 ms for the last one's acknowledgement
        self.buf = b""

    def _read_packet(self):
        while True:
            while b"$" not in self.buf or b"#" not in self.buf[self.buf.index(b"$"):]:
                self.buf += self.s.recv(65536)
            i = self.buf.index(b"$")
            j = self.buf.index(b"#", i)
            if len(self.buf) < j + 3:
                self.buf += self.s.recv(65536)
                continue
            body = self.buf[i + 1:j]
            self.buf = self.buf[j + 3:]
            self.s.sendall(b"+")
            return body

    def cmd(self, text):
        data = text.encode()
        self.s.sendall(b"$" + data + b"#%02x" % (sum(data) & 0xFF))
        return self._read_packet()

    def stop(self):
        self.s.sendall(b"\x03")
        return self._read_packet()

    def cont(self):
        data = b"c"
        self.s.sendall(b"$" + data + b"#%02x" % (sum(data) & 0xFF))

    def write32(self, addr, v):
        return self.cmd(f"M{addr:x},4:" + struct.pack("<I", v).hex())

    def mem(self, addr, n):
        """n bytes of memory. Requests go out 32 at a time before their replies are read: the stub answers a
        batch at once, where one request at a time costs a wait each (16 MB: 25 s against 11 minutes)."""
        reqs = []
        while n:
            k = min(n, 0x7C0)
            reqs.append((addr, k))
            addr += k
            n -= k
        out = b""
        for i in range(0, len(reqs), 32):
            msg = b""
            for a, k in reqs[i:i + 32]:
                body = f"m{a:x},{k:x}".encode()
                msg += b"$" + body + b"#%02x" % (sum(body) & 0xFF)
            self.s.sendall(msg)
            for _ in reqs[i:i + 32]:
                out += bytes.fromhex(self._read_packet().decode())
        return out


def u32(b, o=0):
    return struct.unpack_from("<I", b, o)[0]


def sample(g):
    mode = g.mem(0x8C174E28, 1)[0]
    prev = g.mem(0x8C174E24, 1)[0]
    frame = u32(g.mem(0x8C174E00, 4))
    heads = g.mem(0x8C174E58, 7 * 8)
    lists = []
    for l in range(7):
        t, n, kinds = u32(heads, l * 8), 0, Counter()
        while t and n < 3000:
            h = g.mem(t, 0x18)
            kinds[u32(h, 4)] += 1
            t = u32(h, 0x14)
            n += 1
        lists.append((n, kinds))
    pos = struct.unpack("<f", g.mem(0x8C1E7D24 + 0x40, 4))[0]
    return mode, prev, frame, lists, pos


def main():
    port, every, count = int(sys.argv[1]), float(sys.argv[2]), int(sys.argv[3])
    skip = "--skip-boot" in sys.argv
    for _ in range(50):
        try:
            g = RSP(port)
            break
        except OSError:
            time.sleep(1)
    g.cmd("?")
    g.cont()
    for i in range(count):
        time.sleep(every)
        g.stop()
        mode, prev, frame, lists, pos = sample(g)
        if skip and 0x8C080830 in lists[0][1]:
            t = u32(g.mem(0x8C174E58, 4))
            while t:
                if u32(g.mem(t + 4, 4)) == 0x8C080830:
                    print("    boot wait skipped:", g.write32(t + 0x18 + 4, 1).decode(), flush=True)
                    skip = False
                t = u32(g.mem(t + 0x14, 4))
        print(f"t={i * every:6.0f}s g_mode={mode} prev={prev} g_frame={frame} pos={pos:g} tasks=" +
              " ".join(str(n) for n, _ in lists), flush=True)
        for l, (n, kinds) in enumerate(lists):
            if n:
                print(f"    list {l}: " + ", ".join(f"{a:08X}x{c}" for a, c in kinds.most_common()), flush=True)
        g.cont()
    g.stop()


if __name__ == "__main__":
    main()
