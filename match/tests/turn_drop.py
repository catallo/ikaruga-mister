"""tests for match/src/turn_drop.c (tools/difftest.py; match/GUIDE.md says how they are written). The ship pair
(ships_q) is made here; aim_player_index, area_probe, kill_burst and snd_shot_play are recorders (the aim and the area
are the game's, their answers chosen here; the burst and the sound are not run)."""
import struct

from model import _Calls

_CALLS = [0]
SHIPS_Q = 0x8C1E7E88
AIM_PLAYER_INDEX = 0x8C094524
AREA_PROBE = 0x8C08B1E4
KILL_BURST = 0x8C090394
SND_SHOT_PLAY = 0x8C07E1B0


def turn_drop_step(t):
    c = _Calls(t)
    rng = t.rng
    f = rng.uniform
    _CALLS[0] += 1                                  # every state, and both sides, in turn
    state = (0, 1, 2, 3, 4)[_CALLS[0] % 5]
    side = (_CALLS[0] // 5) % 2                     # 0: the drop is right of the ship, 1: left
    px, py = f(-40, 40), f(-40, 40)
    # the ships: level with the drop (above it in state 0, so it stops falling; else anywhere)
    for i in range(2):
        ship = bytearray(rng.getrandbits(8) for _ in range(0x80))
        sx = px + (-5.0 if side == 0 else 5.0) if state == 0 else f(-30, 30)
        sy = py + rng.choice((3.0, -3.0)) if state == 0 else f(-40, 40)
        struct.pack_into('<3f', ship, 0x60, sx, sy, f(-5, 5))
        t.poke32(SHIPS_Q + 4 * i, t.bytes(bytes(ship)))
    w = bytearray(rng.getrandbits(8) for _ in range(0x78))
    w[0x68] = state
    w[0] = rng.choice((0, 1, 1))                    # culled: out of view or not
    struct.pack_into('<3f', w, 4, px, py, f(-5, 5))
    struct.pack_into('<3f', w, 0x10, rng.choice((0.0, f(-1, 1))), rng.choice((0.0, f(-2, 2))), f(-1, 1))
    struct.pack_into('<i', w, 0x20, rng.getrandbits(32) - (1 << 31))
    # the count near the end of the state it is in, so both ways out of each state run
    count = rng.choice({1: (6, 7, 0), 2: (18, 19, 20, 0), 3: (0, 5, 20)}.get(state, (0, 1, 7, 19, 20, 21)))
    x = t.bytes(struct.pack('<BBHf', side, rng.getrandbits(8), count, f(-1, 1)))
    struct.pack_into('<I', w, 0x74, x)
    c.replace(AIM_PLAYER_INDEX, 'p', ret=rng.choice((0, 1)))
    c.replace(AREA_PROBE, 'p', ret=rng.choice((0, 1, 0)))
    c.replace(KILL_BURST, 'fippi', 0)
    c.replace(SND_SHOT_PLAY, 'pi', 0)
    t.ret = 'r0'
    return [t.bytes(bytes(w))]
