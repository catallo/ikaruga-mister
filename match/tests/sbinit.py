"""tests for match/src/sbinit.c (tools/difftest.py; match/GUIDE.md says how they are written)"""

BSG_END = 0x8C0D5774

SIGS = {
    # Sega's libraries (the SDK's headers; syFbrInitEx from its caller)
    'syHwInit': 'p', 'syMallocInit': 'pi', 'syFbrInitEx': 'pipi>i', 'pdInitPeripheral': 'ipp', 'syCallbackInit': '',
    'FUN_8c0221b6': 'ipip', 'syFsInit': '', 'syRtcInit': '>i', 'syFsFinish': '', 'gdFsFinish': '',
    'syCallbackFinish': '', 'pdExitPeripheral': '', 'syFbrExit': '>i', 'syMallocFinish': '', 'syHwFinish': '',
    # Sega's, not named yet: Kamui's wait for the blank and border colour; syRtcFinish; gdFsInit2
    'FUN_8c02a526': 'i', 'FUN_8c029e8e': '',
    'sb_constructors': '', 'sb_destructors': '',
}


# The two tests below are switched off (a leading _ keeps tools/difftest.py from taking them): both routines
# change the interrupt mask with `stc sr,Rn` and `ldc Rm,sr` (Sega's set_imask), which tools/sh4.py does not
# have ("error: Unsupported 0102"). They are written and wait for it: take the _ off when the interpreter can
# do the two instructions. match/try/sbinit_sr.py runs them with an interpreter that has the two, noting each
# value loaded into SR among the calls: both gave "same on 25 calls (calls noted, not run)" (2026-11-27).


def sbInitSystem(t):
    # the heap's start comes from the pointer the linker left at _BSG_END
    t.shallow = True
    t.poke32(BSG_END, t.rng.choice((0x0C1E8000, 0x8C1E7FF0, 0x0C1E7FE1, 0x0C200000 + t.u32(0, 0xFFFFF))))
    return []


def sbExitSystem(t):
    t.shallow = True
    return []
