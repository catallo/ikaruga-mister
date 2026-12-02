"""tests for match/src/sound.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA

SND_BANKS, SND_MIDI, SND_MIDI_STATE = 0x8C175464, 0x8C175474, 0x8C175574
SND_SHOT, SND_SHOT_STATE, SND_MEMBLK = 0x8C1755E4, 0x8C175864, 0x8C17597C
SND_STEREO, SND_MUTE, SETTINGS = 0x8C175980, 0x8C175984, 0x8C174D78
STACK = 0x8CFF0000          # tools/difftest.py: the stack pointer at the call
STUB_MEM = 0x8CB00000       # tools/difftest.py: call n of a shallow run returns STUB_MEM + 0x400 * (n % 64)

SIGS = {
    # Sega's sd2 library (sg_sd.h): each returns an SDE_ERR
    'sdSndSetPanMode': 'i>i', 'sdSndSetMasterVol': 'i>i', 'sdSndSetFxPrg': 'ii>i', 'sdSndStopAll': '>i',
    'sdSysSetSlotNum': 'iii>i', 'sdSysHostCmdBufFlush': 'i>i', 'sdMemBlkCreate': 'p>i', 'sdMemBlkSetPrm': 'ppiip>i',
    'sdMidiOpen': 'p>i', 'sdMidiClose': 'p>i', 'sdMidiGetStat': 'pp>i', 'sdMidiSetFxInLev': 'pi>i',
    'sdMidiSeqPlay': 'piii>i', 'sdMidiSeqStop': 'p>i', 'sdMidiSeqStopAll': '>i', 'sdMidiSeqPause': 'p>i',
    'sdMidiSeqContinue': 'p>i', 'sdMidiSeqSetSpeed': 'pii>i',
    'sdShotOpen': 'p>i', 'sdShotClose': 'p>i', 'sdShotGetStat': 'pp>i', 'sdShotSetFxInLev': 'pi>i',
    'sdShotPlay': 'piii>i', 'sdShotStop': 'p>i', 'sdShotStopAll': '>i',
    'FUN_8c05d478': 'pii>i',      # sdBankDownload
    'FUN_8c060fb4': 'pii>i',      # sdMidiSetPan
    'FUN_8c061068': 'pi>i',       # sdMidiSetReleaseMode
    'FUN_8c0610cc': 'pii>i',      # sdMidiSetVol
    'FUN_8c061180': 'p>i',        # sdMltDownload
    'FUN_8c063a58': 'pii>i',      # sdShotSetPan
    'FUN_8c063b0c': 'pi>i',       # sdShotSetReleaseMode
    'FUN_8c063b70': 'pii>i',      # sdShotSetVol
    # this file's own, and disc.c's
    'snd_bank_free': 'i', 'sfx_bank_load_q': 'pi>i', 'snd_port_find': 'piiiii>i', 'snd_midi_start': 'pi>i',
    'snd_midi_play': 'pi>i', 'snd_midi_wait_set': 'pi', 'snd_midi_speed': 'iii', 'snd_midi_stop_all': '',
    'snd_pos_vol': 'pi>i', 'snd_pos_pan': 'p>i', 'snd_shot_start': 'pi>i', 'snd_shot_stop_all': '',
    'snd_shot_stop': 'i', 'disc_dir_set': 'i', 'disc_read': 'pp>p',
}


def _poke(t, addr, data):
    for i, b in enumerate(data):
        t.poke8(addr + i, b)


def _state(t, state=None, pause=None, priority=None, time=None, ident=None):
    """a port's 14 bytes: state, started, pause, fading, time, id, bank, num, priority, vol, vol_now, pan"""
    r = t.rng
    return struct.pack('<4B2H6B',
                       r.choice((0, 1, 1, 2, 3)) if state is None else state, r.choice((0, 1)),
                       r.choice((0, 0, 1)) if pause is None else pause, r.choice((0, 0, 1)),
                       r.choice((0, 0, r.randrange(1, 0x10000), r.randrange(1, 50))) if time is None else time,
                       r.randrange(0x10000) if ident is None else ident,
                       r.randrange(256), r.randrange(256),
                       r.choice((0, 1, 2, 3, 5, 0xF0)) if priority is None else priority,
                       r.randrange(256), r.randrange(256), r.randrange(256))


def _ports(t, midi=True, **kw):
    """every port of one kind: a handle, the status with its flags, the state"""
    ports, state, n = (SND_MIDI, SND_MIDI_STATE, 8) if midi else (SND_SHOT, SND_SHOT_STATE, 20)
    for i in range(n):
        t.poke32(ports + 0x20 * i, 0x8C300000 + 0x100 * i + (0 if midi else 0x4000))
        for o in range(4, 0x1C, 4):
            t.poke32(ports + 0x20 * i + o, t.rng.getrandbits(32))
        t.poke32(ports + 0x20 * i + 0x1C, t.rng.getrandbits(8))        # m_Flg: bit 0 is "playing"
        _poke(t, state + 14 * i, _state(t, **kw))


def _bank(t, slot, nports):
    """a bank file's tables as loaded: 6 MIDI and 6 one-shot sounds; returns a sound's number in each"""
    r = t.rng
    defs = b''
    for _ in range(12):
        first = r.randrange(nports)
        last = r.choice((first, r.randrange(first, nports), r.randrange(first, nports), r.randrange(nports)))
        defs += bytes((r.randrange(256), r.randrange(256), r.randrange(256), first, last,
                       r.choice((0, 1, 2, 3, 5, 0xF0)), r.randrange(256)))
    a = t.bytes(bytes(16) + defs)
    struct.pack_into('<4I', t.mem, a - ARENA, 0, 0, a + 16, a + 16 + 42)
    t.poke32(SND_BANKS + 4 * slot, a)
    return slot << 8 | r.randrange(6)


def _pos(t):
    """a position (or none): the sounds use its x"""
    if t.u32(0, 3) == 0:
        return 0
    return t.values([t.rng.choice((t.rng.uniform(-100.0, 100.0), t.rng.uniform(-400.0, 400.0), 0.0)),
                     t.rng.uniform(-300.0, 300.0), 0.0])


def _port_arg(t, n):
    """a port number as callers pass it: mostly a real one, sometimes -1 or past the end"""
    return t.rng.choice((t.u32(0, n - 1), t.u32(0, n - 1), t.u32(0, n - 1), n - 1, n, n + 5, 0xFFFFFFFF, 0xFFFFFF80,
                         0x7F))


def snd_set_mono(t):
    t.shallow = True
    _ports(t)
    _ports(t, midi=False)
    t.poke8(SND_STEREO, t.rng.choice((0, 1, 0xFF)))
    return []


def snd_init(t):
    t.shallow = True
    _ports(t)
    _ports(t, midi=False)
    for i in range(4):
        t.poke32(SND_BANKS + 4 * i, t.rng.getrandbits(32))
    t.poke32(SND_MEMBLK, t.rng.getrandbits(32))
    t.poke8(SND_STEREO, t.u32(0, 255))
    t.poke8(SND_MUTE, t.u32(0, 255))
    t.poke32(SETTINGS, t.words([t.rng.getrandbits(32), t.rng.choice((0, 1, t.rng.getrandbits(32)))]))
    return []


def sfx_bank_load_q(t):
    """the bank file is what the third call (disc_read) returns: put one there. A file's type is 0 to 5, as in
    the game's own (another leaves the bank type unset). disc_read's stand-in never fails, so the two
    "if (data != 0)" are only taken. Which 0x400 slot the stand-in returns for that call depends on the run's seed
    (tools/difftest.py's stub), so the bank is put in every slot: each run finds it."""
    t.shallow = True
    n = t.u32(0, 7)
    slot = t.u32(0, 3)
    for i in range(4):
        t.poke32(SND_BANKS + 4 * i, t.rng.getrandbits(32))
    t.poke32(SND_MEMBLK, 0x8C310000)
    t.poke32(STACK - 36, t.u32(1, 0x100000))    # the size disc_read would give: the routine's local, under the
                                                # eight words it saves
    ents = [bytes((t.u32(0, 5), t.u32(0, 255), t.u32(0, 255), t.u32(0, 255))) for _ in range(n)]
    for k in range(64):
        b = STUB_MEM + 0x400 * k
        for o, v in enumerate((n, 0x10, 0x100, 0x200)):
            t.poke32(b + 4 * o, v)
        for i in range(n):
            _poke(t, b + 0x10 + 8 * i, ents[i])
            t.poke32(b + 0x14 + 8 * i, 0x80 + 0x10 * i)
    t.ret = 'r0'
    return [t.bytes(b'SFX_TEST.BIN\0'), slot]


def snd_port_find(t):
    r = t.rng
    first = t.u32(0, 12)
    last = r.choice((first, t.u32(first, 19), t.u32(first, 19), t.u32(first, 19), t.u32(0, 19)))
    ident, prio = r.randrange(4), r.choice((0, 1, 2, 3, 5, 5, 0xF0, 200))
    kind = t.u32(0, 5)
    data = b''
    for i in range(20):
        if kind == 0:       # anything: often a free port
            data += _state(t, ident=r.randrange(4))
        elif kind == 1:     # all busy, any priority
            data += _state(t, state=r.choice((1, 2, 3)), ident=r.randrange(4))
        elif kind == 2:     # all busy, the new one's priority or more
            data += _state(t, state=1, priority=r.choice((prio, prio, 5, 0)), ident=r.randrange(4))
        elif kind == 3:     # all busy, no priority, not yet playing: only the same sound can be taken
            data += _state(t, state=1, priority=0, time=0, ident=r.randrange(6))
        elif kind == 4:     # the same priority, equal and different times
            data += _state(t, state=2, priority=r.choice((prio, 5)), time=r.choice((0, 7, 7, 9)), ident=9)
        else:               # all busy with something else
            data += _state(t, state=1, priority=r.choice((0, 0x7F)) if prio == 0 else 0x7F, time=0, ident=9)
    t.ret = 'r0'
    return [t.bytes(data), first, last, ident, prio, r.randrange(256)]


def _start(t, midi):
    """snd_midi_start and snd_shot_start, and what only passes on to them: a sound and the ports"""
    ident = _bank(t, t.u32(0, 3), 8 if midi else 20)
    busy = t.u32(0, 2)
    _ports(t, midi, pause=0, **({'state': 1} if busy else {}))
    t.poke8(SND_STEREO, t.rng.choice((0, 1, 0xFF, 0xFF)))
    t.ret = 'r0'
    return [_pos(t), ident]


def snd_midi_start(t):
    """run with what it calls, when no port waits paused; else its calls are only noted (sdMidiSeqContinue), and
    the port is what snd_port_find's stand-in gives: 0 to 3"""
    args = _start(t, True)
    if t.u32(0, 1):
        t.shallow = True
        for i in range(4):
            t.poke8(SND_MIDI_STATE + 14 * i + 2, t.rng.choice((0, 1, 1, 0x80)))
    return args


def snd_midi_play(t):
    args = _start(t, True)
    t.poke8(SND_MUTE, t.rng.choice((0, 0, 0, 1, 0x80)))
    return args


def snd_midi_wait_update(t):
    t.shallow = True
    _ports(t, state=t.rng.choice((None, 1, 1)))
    first = t.u32(0, 8)
    last = t.rng.choice((first, t.u32(0, 7), 7))
    hdr = t.bytes(bytes(0x18))
    t.bytes(struct.pack('<BBH', first, last, t.rng.randrange(0x10000)))
    return [hdr + 0x18]


def snd_midi_stop(t):
    t.shallow = True
    _ports(t)
    t.poke8(SND_MUTE, t.rng.choice((0, 0, 0, 1)))
    return [_port_arg(t, 8)]


def snd_midi_move(t):
    """snd_pos_pan's stand-in gives 0 to 3: the ports' pans are set near that"""
    t.shallow = True
    _ports(t)
    for i in range(8):
        t.poke8(SND_MIDI_STATE + 14 * i + 13, t.rng.choice((0, 1, 2, 3, 0xFF)))
    return [_port_arg(t, 8), _pos(t)]


def snd_midi_pause(t):
    _ports(t, state=t.rng.choice((None, None, 0, 3)))
    t.ret = 'r0'
    return []


def snd_midi_resume(t):
    _ports(t, pause=t.rng.choice((None, None, 0, 1, 0x80)))
    t.ret = 'r0'
    return []


def snd_midi_play_wait(t):
    """task_create always gives a task here, so "if (w != 0)" is only taken"""
    args = _start(t, True)
    t.poke8(SND_MUTE, t.rng.choice((0, 0, 0, 0, 1)))
    return [t.rng.choice((0, 0, 1, 1, 2, 3, 0x100, 0x101)), args[1]]


def snd_midi_stop_all(t):
    t.shallow = True
    _ports(t)
    return []


def snd_pos_vol(t):
    t.poke8(SND_STEREO, t.rng.choice((0, 1, 0xFF, 0xFF)))
    t.ret = 'r0'
    r = t.rng
    x, vol = ((r.uniform(-100.0, 100.0), t.u32(0, 127)),                    # as in the game
              (r.uniform(-700.0, 700.0), t.u32(0, 127)),                    # often past 127
              (r.uniform(-700.0, 700.0), 0xFFFFFF00 | t.u32(0x80, 0xFF)),   # a volume below 0
              (r.uniform(-2.4, 2.4), 0xFFFFFF80),                           # -128: under -127
              (r.choice((0.0, -0.0)), t.u32(0, 255)))[t.u32(0, 4)]
    return [t.values([x, 1.0, 2.0]), vol]


def snd_pos_pan(t):
    t.poke8(SND_STEREO, t.rng.choice((0, 1, 0xFF, 0xFF)))
    t.ret = 'r0'
    x = t.rng.choice((t.rng.uniform(-63.0, 63.0), t.rng.uniform(-300.0, 300.0), 63.5, -63.5, 64.0, -64.0))
    return [t.values([x, 1.0, 2.0])]


def snd_shot_start(t):
    return _start(t, False)


def snd_shot_play(t):
    args = _start(t, False)
    t.poke8(SND_MUTE, t.rng.choice((0, 0, 0, 1, 0x80)))
    return args


def snd_shot_move(t):
    """snd_pos_pan's stand-in gives 0 to 3: the ports' pans are set near that"""
    t.shallow = True
    _ports(t, midi=False)
    for i in range(20):
        t.poke8(SND_SHOT_STATE + 14 * i + 13, t.rng.choice((0, 1, 2, 3, 0xFF)))
    t.poke8(SND_MUTE, t.rng.choice((0, 0, 0, 0, 1)))
    return [_port_arg(t, 20), _pos(t)]


def snd_shot_pause(t):
    _ports(t, midi=False, state=t.rng.choice((None, None, 0, 3)))
    t.ret = 'r0'
    return []


def snd_shot_resume(t):
    _ports(t, midi=False, pause=t.rng.choice((None, None, 0, 1, 0x80)))
    t.ret = 'r0'
    return []


def snd_shot_stop(t):
    t.shallow = True
    _ports(t, midi=False)
    t.poke8(SND_MUTE, t.rng.choice((0, 0, 0, 1)))
    return [_port_arg(t, 20)]


def snd_shot_fade(t):
    """task_create's stand-in always gives a task, so "if (w != 0)" is only taken"""
    t.shallow = True
    _ports(t, midi=False)
    t.poke8(SND_MUTE, t.rng.choice((0, 0, 0, 0, 1)))
    return [_port_arg(t, 20), t.rng.choice((0x78, t.u32(0, 600), t.rng.getrandbits(32)))]


def snd_frame(t):
    t.shallow = True
    r = t.rng
    for midi in (True, False):
        _ports(t, midi)
        base, n = (SND_MIDI_STATE, 8) if midi else (SND_SHOT_STATE, 20)
        for i in range(n):
            t.poke8(base + 14 * i, r.choice((0, 1, 1, 1, 2, 2, 3, 3, 4, 0xFF)))
            t.poke8(base + 14 * i + 2, r.choice((0, 0, 1, 0x80)))
            if r.randrange(8) == 0:
                t.poke32(base + 14 * i + 4, 0xFFFF | r.randrange(0x10000) << 16)       # the time wraps
    return []


def snd_midi_playing(t):
    _ports(t, ident=t.rng.choice((None, 0x10C, 0x10C)))
    t.ret = 'r0'
    return [_port_arg(t, 8), t.rng.choice((0x10C, 0x10C, 0x1010C, t.rng.randrange(0x10000)))]


def snd_shot_playing(t):
    _ports(t, midi=False, ident=t.rng.choice((None, 0x10C, 0x10C)))
    t.ret = 'r0'
    return [_port_arg(t, 20), t.rng.choice((0x10C, 0x10C, 0x1010C, t.rng.randrange(0x10000)))]
