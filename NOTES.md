# Ikaruga (NAOMI GD-ROM) decompilation: the project's working notes

What is known about the arcade program, where everything is, and how it was found, as it was written down while
the work went on (started 2026-11-27). `README.md` is the overview; `match/GUIDE.md` says how a routine is
decompiled and proven; `port/MISTER.md` is the player's guide to the MiSTer version.

## The disc

MAME set `ikaruga`: `rom/gdl-0010.chd` (SHA1 58a592ba217847808940608548a1bfdf0ae9e713) and `rom/ikaruga.zip`
(the NAOMI BIOS set merged, with the DIMM board's PIC `317-5081-jpn.pic`). `tools/ikrom.py rom work/disc`
writes the disc's three files and the decrypted game image:

    IKARUGA.BIN       33,554,432 bytes  sha1 87f1d01ed81a612b44ed2e1bc48098c3ba92c238  the image as the disc has it
    IKARUGA.BIN.dec   33,554,432 bytes  sha1 389caab9ec77347697a9cbdf131355c99791b694  decrypted (DES, the PIC's key)
    NAOMIGD.BIN, BEJ.BIN                the DIMM's boot files

The encryption is CvS2's (`cvs2rom.py`'s DES with each 8-byte block byte-reversed), so the CvS2 port's
`naomi_gd.c` can read this disc too.

The image (header "NAOMI", "-IKARUGA-", serial BEJ0, built 2001-12-20):

| Image offset          | What                                                                            |
|-----------------------|---------------------------------------------------------------------------------|
| 0x000000-0x0F7205     | the game program, loaded at 0x8C020000 (1 MB load), entry 0x8C021000            |
| 0x400000-0x43EA47     | the test program, also loaded at 0x8C020000, entry 0x8C021000                   |
| 0x800000-0x1970000    | the game's files: an ISO9660 volume (a Dreamcast-style disc, IP.BIN first) that  |
|                       | Sega's rmFs/gdRmc read as if it were a GD-ROM (volume LBA base 45000)           |

`tools/romfs.py work/disc/IKARUGA.BIN.dec work/romfs` lists and extracts its 667 files (`work/romfs.txt`): 322
PVR textures, 159 Ninja models (`.NJ`), 93 PVM texture sets, 66 `.BIN`, the Manatee sound driver `MANATEE.DRV`,
and its banks (`.MLT`, `.MPB`, `.MSB`, `.OSB`). Per-stage folders `STG01`-`STG05`, plus `MISC`, `SYSDAT`.

`work/main.bin` and `work/test.bin` are the two programs as loaded (1 MB each).

## The program: what made it

- **Compiled and linked with Metrowerks CodeWarrior for Dreamcast, R2 or later** (settled 2026-11-27):
  - The run-time at 8C077FC0 is CodeWarrior's own, `MSLRuntimeDC.LIB`/`MSLRuntimeDCD.LIB` (`names_cwrt.tsv`):
    `___destroy_global_chain`, `__l_divs`, `__l_divu`, `__l_mods`, `__l_modu` and the rest. libmatch places
    989 bytes of it with R2_FC4's or SDK2.00's library, 852 with R1-FC4's and 658 with R1's.
  - **Treasure's code calls those division helpers 115 times; Sega's SHC-built libraries never do.** SHC
    has its own helpers.
  - SHC is ruled out by trying it as well. `task_create` (8C079314), compiled with SHC 5.0 R28–R32 and 5.1
    R01/R08, even with CvS2's exact options, is nothing like the game's. SHC keeps the arguments on the
    stack across the `syMalloc` call where the game keeps them in r12–r14, and it loads 0x80 from a pool
    where the game has `mov #0,r0; or #128,r0`.
  - Other signs: the start-up is `syStartCwKn Ver 2.07`, the CodeWarrior build of Kunoichi's; the libraries
    are the SDK's CodeWarrior (ELF) builds; and the data has `!bad_alloc!` (some C++).
  - The compilers are in archive.org item `dc-gcc-cw.tar` (`DC-GCC-CW.tar.gz`, sha1
    1063287a496ddb219992d6647fb28079707b661f, unpacked in `../sdk/x_dc-gcc-cw`). It holds two builds of the
    command-line compiler `mwshc.exe`: R2_FC4 (Katana10, 10.1 and 11 have the same file, md5 f5b8ed3a…) and
    SDK2.00's (md5 06702f88…). Both say "Version 2.4 (Engineering Build)", built Mar 21 2000 and May 12
    2000. SDK2.00 is CodeWarrior for Dreamcast R3 Ver.3.02 (Sega, 2000-07-28), and its IDE compiler
    plugin (`bin/plugins/Compiler/MW C-C++ SH.dll`, md5 e01023fd…) differs from R2's. The item also has
    Sega's GCC 2.9 SYSDEV builds.
  - **Run (2026-11-27).** Use: `WINEPATH=Z:\<Command_Line_Tools>`, then
    `mwshc.exe -O4 -mw_fp hardware -Cpp_exceptions off -c m FILE.c`. `-c m` compiles without linking; it
    writes FILE.obj, an ELF. **`-Cpp_exceptions off` is needed**: with exceptions on (the default) every
    routine keeps a frame pointer in r14, which the game's never do. `tools/objdis.py OBJ name=ADDR ...`
    lists each routine beside the game's, word by word, relocations not compared.
  - **Matching byte for byte** with either build at -O2 and above (`match/variants.c`):
    - `rand_seed_set` 8C079524;
    - `rand16` 8C079530, as `t = (rand_seed << 2) + 2; rand_seed = (t * (t + 1)) >> 2;`;
    - `task_end` 8C079474, as `Task *t = (Task *)w - 1; t->dead = 1;`.
  - **`task_create` (`task_create_a`) matches except one thing, the compiler's.** The game builds the
    constant 0x80 as `mov #0,r0; or #128,r0`, where both 2.4 builds load it from the pool. That shifts the
    rest by one instruction, and the rest is otherwise the same.
    - The game does this for constants 0x80–0xFF 1,581 times and loads them from a pool 76 times.
    - No form of the C tried and no pragma changes it (`peephole`, `global_optimizer`,
      `optimize_for_size`, `opt_*`).
    - **So the game was compiled with a later CodeWarrior than these two builds.** The game's start-up is
      Kunoichi 2.06's (Feb 2001).
  - **R3.02's IDE plugin ruled out too (2026-11-27).** The plugin is `MW C-C++ SH.dll` from SDK2.00, "2.3.3
    Build 0001", dated 2 June 2000.
    - **How it was run, with no IDE:** through **mwccwrap**
      (`../toolchains/mwccwrap`, github.com/encounter/mwccwrap, MIT). mwccwrap replaces the IDE's
      `PluginLib3.dll`, the 36 calls the plugin makes to the IDE. It was patched with `-prefsdir DIR`: each
      settings panel the plugin asks for ("C/C++ Compiler", "C/C++ Warnings", "SH Global Optimizer",
      "SH CodeGen") comes from `DIR/<panel>.bin`.
    - **The panels:** the bytes of Sega's own template project, the release target of
      `Stationery/Dreamcast/nosrc_nj(ver2)/nosrc_nj.mcp`, read by `tools/mcpprefs.py`.
    - **The build:** with this machine's clang 20 and lld, for 32-bit Windows (`../toolchains/mwccwrap/build`).
      `compat.c` supplies the C runtime pieces; the import libraries come from `llvm-dlltool`; the headers
      are the `winbuild` conda environment's.
    - **Running it:** in `wine/prefix/drive_c/cwrun`:
      `wine mwccwrap.exe -dll mwsh_r302.dll -prefsdir prefs_release -o X.o X.c`. The template compiles C as
      C++, so `void *` needs casts and names are mangled.
    - **Result:** the same code as the 2.4 command-line builds, with 0x80 from the pool.
      `tools/cwsweep.sh` then set every byte of each panel to 0, 1, 2, 4 and 0xFF in turn. Only these
      change anything:
      - SH CodeGen: byte 2 (floating-point mode) and byte 3 (endianness);
      - SH Global Optimizer: byte 2 (the level);
      - C/C++ Compiler: byte 44 (C++ exceptions, which bring r14 as a frame pointer) and byte 60
        (deferred code generation: the order of the routines);
      - and the prefix file's name.
    - **No setting changes how 0x80–0xFF constants are made.** Every CodeWarrior build here is ruled out;
      the game's is a later one.
- **Sega's libraries, linked as their CodeWarrior (ELF) builds**: Kunoichi2 for NAOMI 2.06 (Feb 2001: Shinobi's
  system modules for the NAOMI), Ninja2 2.01.010 (the 3D library), Kamui2 16.5.3.2 (the PowerVR driver), sd2
  2.50.17 (sound, with the Manatee driver on the AICA), Njutil, the C run-time (`sh4nlfzn`), nlamk2 1.01 and
  nlajammak2 1.02 (the NAOMI's AM and JAMMA libraries), gdCi/cvFs/rmFs (the file system over the ROM image).
- `strings` gives the versions; `work/libmatch_mw2.tsv` the comparison. 25 of the program's 35 version strings
  are in Kunoichi SDK 2.02 exactly; not in any SDK here: Kunoichi 2.06's core (`syInt 2.02`, `sySqk 2.04`,
  `syExtChkKn 2.04`, `syStartCwKn 2.07`, `AIPKN 0.91`), sd2 2.50.17 (the SDK has 2.50.15) and nlamk2 1.01 (0.96).

## The program: layout

| Address              | What                                                                    |
|----------------------|-------------------------------------------------------------------------|
| 8C020000-8C021000    | the image's head (NAOMI header)                                         |
| 8C021000             | `start` -> `START_SYS` (strt1) -> `main` (8C078374)                     |
| 8C0210E8-8C077FC0    | Sega's libraries (Shinobi/Kunoichi, Kamui2, Ninja2, sd2, Njutil, C lib) |
| 8C077FC0-8C078374    | CodeWarrior's run-time                                                  |
| 8C078374-8C0D5890    | Treasure's game code (about 380 KB)                                     |
| 8C0D5890-8C0F7205    | data (the libraries' first, then the game's); bss after, to about 8C200000 |

For scale: CvS2's game code was about 1.2 MB. 

## What has been done

- **Library matching** (`tools/libmatch.py`): each object of the SDK's CodeWarrior libraries
  (`../sdk/x_kunoichi202/kunoichi202/lib/Mwerks`), its relocations as wildcards, looked for in the program; a
  section found once is placed, and failing that each routine alone. 280 KB of sections placed, 1,378 routines and
  107 data objects named by Sega's own symbols (`names_sdk.tsv`, generated from `work/libmatch_mw2.tsv`).
- **Ghidra 12.2 project** (`ghidra_proj/`, program `main.bin`; the test program is `ikaruga_test`), built
  headless by `tools/ghidra/*.java`:
  - `IkSetup.java` (before analysis): the board's memory (RAM to 8E000000, the Holly, PVR, AICA, TA FIFO,
    store-queue and SH-4 register areas), the SDK routines from libmatch, the entry;
  - `IkAddFuncs.java`: functions at listed addresses (routines reached only through pointers, which analysis
    misses: 947 pointer targets with a prologue, then `tools/gapscan.py` for prologues in stretches no function
    covers, until none are left; the game block went from 686 functions to 1,360, 312,590 bytes of routines);
  - `IkSplit.java`: the program split at 8C0D5890 into read-only `text` and writable `data`, so the decompiler
    folds the constant pools (without it every constant is a `PTR_DAT_`);
  - `IkFpscr.java`: FPSCR.SZ and .PR assumed 0 over the code (single precision, 4-byte fmov), as the compiler
    leaves them; without it the decompiler writes every fmov both ways (17,758 lines of `in_FPSCR_SZ`). Only
    Sega's routines switch them (98, mostly Ninja2's chunk drawing, listed in `work/fschg_routines.txt`), so their
    C is wrong where they do; none of Treasure's do;
  - `patch_cspec.py` (rebuild.sh runs it first): Ghidra's SH4 compiler spec, made to say what the ABI does.
    It lists fr12–fr15 (callee-saved) and FPSCR's SZ, PR and FR as unaffected by calls, and drops the
    dr4–dr10 and dr0 argument and result slots, which this single-precision code never uses. Without it the
    decompiler forgot the FPU state after every call and wrote each FPU instruction both ways. It also fused
    two float arguments into one double (`undefined8 param_1`, `CONCAT44`). The output went from 286,870
    lines to 162,596. Branches on the FPU mode fell from 14,396 to 785, CONCAT44 from 11,423 to about 100, and
    the copy of every FPU branch the decompiler drops is no longer noted. The stock file is kept as
    `SuperH4_le.cspec.orig`;
  - `IkNames.java`: names from `names_sdk.tsv`, `names_cwrt.tsv` and `names_game.tsv`;
  - `IkExport.java`: `work/ghidra_out/functions.tsv` and the decompiled C of every routine,
    `work/ghidra_out/decomp_8C0x0000.c` (one file per 64 KB, 162,596 lines).
  `tools/rebuild.sh` runs the whole chain from the disc (14 minutes; it reproduces the project), and
  `tools/rebuild.sh names` applies the names files again and exports (2 minutes).
  3,506 functions (2,052 still `FUN_`); in the game block 1,570 (319,948 bytes; 68 named so far). Its uncovered
  stretches are about 70 KB in 1,300 pieces averaging 54 bytes: constant pools and small tables.
- **The SDK routines the game calls** (`work/sdk_api_used.tsv`): 150. 78 Ninja2 (`nj*`: matrices, sin/cos,
  `njCalcPointEx`, the 2D/3D polygon and texture calls, the chunk models' `njCnk*`, motion, fog, textures), 30
  sound (`sd*`), 15 file (`gdFs*`), 12 system (`sy*`), 7 Njutil (`nu*`), and some C library. 55 more routines in
  the libraries' part that the game calls are not named yet (most are Ninja2's drawing helpers near `njClipZ` and
  `njCnkEasyDrawShapeMotion`, whose object differs from the SDK's build, and Njutil-like ones at 8C0716BE-8C0744AC).
- **Pointers** (`pointers.tsv`): the 19,360 words of the program that hold an address in RAM (11,947 in the code's
  pools pointing into the program, 3,593 in its data, the rest past it). Not filtered yet for numbers that only
  look like addresses.
- **Tasks** (`work/tasks.tsv`, `tools/tasks.py`): the 195 places that make a task, with the update and draw
  routines, work size and list of each (325 routines): a map of the kinds of things in the game.
- **Stage scripts** (`tools/scriptdis.py`, `work/script_*.txt`): all six listed, below.
- **Sound names** (`sound_names.tsv`): the program's own names of its 232 sounds, in 8 tables, one per bank.
- **Game names** (`names_game.tsv`, about 120): `main`, the scenes, the five stages, the task system, the script
  engine and its ops, the boot and attract, the pads.

## The game's top level (so far)

- `main` (8C078374): Ninja2's set-up (`njInitSystem`, `njInit3D`, the vertex and texture buffers, 0x80000 bytes
  of textures), `gdFsMount`, the Manatee driver (`snd_load_driver`), `game_init`, then each frame: input
  (`FUN_8c073732`, `FUN_8c0716be`), the switches (`sw_edges_q`), `mode_frame`, `njWaitVBlank`.
- `mode_frame` (8C0791A8) switches on `g_mode` (8C174E28): 0 runs the scene's tasks (`game_frame`); any other
  value starts a scene through `mode_start` (8C078E5C), which resets the tasks, sounds and screen and sets
  `g_mode` to what the scene's handler returns (0). Scenes: 1 boot (the backup check, then `boot_wait`: 18000
  frames or Start, then 2 or 3), 2 title, 3 a short scene that goes back to 2, 4 reached from the attract by a
  game button, 5 mode select, 6-10 stages 1-5 (each loads `SFX_STnn.BIN`, sets `stage_next_mode` and gives
  `stage_begin_q` (8C083988) its script), 11 a script of its own with stage 3's sounds, 12 not known yet.
- **Tasks.** Everything in a scene is a task (`task_create` 8C079314): a header of 0x18 bytes before its work,
  on one of 7 lists (`task_lists` 8C174E58, each first and last). Header, at the work's address minus:
  0x18 flags (0x80 when made; a stage's task sets 200), 0x14 the update routine, 0x10 the draw routine, 0x0C a
  routine called when it ends, 0x08 the task before, 0x04 the task after. `game_frame` (8C079014, `g_mode` 0)
  updates lists 0-5 (list 6 alone while paused), then `njStartDraw`, draws them, `njRender`. A scene's handler
  (`mode_start` calls it) makes its tasks and returns the next `g_mode` (0 to run them).
- **Stage scripts.** A stage's table (`stage1_table` 8C0E0E34 ...) is a script of 32-bit words that the stage's
  task runs (`script_run` 8C08337C): each frame it calls the handler of the instruction's first word from
  `script_ops` (8C0E0010, 27 ops, `script_op00`-`script_op1a`) and steps by the number of words the handler
  returns, until one returns 0 (wait for the next frame). The script's numbers are integers times 0.0001.
  `tools/scriptdis.py` lists them (`work/script_st1.txt` ... `script_mode11.txt`; all six decode to their
  `stop`). The ops: 0x00 stop; 0x01 begin a path (`path_open_q`); 0x02, 0x03, 0x06 count and test the state's
  counters (8C1E7D24 +0x15, +0x16, +0x26); 0x04 wait for a flag; 0x05 wait until `stage_pos` (8C1E7D64) reaches
  n; 0x07 end of the stage (`g_mode = stage_next_mode`); **0x08-0x0C call a routine of the game, given in the
  script, with 0 to 4 arguments**, which is how a stage makes its enemies and events; 0x12 store a float, 0x16
  an integer; 0x14 and 0x18 call a routine with a flag and three values, waiting while it returns 0 (they move
  the camera's numbers at 8C1E7E48-8C1E7E64 over time, it seems); 0x1A calls 8C0832F0; 0x0D-0x11, 0x13, 0x15,
  0x17, 0x19 are "at P" forms: wait until `stage_pos` reaches P, then do 0x08-0x0C, 0x12, 0x14, 0x16, 0x18.
  The scripts call 140 of the game's routines (`work/script_routines.txt`); an event routine such as
  `FUN_8c09fedc` (stage 1) makes a task (an enemy: work 0x148 bytes, list 5) and gives it a path.
- The program prints its version on the boot screen: "Ikaruga Ver 1.002.004", "(C) Treasure,2001".
- Its strings name its sounds (`MIDI_SONG01A`, `MIDI_SE_VO_*`, `OS_P_SHOT1`, `OS_BS1_HOUDAI` ...) and its menus
  (ARCADE, PRACTICE, RANKING, BOOK KEEPING, CONFIG, CRT TEST, SOUND TEST; DIFFICULTY, EXTEND, PLAYER STOCK).

## Running it

Flycast runs the game headless: no window (SDL's `offscreen` video driver, OpenGL through EGL), with its own
data folder so another Flycast's settings are not touched, and a GDB stub through which `tools/fcsample.py` reads the
game's state as it runs (mode, frames, every task list with each task's update routine, the stage position).
A stock build has neither Lua nor the stub, so a copy is built with `-DENABLE_GDB_SERVER=ON -DUSE_LUA=OFF`
(`../flycast_gdb/flycast`).
Its data folder is `flycast/` here; the BIOS is `flycast/data/flycast/naomi.zip`, the `epr-215*` files of
`rom/ikaruga.zip`.

    tools/fc_run.sh 300                                    # runs for 300 seconds in the background
    .venv/bin/python -I tools/fcsample.py 3263 5 24 [--skip-boot]

What it showed (`work/sample1.txt`-`sample3.txt`): after the boot scene one task (list 0, `boot_wait_update`), `g_frame` going up 59.6 a second;
with `--skip-boot` (the wait's counter set to 1) the title (scene 2), one task with only a draw routine;
`g_mode` set to 3 by hand: scene 3 ran and went back to 2 within 5 seconds; **`g_mode` set to 6 on the title
(`MODE=6 tools/fc_mode.py`): stage 1 ran**, nobody playing: `stage_pos` rose to 2800 and stayed (a boss?),
then began again from 0 at about frame 4200 (the script's second `begin`), and the game went to scene 4 when
the ships were lost (game over?). `tools/tasksummary.py work/sample_stage1.txt` (`work/stage1_runtime_tasks.txt`)
lists every task seen with its creator: the two ships (`player_create_q`, list 2; their update reads the pad,
`player_input_q`), objects by the dozen (`obj_8c09ee18`, up to 100 at once, work 0x14; `obj_8c0910fc`, 75, 0x74;
`obj_8c08d6cc`, 49; `obj_8c09555c`, 42): the bullets and effects, to be told apart next; the enemies on list 3
and 5; and the stage's own tasks that `stage_begin_q` makes (the camera's?, the HUD's?). MAME is the other way, once its two missing files are
there (below). (That run was the attract's demo: `g_attract_q` was still 1.)

**Playing it: `tools/fc_play.py SCRIPT`** feeds the game inputs. The game reads each player's JVS switch bytes
in `pad_read` (8C0788F4), which finds them through one pool word (8C0789B8). fc_play points that word at a
buffer of its own in the dead boot code (8C021020), so what it writes there is what the players hold. A script
is lines such as `skipboot`, `waitmode 0 2`, `tap 1 start`, `hold 1 b1+left`, `sample 20` and `every 3 6`; the
file's docstring lists them all. With `skipboot`, `tap 1 start` on the title (scene 5, mode select), then
`tap 1 b1`, **a real game of stage 1 starts** (scene 6, `g_attract_q` 0, the ship's two tasks on list 2).
`work/play2.txt` is one run (2026-11-27):

- **Holding fire** adds about 12 tasks of `shot_update_q` (8C088874) on list 2. Its creator, `shot_create_q`
  (8C088A08), is called only from the player's code (8C08742C): **the ship's shot**. The shot's draw starts
  8C088564 (list 4), probably the hit effect.
- **Explosions** are bursts of 17–60 `spark_update` (8C08C040) tasks on list 4: position plus velocity, the
  velocity times 0.95 each frame, until they fade. `sparks_burst_q` (8C08C168) throws N of them, called from
  many enemies.
- Still to place: 8C090E04 (list 4, work 0x68, 25 at once while moving), 8C08B44C (work 0x48, made through
  `FUN_8c08b5fc`, which the stage code calls through many small wrappers: an enemy bullet, with its colour in
  argument 3's bit 0x10?), 8C08E514 (0x38), and on list 3 8C0940C8 and 8C090890. On list 0 there are 136
  `obj_8c09ee18`, made by the stage's 8C09EF80, at the stage's start: its intro.
- At this headless speed the game runs at about 15–20 frames a second; the scripts' times are wall-clock.

## Matching: how accuracy is checked

The aim is C that compiles back to the game's own bytes. `tools/check.sh` is the whole check, in about 3
seconds; run it after every change to `match/`. It exits 0 only if nothing got worse and both built files are
the originals.

1. **Each routine is graded against the game** (`tools/matchcheck.py`). `match/src/*.c` is compiled with
   CodeWarrior (`tools/cw.sh`, options in `match/cflags.txt`). A routine's address is its name's, from the
   names files.
   - **match**: every byte of the routine and its constant pool is the game's, with each relocation filled in
     from the names files. So the names it refers to are checked too: `rand_f` matches only because
     `rand16` is at 8C079530. A name not in the files is left open, and the address the game has there is
     proposed for it.
   - **near**: not the same bytes, but the same instructions in every basic block, apart from what the
     compiler alone decides: the order inside a block, nops, `bt` against `bt/s`, and how a constant gets
     into a register. That last one covers the game's compiler's `mov #0,r0; or #imm,r0`, which ours never
     emits. The C is very likely right and waits for the game's compiler. It is not a proof.
   - **diff**: anything else, with a likeness score. `tools/objdis.py work/match/obj/X.obj name=ADDR` shows
     the routine beside the game's.
   A routine that is near or diff is not proved by its bytes, so it is also **run against the game's own**
   (`tools/difftest.py`). `tools/sh4.py` is a small SH-4 interpreter (the integer set, the single-precision
   FPU with both banks, fsca/fsrra/fipr/ftrv; RAM only). For each routine with a test in `match/tests.py`
   (one short function that makes its arguments), 25 times with new random inputs, the game's routine runs
   in one copy of memory and our compiled one in another; then all of memory, the returned value and the
   allocations made must be the same. What they call is the game's own code in both. The result is in the
   note ("run: same on 25 calls") and in `match/tests.tsv`. The interpreter is itself checked each time
   (`--selftest`: the game's division helpers, `rand16`, `njSqrt`, `atan2f`, `screen_out` against known
   results). **Write a test for every routine that does not match.**
2. **The program is built again** (`build/main.bin`). Every fully linked match is laid over a zeroed copy of
   its place in the program; the result must be `work/main.bin`, byte for byte.
3. **The disc's file is built again** (`tools/ikpack.py`, `build/IKARUGA.BIN`). The image with that program
   is encrypted with the PIC's key and must be the disc's own `IKARUGA.BIN` (sha1 87f1d01e…).
4. **Nothing may get worse** (`match/status.tsv`, the baseline). A routine graded lower than last time fails
   the run and the baseline stays; `tools/check.sh --accept` takes the lower grade on purpose.
5. **The report** is `match/PROGRESS.md`: routines and bytes per grade, of Treasure's 1,560 routines and
   319,046 bytes.

The checks were themselves checked (2026-11-27). `spline_slopes` with a `*` for its `/` gave "DIFFERS: at
8CD000D8 the game leaves -5.99925, ours -228.368". A wrong constant and two swapped struct fields in
`task_create` each gave diff and tripped the baseline. One changed byte in `build/main.bin` gave a
different `IKARUGA.BIN`.

Found through it so far (2026-11-27):

- **Treasure's options**, as far as CodeWarrior 2.4 shows them: `-O4,p` (level 4, for speed: loops test
  before they are entered), `-Cpp_exceptions off`, and **auto-inlining off** (`-cw_inline noauto`: `rand_f`
  calls `rand16`). They are in `match/cflags.txt`.
- **Sega's own headers work** (`<shinobi.h>`, `<Ninja.h>` from Kunoichi 2.02; `tools/cw.sh` gives the
  paths), so the C uses Ninja's types and prototypes (`match/include/sdk.h`).
- **Three things the game's compiler does and ours (2.4) cannot**, which is why its build matters:
  1. constants 0x80–0xFF built as `mov #0,r0; or #imm,r0` (in 459 of the 1,560 routines);
  2. no repeated `extu`/`exts`: ours extends a byte twice in a byte comparison, and the game has no such
     pair in 5,400 extensions;
  3. **`fmac`** for `a * b + c` (225 times, in 84 routines). Ours has it only in inline assembly.
  4. a load and a later `add #4` merged into a post-increment load (328 float loads); ours does that only
     for `*p++` written in a loop.
  5. its **register allocation in loops** is better: `spline_slopes` keeps its stack arguments in registers
     where ours reads one again each turn, and seven ways of writing it all gave the same code.
  The near grade puts 1, 2 and 4 aside. A routine with `fmac` stays diff and is flagged. For 3 and 5 the
  run against the game's routine is what shows the C is right.
- **The ceiling with this compiler:** 1,067 routines (68%, but 36% of the bytes: the small ones) have
  neither 1 nor 3 and can match outright. The rest can reach near at best until the game's compiler is found.
- **Writing matters.** `screen_out` matched as four `if (...) return 1;` lines and not as
  `return p->y > 800.0f;` at the end; `task_remove` needed a local for `prev` but `t->prev` read again in
  one place. `match/try/` keeps such experiments.
- **Done:** the task system (`task.c`), the random numbers (`rand.c`), the angle and screen helpers
  (`ikmath.c`), the spline routines of the paths (`path.c`: the natural cubic spline of Okumura's
  algorithm book, 7 channels a key): see `match/PROGRESS.md`.
- **The way of working:** `tools/lst.py -c ADDR` (Ghidra's C and a listing with names, constants and FPU
  instructions) → write the C in `match/src` → name it in `names_game.tsv` → `tools/check.sh` →
  `tools/objdis.py` for what differs → commit.

Not built yet: tests from the running game (a RAM dump from Flycast as the starting memory, so that task
routines can be run on real tasks, where now a test builds its inputs by hand in the program's bare image);
and the data (tables as C arrays, compared as bytes).

## The plan for a MiSTer build

The CvS2 port (`../cvs2-naomi-dc/ports`) is the model, and most of it carries over:

- it compiles the decompiled C for the host as 32-bit, with the NAOMI's RAM at its own address, runs the game as
  a coroutine, and supplies the board (`port/naomi`): **reusable** (the GD-ROM reader decrypts this disc the same
  way; the file system here is an ISO in the image, read through gdFs);
- its renderers (`port/render`, `rd_gl1.c` on the MiSTer's Pinedra) draw a frame's PowerVR-style triangle lists:
  **reusable**;
- its sound runs the AICA's own driver on an emulated ARM7 with the DSP (`port/snd`): **reusable** for
  `MANATEE.DRV`, the driver Ikaruga loads;
- its MiSTer front end, input, saves and the `MiSTer_CVS2`-style launcher: **reusable**.

New for Ikaruga:

1. **The game's C**: the 380 KB of Treasure's code (about 1,360 routines). The aim is a matching
   decompilation: C that CodeWarrior compiles back to the same bytes, as CvS2's does with SHC. That needs
   the compiler run (above). The port uses the same C.
2. **Graphics**: the game draws through Ninja2 and Kamui2, where CvS2 used Sega's NAOMI object library. Two
   ways: (a) write Ninja2's API (the 78 routines used, plus the chunk-model drawing behind them) on the port's
   lists, as the CvS2 port did for `libnlobj` (`port/nl`); or (b) decompile Ninja2's and Kamui2's own code that
   the game uses to C, and take what Kamui2 writes to the Tile Accelerator (polygon headers and vertices, by the
   store queues) into the port's lists, as an emulator's TA does. (b) draws exactly what the board drew and needs
   no guessing about Ninja's rules; its cost is Ninja2's hand-written SH-4 math (ftrv, fipr, fsca), which becomes
   C. Recommended: (b) for Kamui2 and Ninja2's drawing, with Ninja2's matrix and math routines written as C.
3. **Sound calls**: sd2 (the game's 30 `sd*` calls) talks to the Manatee driver through a command buffer in sound
   RAM; its code can be decompiled to C over the port's AICA, in place of CvS2's `snd_nl.c`.
4. **The libraries' system part** (Kunoichi: `sy*`, `pd*`, `gdFs*`, `bu*`, nlam): written for the host, as the
   CvS2 port's `port/naomi` and `port/dc` do for theirs.

## Not done yet, and what is in the way

- **A reference to run.** MAME 0.285 will not start the set: the zip lacks two board ROMs that this MAME wants,
  `sp5001-a.bin` (the JVS I/O board, CRC b52d3777) and `315-6301.ic11` (the DIMM board's firmware, CRC cc7735c7).
  A current `naomi`/`naomigd` BIOS set has them; with them, `./run.sh ikaruga` runs headless (see
  `tools/lua/snaps.lua`). Flycast does run it meanwhile (above).
- **Kunoichi 2.06's NAOMI core and Sega's SHC-format libraries.** `lib.kn` (Kunoichi's NAOMI build) exists
  only as Hitachi SYSROF `.lib` files. Hitachi's `lbr.exe` and `elfcnv.exe` (`../sdk/pcv51r08/bin`) could turn
  them into ELF for `libmatch.py`. Wine is allowed for Hitachi's tools now (SHC runs, in the project's own
  Wine prefix `wine/prefix`); this has not been done yet.
- **The exact CodeWarrior build** (above): later than the two command-line builds here.
- The libraries' unnamed routines that the game calls (55), and the rest of the library area.

## Where things are

    rom/                 your disc and zip (not to be shared)
    roms/                MAME's view of them (links) for ./run.sh
    tools/ikrom.py       the disc -> its files and the decrypted image (uses tools/chd.py, from cvs2-naomi-dc)
    tools/romfs.py       the image's file system
    tools/libmatch.py    SDK objects -> places and names in a program
    tools/gapscan.py     CodeWarrior prologues in what no function covers
    tools/tasks.py       task_create's calls -> work/tasks.tsv
    tools/scriptdis.py   a stage script, listed
    tools/fcsample.py    the running game's state, from Flycast's GDB stub (tools/fc_run.sh starts Flycast)
    tools/fc_mode.py     the same, starting a scene by hand (MODE=6: stage 1)
    tools/fc_play.py     plays it: a script of inputs and samples (above)
    tools/objdis.py      a compiled object beside the game, word by word
    tools/lst.py         a game routine's listing (names, constants, FPU) and Ghidra's C, for writing its C
    tools/check.sh       the accuracy check (above): difftest.py, matchcheck.py, ikpack.py
    tools/sh4.py         the SH-4 interpreter; tools/difftest.py runs the game's routines against ours
    match/tests.py       the inputs for those runs; match/tests.tsv their results
    tools/cw.sh          compiles one file with CodeWarrior (mwshc 2.4) under Wine
    tools/mcpprefs.py    the settings panels of a CodeWarrior project file
    tools/cwsweep.sh     which settings bytes change the compiler's output (through mwccwrap)
    match/src, include   the C written to match; cflags.txt the compiler's options
    match/PROGRESS.md    the report; status.tsv the baseline (both written by check.sh)
    match/try/           experiments (which forms of a routine compile to the game's bytes)
    build/               main.bin and IKARUGA.BIN built again (must be the originals)
    names_cwrt.tsv       CodeWarrior's run-time (from libmatch on dc-gcc-cw's MSLRuntimeDC)
    wine/prefix          the project's own Wine prefix (WINEPREFIX=$PWD/wine/prefix), for Hitachi's tools
    tools/tasksummary.py the tasks a sample saw, with their creators and names
    tools/rebuild.sh     everything from the disc (or "names": the names again)
    sound_names.tsv      the sounds' names
    tools/ghidra/        the Ghidra scripts (above)
    names_sdk.tsv        Sega's names (generated); names_game.tsv: ours (by hand: the record of what is known)
    pointers.tsv         the words that hold addresses
    ghidra_proj/         the Ghidra project
    work/                everything generated (disc files, programs, matches, Ghidra's output)
    .venv/               Python with pycryptodome, capstone, pyelftools (use .venv/bin/python -I)
    ../sdk/              the SDKs and compilers from archive.org (dl/ as downloaded, x_* unpacked)
    ../ghidra/           Ghidra 12.2 (JDK 25 set in support/launch.properties)

To build everything again from the disc: `tools/rebuild.sh` (the steps are in it, commented).

## Next steps

1. **The exact compiler.** Find a CodeWarrior for Dreamcast that builds 0x80–0xFF constants as
   `mov #0,r0; or #imm,r0`. All three builds here are ruled out (above). Look for a 2001 release: Dreamcast
   SDK 2.04J or later, the CodeWarrior that went with Kunoichi 2.06. Either form works: a plugin DLL runs
   through mwccwrap with `-prefsdir`, and a command-line `mwshc.exe` runs directly. Then `task_create_a` in
   `match/variants.c` should match whole, and the matching build can be set up: compile each routine, mask
   relocations, compare (`tools/objdis.py`).
2. **Tell the rest of the objects apart** with `tools/fc_play.py`: the enemies' bullets of each colour (switch
   polarity with b2 and watch what is absorbed), the remaining list-4 kinds (above).
3. **Name the game's systems**, from the top down: the player (its task, the polarity switch, absorbing, the
   power release), bullets (pooled, or tasks?), enemies' common code, collision (`njCollisionCheckSS`'s two
   callers at 8C08A8B0 and 8C08A8EC, which pick a sphere from an object's +0x8/+0xC or +0x10/+0x14), the chain and
   score, the HUD, the file and texture loaders, the sound calls. Each name goes in `names_game.tsv`.
4. **Types**: the task header as a Ghidra struct (IkSetup could make it), then each task kind's work struct.
5. **The port's first step**: boot to the title on the CvS2 port's board and renderer, with the game's C and
   the library layer stubbed, the way `port/tools/gen_host.py` starts one.

## Sources

- The SDKs (archive.org): `kunoichi202` (Sega Naomi Kunoichi SDK 2.02, 2000-11-22, sha1 e7576a95...),
  `NaomiSDK` (the Hitachi compilers pcv51r08 and others, `libwin.zip`), `naomi_dc_000920`. The same files the
  CvS2 decompilation names, with the same SHA-1s.
- The compilers: `dc-gcc-cw.tar` (CodeWarrior for Dreamcast R1–R2_FC4/SDK2.00 and Sega's GCC 2.9 builds,
  `DC-GCC-CW.tar.gz` sha1 1063287a496ddb219992d6647fb28079707b661f).
- The method and the port: `../cvs2-naomi-dc` (README.md, ports/README.md).
