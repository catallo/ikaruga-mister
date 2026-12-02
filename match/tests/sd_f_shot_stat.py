"""tests for match/src/sd_f_shot_stat.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdShotGetStat fills a status (sg_sd.h's SDS_SHOT_STAT) through the nine field readers of sd_f_shot_get.c. Those are
recorders here (model.py's _Calls): each notes its arguments (the port handle, the field's address in the status) and
returns what the test chooses, so the status's own writes (its two reserved words, the readers' calls and their
arguments) are compared; the readers' own code is tested in sd_f_shot_get.py. sdSysErrTrap (8C064510) is a recorder
too. The library's state (sd_state, 8C12E430) is junk with a pointer to it set. The path is chosen by the call's number
(_k): no state, a null handle, a null status, the readers done (one of them refused: the status ignores it)."""
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
READERS = {   # the nine readers and their addresses (the names file of sd_f_shot_get.c)
    'err': 0x8C0630BC, 'flg': 0x8C063168, 'vol': 0x8C063550, 'pan': 0x8C0632DC, 'pitch': 0x8C063364,
    'fx_lev': 0x8C063254, 'drct_lev': 0x8C063034, 'cur_adr': 0x8C062FE0, 'total_smp': 0x8C0634D8,
}
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the library's state: 0xD00 bytes of junk (only its address matters to the status)"""
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    return st


def sdShotGetStat(t):
    k = _k('sdShotGetStat')
    t.ret = 'r0'
    c = _Calls(t)
    c.replace(SYS_ERR, 'ii', 0, 1)
    stat = t.buf(0x40)
    handle = t.buf(0x40)
    case = k % 6
    if case == 0:
        t.poke32(STATE, 0)
        return [handle, stat]
    if case == 1:
        _state(t)
        return [0, stat]
    if case == 2:
        _state(t)
        return [handle, 0]
    _state(t)
    for tag, (name, addr) in enumerate(sorted(READERS.items()), 2):
        # the readers return 0, except the error reader in some calls: the status does not look at what they return
        ret = 0x0D000001 if name == 'err' and k % 2 else 0
        r = _Calls(t)
        r.replace(addr, 'ip', ret, tag)
    return [handle, stat]
