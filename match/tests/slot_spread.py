"""tests for match/src/slot_spread.c (tools/difftest.py; match/GUIDE.md says how they are written). FUN_8c0c93e8 (a slot's
set-up, in the object's draw) is shallow: each call is noted with the object, its slot, mode and offset. The object's byte at
+0x486 has bit 0 set or clear, from the call."""
SIGS = {'FUN_8c0c93e8': 'piii'}


def slot_spread_set(t):
    t.shallow = True
    t.ret = None
    obj = t.buf(0x500)
    t.poke8(obj + 0x486, t.u32(0, 255))
    return [obj]
