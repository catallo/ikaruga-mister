"""tests for match/src/st_load.c (tools/difftest.py; match/GUIDE.md says how they are written). st_load_obj01 passes its
async flag to bank_load_ex with the bank's name, number and table (shallow: bank_load_ex reads the disc). st_load_all
calls the three bank loaders with 0: they are noted with their argument (shallow), and bank_load_ex is not run."""

SIGS = {'bank_load_ex': 'ipip>i', 'st_load_bg00': 'i>i', 'st_load_obj00': 'i>i', 'st_load_obj01': 'i>i'}


def st_load_obj01(t):
    t.shallow = True
    t.ret = 'r0'
    return [t.u32(0, 1)]


def st_load_all(t):
    t.shallow = True
    t.ret = None
    return []
