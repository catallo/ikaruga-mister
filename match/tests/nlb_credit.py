"""tests for match/src/nlb_credit.c (tools/difftest.py; match/GUIDE.md says how they are written).

The credit service's state is the test's (the queue, the sequences, the coin settings' pointers). The boot service's
routines (FUN_8c0711ae, FUN_8c0711bc: the table's calls) and the backup's saves (FUN_8c072ef6, FUN_8c0708ba) are
recorders: they log their arguments and return what the test chooses. nlaCheckCreditEnough is not tested: its
game routine polls the G2 system block's GD-ROM DMA status (0xA05F7418), which the harness cannot read (a hardware
access outside RAM), so it cannot run in either run; see the report."""
from model import _Calls

CONF = 0x8C13BD94              # nla_credit_conf
STATE = 0x8C13BDD8             # nla_credit_state: sound[16] at +0x74, sound_write +0xB4, sound_read +0xB8
STATUS = 0x8C13BEB4            # nla_credit_status
BACKUP = 0x8C13BECC            # nla_credit_backup

SIGS = {'FUN_8c0711ae': 'ppp', 'FUN_8c0711bc': 'pppipp', 'FUN_8c072ef6': '', 'FUN_8c0708ba': ''}
UNREACHED = {}


def nlaGetCreditSound(t):
    """the queue: empty (the read and write indices equal) or with sounds waiting, from any place in the ring"""
    r = t.rng
    read = r.randrange(16)
    write = read if r.random() < 0.3 else r.randrange(16)
    for i in range(16):
        t.poke32(STATE + 0x74 + 4 * i, r.choice((1, 2, 0, r.getrandbits(32))))
    t.poke32(STATE + 0xB8, read)
    t.poke32(STATE + 0xB4, write)
    t.ret = 'r0'
    return []


def nlaChangeCreditSequence(t):
    """a player's sequence: any of the four players, start or continue; the boot service is a recorder"""
    r = t.rng
    c = _Calls(t)
    c.replace(0x8C0711AE, 'ppp', 0, 1)
    t.ret = None
    return [r.randrange(4), r.randrange(2)]


def nlaGetCoinMeterCount(t):
    """the old JAMMA coin meters: the address of the state's four counts"""
    t.ret = 'r0'
    return []


def nlaCreditServiceRoutine(t):
    """the coin switches and the coins that went in, to the boot service's credit routine (a recorder that returns
    0 to 3, as the sound count does)"""
    r = t.rng
    c = _Calls(t)
    c.replace(0x8C0711BC, 'pppipp', r.randrange(4), 2)
    coins = t.words([r.randrange(4), r.randrange(4), r.randrange(4), r.randrange(4)])
    t.ret = 'r0'
    return [r.getrandbits(4), coins]


def nlaUpdateCreditData(t):
    """the credits to the backup memory and the back-up RAM: both saves are recorders"""
    c = _Calls(t)
    c.replace(0x8C072EF6, '', 0, 3)
    c.replace(0x8C0708BA, '', 0, 4)
    t.ret = None
    return []
