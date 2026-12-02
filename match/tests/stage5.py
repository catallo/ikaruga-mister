"""tests for match/src/stage5.c (tools/difftest.py; match/GUIDE.md says how they are written). The banks, the wipe, the
objects, the sounds and the fog and light calls are shallow: each callee is noted with its arguments (its SIGS below) and
made-up results; the fog and light numbers the routines write are compared as memory. Each routine is straight-line, so
every call runs the whole routine. The fog entry (stage5_fog_a) is deep: its body 8C0C2330 runs in the game's run."""

SIGS = {
    'bank_load_ex': 'ipip>i', 'bank_free': 'i', 'wipe_create': 'i', 'fog_range': 'ff', 'fog_color': 'ccc',
    'fog_fade_set': 'f', 'fog_fade_to': 'b24i', 'light_fade_to': 'b52i', 'snd_midi_play_wait': 'ii>i',
    'snd_midi_play': 'pi>i', 'FUN_8c0d0484': 'fiihh',
    'stage5_load_bg00': 'i', 'stage5_load_obj00': 'i', 'stage5_load_obj01': 'i', 'stage5_load_bg01': 'i',
    'stage5_load_bg02': 'i', 'stage5_load_obj02': 'i',
}


def _shallow(t, args=()):
    t.shallow = True
    return list(args)


def _async(t):
    return _shallow(t, [t.u32(0, 1)])


def stage5_load_obj00(t):
    return _async(t)


def stage5_load_obj01(t):
    return _async(t)


def stage5_load_obj02(t):
    return _async(t)


def stage5_load_obj03(t):
    return _async(t)


def stage5_load_bg00(t):
    return _async(t)


def stage5_load_bg01(t):
    return _async(t)


def stage5_load_bg02(t):
    return _async(t)


def stage5_load_banks_a(t):
    return _shallow(t)


def stage5_free_banks_a(t):
    return _shallow(t)


def stage5_load_banks_b(t):
    return _shallow(t)


def stage5_free_banks_b(t):
    return _shallow(t)


def stage5_load_banks_c(t):
    return _shallow(t)


def stage5_init(t):
    return _shallow(t)


def stage5_wipe(t):
    return _shallow(t)


def stage5_objs(t):
    return _shallow(t)


def stage5_music(t):
    return _shallow(t)


def stage5_fog_a(t):
    return []


def stage5_light_fade(t):
    return _shallow(t)
