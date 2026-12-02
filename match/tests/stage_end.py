"""tests for match/src/stage_end.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
STAGE_POS = 0x8C1E7D64              # stage_pos (stage_state_q +0x40)
STAGE_END_WORD = 0x8C200DF0         # stage_end_word: a pointer to the marker's word

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'model_draw': 'ii>i',
}


def stage_end_update(t):
    t.ret = None
    t.poke32(STAGE_POS, 0)
    pos = t.rng.choice((2700.0, 2700.5, 2699.9, 0.0, 3000.0, t.rng.uniform(-100.0, 4000.0)))
    t.pokef(STAGE_POS, pos)
    work = t.bytes(bytes(0x18) + bytes(4))
    return [work + 0x18]


def stage_end_draw(t):
    t.shallow = True
    t.ret = None
    word = t.bytes(bytes(0x18) + bytes(4))
    t.poke32(word + 0x18, t.rng.getrandbits(32))
    return [word + 0x18]


def stage_end_set(t):
    t.ret = None
    cell = t.buf(4)
    t.poke32(STAGE_END_WORD, cell)
    return [t.rng.getrandbits(32)]


def stage_end_create(t):
    t.ret = None
    return []
