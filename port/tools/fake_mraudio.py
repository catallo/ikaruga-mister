#!/usr/bin/env python3
"""fake_mraudio.py PIPE [STATUS]: a stand-in for the MiSTer's /dev/MrAudio, for running the MiSTer build without the core
(the game with IKA_MRAUDIO=PIPE, and IKA_MRAUDIO_STATUS=STATUS when given). The samples written to PIPE (a named pipe,
made if missing) are taken off at 48 kHz stereo 16-bit in real time, as the FPGA takes them, and STATUS says
"rptr: %u, wptr: %u, len: %u" (bytes), rewritten every few ms as the device's read would give it.
Start it before the game (it waits in the pipe's open for the game's writer). Stop it with SIGTERM.
"""
import os
import select
import signal
import sys
import time

RATE = 48000 * 4                      # bytes per second: 48 kHz, two channels, 16 bits
CAP = 1 << 20                         # the ring's size in bytes: reported, not enforced


def main():
    path = sys.argv[1]
    status = sys.argv[2] if len(sys.argv) > 2 else path + ".status"
    signal.signal(signal.SIGTERM, lambda *a: sys.exit(0))
    if not os.path.exists(path):
        os.mkfifo(path)
    state = {"written": 0, "level": 0.0, "last_status": 0.0}

    def put_status(now):
        rptr = int(state["written"] - state["level"]) & 0xFFFFFFFF
        wptr = state["written"] & 0xFFFFFFFF
        tmp = status + ".tmp"
        with open(tmp, "w") as f:
            f.write("rptr: %u, wptr: %u, len: %u\n" % (rptr, wptr, int(state["level"])))
        os.replace(tmp, status)
        state["last_status"] = now

    put_status(time.monotonic())
    while True:
        fd = os.open(path, os.O_RDONLY)          # blocks until the game opens the pipe for writing
        os.set_blocking(fd, False)
        last = time.monotonic()
        while True:
            select.select([fd], [], [], 0.002)
            now = time.monotonic()
            state["level"] = max(0.0, state["level"] - RATE * (now - last))
            last = now
            try:
                data = os.read(fd, 1 << 16)
            except BlockingIOError:
                data = None
            if data == b"":                      # the writer has closed: wait for the next one
                break
            if data:
                state["written"] += len(data)
                state["level"] = min(float(CAP), state["level"] + len(data))
            if now - state["last_status"] >= 0.005:
                put_status(now)
        os.close(fd)


if __name__ == "__main__":
    main()
