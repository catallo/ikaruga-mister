"""tests for match/src/nla_credit.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

CONF = 0x8C13BD94                   # NLA_CREDIT_CONF: 17 words (MaxCredit ... CreditRate)
STATUS = 0x8C13BEB4                 # the four chutes' credit bytes
FLASH = 0x8C13BB34                  # Uint8 *: the EEPROM's buffer for the packed settings
SHARED = 0x8C13C9D8                 # DAT_8c13c9d8: the shared-memory use
DIP_MAX = 0x8C0D7B50                # ROM: the MaxCredit of each DIP setting
# the boot ROM service and the EEPROM write (FUN_8c071150 and up): recorders in the credit tests
BOOT4, BOOT5, INIT, MODE, EEPROM = 0x8C071150, 0x8C071160, 0x8C071170, 0x8C07117E, 0x8C070D8C


def _conf(t):
    """a settings record (NLA_CREDIT_CONF) of the test's: the cabinet and chute types, the counts, the rates"""
    r = t.rng
    vals = [r.randrange(1, 1000), r.randrange(4), r.randrange(2), r.randrange(2), r.randrange(16)]
    vals += [r.randrange(16) for _ in range(8)]                     # Sequence
    vals += [r.randrange(256), r.randrange(256), r.randrange(256), r.randrange(256)]   # CoinRate x2, BonusAdd, CreditRate
    return t.words(vals)


def nla_credit_conf_pack(t):
    return [_conf(t), t.buf(11)]


def nla_credit_conf_unpack(t):
    r = t.rng
    c = _Calls(t)
    c.replace(BOOT4, 'p', r.choice((0, 0, 1, 2)), 1)
    src = t.bytes(bytes(r.randrange(256) for _ in range(11)))
    t.ret = 'r0'
    return [src, t.buf(0x44), r.randrange(8)]


def nlaCreditConfForce(t):
    r = t.rng
    c = _Calls(t)
    rates = t.bytes(bytes(r.randrange(256) for _ in range(4)))
    c.replace(BOOT4, 'p', r.choice((0, 0, 0, 1, 2)), 1)
    c.replace(BOOT5, 'i', rates, 2)
    c.replace(EEPROM, '', 0, 3)
    c.replace(INIT, 'pppp', 0, 4)
    c.replace(MODE, 'i', r.choice((0, 3)), 5)
    t.poke32(FLASH, t.buf(0x10))
    t.poke32(SHARED, r.randrange(4))
    t.ret = 'r0'
    mx = r.choice((1, 5, 999, 1000, 0, 12, 2 ** 31, 3))
    num = r.choice((27, 27, 0, 1, 5, 9))
    return [mx, r.randrange(4), r.randrange(2), num, r.randrange(256), r.randrange(256), r.randrange(256),
            r.randrange(256), r.randrange(16), r.randrange(16)]


def nlaGetCreditData(t):
    r = t.rng
    for i in range(16):
        t.poke8(STATUS + i, r.choice((0, 1, 2, 3, r.randrange(256))))
    for k in range(17):
        t.poke32(CONF + 4 * k, r.choice((0, 1, 2, 3, r.randrange(16))))
    return [t.buf(0x6C)]


def nlaGetCreditDataP(t):
    return nlaGetCreditData(t)
