"""tests for match/src/st_banks.c (tools/difftest.py; match/GUIDE.md says how they are written). The two routines pass
their async flag to bank_load_ex with the bank's name, number and table: bank_load_ex is shallow (it loads files from the
disc), noted with its arguments, and its return value is what the test chooses."""

SIGS = {'bank_load_ex': 'ipip>i'}


def st_load_bg00(t):
    t.shallow = True
    t.ret = 'r0'
    return [t.u32(0, 1)]


def st_load_obj00(t):
    t.shallow = True
    t.ret = 'r0'
    return [t.u32(0, 1)]
