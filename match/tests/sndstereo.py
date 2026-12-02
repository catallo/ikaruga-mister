"""tests for match/src/sndstereo.c (tools/difftest.py; match/GUIDE.md says how they are written)"""

SND_MIDI, SND_SHOT, SND_STEREO = 0x8C175474, 0x8C1755E4, 0x8C175980

# as in sound.py
SIGS = {
    'sdSndSetPanMode': 'i>i', 'sdSndSetMasterVol': 'i>i', 'sdMidiSetFxInLev': 'pi>i', 'sdShotSetFxInLev': 'pi>i',
}


def snd_set_stereo(t):
    """stereo already (nothing happens), mono, and as snd_init leaves it (-1); every port with its own handle"""
    t.shallow = True
    t.poke8(SND_STEREO, t.rng.choice((0, 1, 0xFF)))
    for i in range(8):
        t.poke32(SND_MIDI + 0x20 * i, t.rng.getrandbits(32))
    for i in range(20):
        t.poke32(SND_SHOT + 0x20 * i, t.rng.getrandbits(32))
    return []
