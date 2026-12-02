"""tests for match_test/src/tm_loop.c (tools/difftest.py with IKA_PROG=test; match/GUIDE.md says how they are written).

tm_loop is the test program's main routine. Every routine it calls is shallow (the hardware, the heap, the file system,
the pads, the sound driver and the drawing cannot run in a test): each call is noted with its arguments (SIGS). The
routines that steer the start and the frame loop are replaced by recorders that return what the test chooses, per call:
the file system's mount (gdFsMount), the menu's start (tm_menu_init), the page routine's return (tm_page_call), the pad 0's
reset (pdIsPadReset), the tray (gdFsIsTrayOpen) and tm_call_then_zero (the value it returns is the test's choice).
The program's variables (8C0BA398 to 8C0BA480) are junk first, so a variable the routine leaves unset shows."""
from model import _Calls

UNREACHED = {
    'tm_loop': 'the way out when the sixth allocation (the 0x80000 texture buffer) gives nothing (8C04D86A, 8C04D86C): '
               'the harness\'s syMalloc can fail only one of a run\'s first five allocations (tools/difftest.py), and '
               'the five before it take the same way out and are run',
}

SIGS = {
    'tm_init': '', 'FUN_8c047388': '', 'njInitDevice': '', 'njInitSystem': 'iii',
    'njCalcVertexBufferSize': 'p>i', 'njInitVertexBufferEx': 'p', 'syMalloc': 'i>p', 'syFree': 'p',
    'njInitMatrix': 'pi', 'njInit3D': 'pi', 'nuInitTextureBuffer': 'pi', 'njInitTextureEx': 'pipi',
    'FUN_8c048964': '', 'FUN_8c049da0': '', 'tm_page_load': '', 'pdMouseInit': '', 'pdKbdInit': '', 'syMngInit': '',
    'tm_snd_init': '', 'pdGetPeripheral': 'i>p', 'tm_input_update': '', 'nlaVblankFunction': '', 'njStartDraw': '',
    'njRender': '', 'njWaitVBlank': '', 'njExitTexture': '', 'njExitSystem': '', 'tm_snd_finish': '',
    'FUN_8c02e984': '', 'pdKbdExit': '', 'pdMouseExit': '', 'sy_hw_ff_and_stop': '', 'tm_exit': '',
}

GD_FS_MOUNT, PD_IS_PAD_RESET, GD_FS_IS_TRAY_OPEN = 0x8C023720, 0x8C02779C, 0x8C02395A
TM_MENU_INIT, TM_PAGE_CALL, TM_CALL_THEN_ZERO = 0x8C04EEA0, 0x8C04F048, 0x8C04F034

PROGRAM_VARS = 0x8C0BA398               # tm_ready .. the first pass records of tm_vbinfo (0xDC bytes from 8C0BA3B8)
PROGRAM_VARS_END = 0x8C0BA480


def tm_loop(t):
    t.shallow = True
    c = _Calls(t)
    for a in range(PROGRAM_VARS, PROGRAM_VARS_END, 4):      # the variables as junk: the routine sets the ones it uses
        t.poke32(a, t.rng.getrandbits(32))
    c.replace(GD_FS_MOUNT, '', ret=t.u32(0, 1), tag=1)      # 0: mounted; else the routine ends at once
    c.replace(TM_MENU_INIT, '', ret=t.u32(0, 1), tag=2)     # 0: the menu started, the frame loop runs; else it is skipped
    mask = t.u32(1, 7)                                      # the quit conditions that hold: 1 the page, 2 the pad, 4 the tray
    c.replace(TM_PAGE_CALL, '', ret=t.u32(1, 3) if mask & 1 else 0, tag=3)
    c.replace(PD_IS_PAD_RESET, 'i', ret=1 if mask & 2 else 0, tag=4)
    c.replace(GD_FS_IS_TRAY_OPEN, '', ret=1 if mask & 4 else 0, tag=5)
    c.replace(TM_CALL_THEN_ZERO, '', ret=t.u32(0, 1), tag=6)   # the game's routine returns 0; the test also gives 1
    t.ret = None
    return []
