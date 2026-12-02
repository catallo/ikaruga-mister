# Ikaruga (NAOMI) video timing, as Kamui sets it

Status: partly done. The mode dispatch and the two parameter blocks are read from the code. The PowerVR sync
registers (SPG_*) are not written by anything in `work/main.bin`, so their values are not decoded here.
Method: static only (`tools/lst.py` listings, Ghidra's C in `work/ghidra_out/`, the enum in
`sdk/x_kunoichi202/kunoichi202/include/km2enum.h`). No emulator was run.

## 1. Which mode, which routine

- The game calls `kmSetDisplayMode(mode & 0xFFF, ...)` (`work/ghidra_out/decomp_8C050000.c` line 11484; the C is
  `match/src/nj_system.c:576`). Mode 0x038 = `KM_DSPMODE_NTSCNI640x480` (`KM_NTSC` 0 | pseudo-non-interlace 0x08 |
  640x480 0x30), per `km2enum.h`.
- `kmSetDisplayMode` (8C033760) calls `table[mode & 3]`: 0 = `kmyInitializeNTSC` (8C038FE0), 1 = `kmyInitializeVGA`
  (8C039620), 2 = `kmyInitializePAL` (8C039220), 3 = VGA. So 0x038 goes to NTSC. `KM_DSPMODE_VGA640x480` = 0x031
  (`KM_VGA` 1 | non-interlace | 640x480), which goes to VGA. Kamui does not substitute a mode.
- 15 kHz or 31 kHz is not chosen from a cable or monitor register. Kamui has no read of the Dreamcast PCTRA
  (0xFF80002C): no pool word in `main.bin` refers to it. The only other switch is the high word of
  `kmInitDevice`'s argument (`DAT_8c11b2e0`): 0x10000 selects the JAMMA 15/31 kHz tables (8C038C00 / 8C038EA0).
  The game calls `kmInitDevice(0)` (njInitDevice, 8C05B4D6), so the NAOMI table path is used. The register
  0xA05F689C is read by njInitDevice and by `kmyInitializeHardware` as a device ID, not as a monitor check.

## 2. The parameter blocks

Each routine fills a 252-byte stack block and calls `*(0x8C11CEA4)(block)`. Only the offsets below are written;
the rest of the block is left as the stack had it. Values are the stored words (offset, then the value).

| offset | field (guess from use) | NTSC 0x038 (8C038FE0) | VGA 0x031 (8C039620) |
|---|---|---|---|
| 0x00 | h-blank end | 126 | 126 |
| 0x04 | h-blank start | 837 | 837 |
| 0x08 | h-total - 1 | 857 | 857 |
| 0x0C | | 36 | 40 |
| 0x10 | | 516 | 520 |
| 0x14 | v-total - 1 | 524 | 524 |
| 0x18 | | 63 | 63 |
| 0x1C | | 6 | 3 |
| 0x20 | | 364 | 793 |
| 0x24 | | 31 | 15 |
| 0x28 | | 1 | 0 |
| 0x30 | | 1 | 0 |
| 0x48 | | 1 | 1 |
| 0x60 | | 0 | 0 |
| 0x64 | active height | 480 | 480 |
| 0x6C | | 0 | 0 |
| 0x70 | | 22 | 22 |
| 0x74 | | 260 | 520 |
| 0x78 | | 21 | 21 |
| 0xF0 | | 18 | 40 |
| 0xF4 | | 18 | 40 |
| 0xF8 | | 164 | 168 |

The DAT_ globals that the routines also set (8C11CF48/4C/50, the 0x8C11CE9C mode copy) are the derived copies of
these values. The NTSC block (0x038) goes through the "else" branch of its `(mode & 0x2C)` tests, because the
mode has the 0x08 and 0x20 bits.

## 3. Registers

- Kamui's own code writes only the frame-buffer, output and scaler registers, through `kmiWriteRegister` (base
  0xA05F8000): 0x44, 0x48, 0x4C, 0x5C, 0x68, 0x6C, 0x118, 0xE8 (`FUN_8c035bdc`, 8C035BDC), and 0xEC/0xF0 (VO_STARTX/Y)
  and 0xF4 (SCALER_CTL) in `kmyAdjustDisplayCenter` (8C0345E0).
- No code in `main.bin` writes SPG_HBLANK_INT (0xC8), SPG_VBLANK_INT (0xCC), SPG_CONTROL (0xD0), SPG_HBLANK
  (0xD4), SPG_LOAD (0xD8) or SPG_WIDTH (0xE0). Pool words for 0xA05F80DC and 0xA05F80E8 exist only in the game's
  own vblank and video-enable code (8C023DA8, 8C024068), which read SPG_VBLANK and write VO_CONTROL.
- The block goes to `*0x8C11CEA4`. That pointer is never written by a literal in `main.bin`. It is filled at run
  time by the Darkness driver object (`kmyInitializeDriver`, 8C037FE4, through the get-interface at 8C03989C and
  the lookup at 8C039878). The routine it reaches is not in the image. The SPG values therefore come from outside
  `main.bin`: either the NAOMI BIOS or a module it loads. Not resolved.

## 4. Timing, decoded

| | NTSC 0x038 | VGA 0x031 |
|---|---|---|
| pixel clock | 13.5 MHz (not in the block; the published value) | 27 MHz (published) |
| total pixels per line | 858 (857 + 1) | 858 |
| visible pixels | 640 (blanking window 126..837 = 711 clocks) | 640 |
| total lines per frame | 525 (524 + 1) | 525 |
| visible lines | 480 | 480 |
| h-sync / v-sync positions | not in the block (in the SPG registers) | not in the block |
| interlace | no (pseudo-non-interlace: both fields the same, 2 fields per frame) | no |
| line rate | 13.5 MHz / 858 = 15.734 kHz | 27 MHz / 858 = 31.469 kHz |
| refresh | 59.94 Hz (60 fields per second) | 59.94 Hz |

The 858 and 525 totals agree with the published NTSC 640x480 (15.734 kHz, 858x525) and VGA 640x480 (31.469 kHz,
858x525 at 27 MHz). The pixel clock is not in the code I read. It is taken from the published mode, not decoded.

## 5. What the MiSTer's Pinedra output needs

- For mode 0x038: 15.734 kHz line rate, 858 clocks per line at 13.5 MHz, 525 lines, 640x480 picture, 59.94 Hz.
- For VGA 0x031: 31.469 kHz line rate, 858 clocks at 27 MHz, 525 lines, 59.94 Hz.
- Pinedra's core needs to accept both. Whether it can set those totals, or only its fixed modes, is unchecked.
- Blocked on: the SPG register values (h/v sync positions and widths). They need the NAOMI BIOS's
  display module, or a capture of the SPG registers on the running game. Flycast is not used here (no emulator).
