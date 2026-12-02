# Decompiling a routine: the working guide

This is how the C in `match/src` is written and checked. NOTES.md's "Matching: how accuracy is checked" says
what the checks are and why; this is the how-to, with what has been learned so far. Read `match/src/task.c`,
`path.c`, `screen.c` and their tests in `match/tests/` first: they are the pattern.

## The aim

For each routine of Treasure's code (8C078374–8C0D5890), C that does exactly what the game's routine does, for
the MiSTer port. A routine is **done** when either:

- **match**: `tools/check.sh` grades it match (every byte, every address it refers to), or
- **proved by running**: its test in `match/tests/` reports "same on 25 calls" (the check also requires that
  every instruction of the game's routine ran in one of the calls: below).

Byte matching is a bonus, not the goal. Write the C as the listing reads, naturally; if it matches, good. Spend
**at most one** extra attempt on making a near or diff routine match, and only when the difference is clearly
in how the C is written (a local, a statement order). Then write the test and move on. Our compiler is not the
game's exact build, and many routines cannot match however they are written (below).

Never leave a routine without one of the two. Never weaken a test to make it pass: a "DIFFERS" is a fact
about the C (it has caught wrong C copied from Ghidra more than once).

## The loop

    .venv/bin/python -I tools/lst.py -c ADDR [ADDR...]   # Ghidra's C, then the listing (names, constants, FPU)
    # write the C in match/src/FILE.c, its names in match/names/FILE.tsv, tests in match/tests/FILE.py
    tools/check.sh FILE.c                                # this file alone: its tests, then its grades
    .venv/bin/python -I tools/objdis.py work/match/obj/FILE.obj name=ADDR | less   # ours beside the game's
    .venv/bin/python -I tools/mutate.py FILE.c           # last: are the tests strong enough? (a few minutes)

Run everything from the project folder (`ikaruga/`). `tools/check.sh` with no argument is the whole project's
check (it writes the report and the baseline): when several people work at once, only the coordinator runs it.

Ghidra's C is a guide, not the truth: it gets argument counts, lists, signedness and float expressions wrong.
The listing is the truth. Read the listing whenever a test differs.

## Whose files are whose

When working on a range of addresses given to you, you write only:

- `match/src/FILE.c` (one or more, named for what the code is: `player.c`, not `chunk7.c`),
- `match/include/FILE.h` for its structs and prototypes,
- `match/names/FILE.tsv` for the names of routines and data **inside your range** (address, name, kind, comment;
  tab-separated; kind is `func` or `data`),
- `match/tests/FILE.py`.

Do not edit anything else: not `tools/`, not other people's sources, not `names_game.tsv`, `sdk.h`, `task.h`,
`todo.h`, `match/tests/common.py`, `match/cflags.txt`. If one of them needs a change (a tool bug, a shared
signature), say so in your report. Do not run git. Do not use `--accept`.

For a routine or variable **outside your range** that has no name yet, use Ghidra's name: `FUN_8c07f640`,
`DAT_8c175098`, `LAB_8c07cd48`. The tools take such a name as its address. Declare it `extern` at the top of
your own `.c` with the prototype the call shows. For one that has a name (the names files, `tools/lst.py` shows
them), include its header (`task.h`, `ikmath.h`, `path.h`, `screen.h`, `sdk.h`).

Sega's routines (`nj*`, `sy*`, `gd*`, `sd*`, `pd*`, `nu*`) come from the SDK's own headers: `#include "sdk.h"`
gives `<shinobi.h>` and `<Ninja.h>`; others are in
`../sdk/x_kunoichi202/kunoichi202/include` (`<Njutil.h>`, `<sg_sd.h>` ...). Use Sega's types (`Sint32`,
`Uint8`, `Float`, `Angle`, `NJS_POINT3`, `NJS_VECTOR`, `NJS_POLYGON_VTX` ...).

## Writing the C

- Names: lower case with underscores, a module prefix (`task_`, `fade_`, `path_`). A struct for every task's
  work, with a comment per field as it becomes known; unknown fields `unk_24` or padding. No `_q` suffixes:
  either the name is known from what the code does, or say what is unsure in a comment.
- One comment line before each routine: its address and what it does. Comments say what the game does, in
  plain words.
- Functions in the file in address order. Data the file owns (tables, initialised structs) defined in it.
- The compiler's options are fixed (`match/cflags.txt`: `-O4,p`, no C++ exceptions, no auto-inlining, pooled
  strings). The file is compiled as C.

What decides whether it matches, from experience:

- **Types.** `unsigned` against `signed` picks `cmp/hi` against `cmp/gt`, `shlr` against `shar`, `extu` against
  `exts`. A `char`-sized parameter read with `extu.b` is `Uint8`; if the game extends it at each use instead,
  the parameter is `long` and the use has a cast. A division by 4 of an unsigned is `shlr2`.
- **Locals.** Whether a value is kept in a local or read again from memory shows in the listing: follow it
  (`task_remove` keeps `prev` but reads `t->prev` again once).
- **Statement forms.** `if (a) return 1; ... return 0;` and `return cond;` compile differently
  (`screen_out`). `a = b = c = 0;` stores right to left. `x->n--; if (x->n == 0)` reads back after the store.
  A `switch` on small values is compare-and-branch in order.
- **Loops.** `-O4,p` tests a `for`/`while` condition once before the loop and again at the bottom; loops with
  constant small counts are unrolled by 2.
- **Order of the routine's first lines** follows the order values are needed in; try moving a declaration with
  an initialiser to an assignment.
- **`static`**: a routine called only from its own file may have been `static` in the game; that changes how
  its callers keep values in registers across the call (`snd_port_find`).
- **A scratch register left unused for no reason** can mean the routine returns a value nobody uses
  (`disc_dirs_load` returns its last call's result).
- **`if (a || b || c) return;`** in a void routine gives `bf next; bra end; nop`; the inverted form does not.
- **A comma in a `for`'s increment** (`j++, p += 3`) can stop the compiler unrolling a loop the game did not
  unroll (`cnk_strips_scroll`).
- **Byte variables compared**: `U8(x)` in `game.h` (`((Uint8)*(Sint8 *)&(x))`) makes our compiler extend a
  byte once, as the game does, where the plain form extends it twice. Use it when it turns near into match.
- **Callee addresses are not checked by a near or diff grade**, only by the test: `tools/lst.py` names a
  thunk after its target (8C0221B6 shows as `gdFsInit2Ovl` but is a jump to it). Check a call's address in the
  listing (`jsr` through `mov.l #...`) before naming it.
- `match/try/` is for experiments: several forms of one routine in a file, compiled with
  `tools/cw.sh match/try/X.c work/match/X.obj`, compared with
  `tools/objdis.py work/match/X.obj a1=ADDR a2=ADDR | grep -E "^==|words"`.

**What cannot match with this compiler** (do not fight these; write the test):

1. The game's compiler builds constants in registers (`mov #0,r0; or #imm,r0`, `mov #8,r0; shll8 r0`,
   `... shll16; shll8`); ours loads them from the pool. If nothing else differs the grade is near; often it
   moves other values to other registers, and then it is diff.
2. Ours extends a byte twice in a byte comparison (`extu.b r0,r0` twice), or adds `exts.b` after a byte load
   that already sign-extends. Near.
3. The game has `fmac` (`a * b + c` in floats); ours never makes it. Always diff, flagged in the note. The
   test then says "same ..., fmac's product rounded as our fmul's is": that is a pass.
4. The game merges a load and an `add #4` into a post-increment load. Near.
5. In loops with several running indices, and in routines with stack arguments, the game's register
   allocation differs. Diff.

So: if after two or three tries the differences left are of these kinds, stop and write the test.

## Tests

`match/tests/FILE.py` has one function per routine, named as the routine, which makes the routine's arguments
and returns them as a list. `tools/difftest.py` then runs the game's routine and ours 25 times with new random
inputs and compares all of memory, the allocations and the returned value. See `match/tests/path.py` and
`screen.py`. The function gets a `T` (`tools/difftest.py`):

    t.u32(lo, hi)            an integer;      t.f(lo, hi)        a float argument
    t.floats(n, lo, hi)      n floats in memory, returns the address;   t.rising(n)   increasing ones
    t.words([..])            32-bit words in memory;  t.bytes(b)  bytes;  t.values([..floats])
    t.buf(n)                 n bytes of junk for the routine to write to (an output buffer, a struct)
    t.poke32(addr, v), t.poke8(addr, v), t.pokef(addr, x)    set the program's own variables before the call
    t.mem[address - ARENA]   the bytes made so far, to patch (struct.pack_into); ARENA from common
    t.rng                    a random.Random, the same for both runs
    t.ret = 'r0' / 'fr0'     the routine returns an integer or pointer / a float: compare it
    t.shallow = True         do not run what the routine calls: note each call and its arguments
    snap = t.snapshot('stage1_c')   start from the game's RAM at a moment of play (below)

Rules for a good test:

- **Every instruction of the game's routine must run** in one of the 25 calls, or the result is
  "NOT COVERED" and the routine is not done. The message names the addresses never reached: read the listing
  there and give the inputs that take that path. On the last five calls the first, second ... fifth `syMalloc`
  returns 0, so "no memory" paths are reached by themselves. Only a path no input can reach (code after an
  infinite loop, a check the game's own data never fails and the routine cannot be given otherwise) may be
  accepted, by name and reason, in the test file: `UNREACHED = {'routine': 'why'}`. That needs a real reason.
- **The tests must catch broken C**: when a file's tests are done, run `tools/mutate.py FILE.c`. It breaks the
  C in small ways (a constant, a comparison, a sign) and runs the tests on each break; every break must be
  caught. For a survivor: strengthen the test so it catches it, or, if the break changes nothing the routine
  does (a mask bit that is shifted out anyway), say so in the report.
- **Make every path run.** Choose inputs so each `if` goes both ways over the 25 calls: zero and non-zero
  counts, each `switch` state, flags set and clear, null and non-null pointers where the routine tests them.
  A test that only ever takes the early return proves nothing.
- **Deep by default**: what the routine calls is run too (the game's own code, in both runs). That works when
  the callees are pure game code: maths, tasks, memory. `syMalloc`/`syFree` are replaced by a simple allocator.
  What it gives is filled with junk (the same in both runs), as the board's is not cleared: a field the game
  sets to 0 and our C leaves out shows. (A stubbed `task_create`'s work is zeros: deep tests catch more.)
  When a test replaces `task_create` by a recorder (`_Calls.replace`), the work it returns must be junk too
  (`t.buf(0x18 + size) + 0x18`), never `bytes(n)`: `fig8_spark_make` left out the store of 0 to the claw's turn
  step (+0x38) and passed for months on a zeroed work, while in the game the last boss's claws started with what
  a dead shot had left there. `DIFFTEST_JUNK=1 .venv/bin/python -I tools/difftest.py` runs every test with each
  recorder of `task_create` filling its work with junk as it is called (`DIFFTEST_JUNK=zeros`: and every buffer a
  test gives as all zeros junk as well); it writes no `tests.tsv`. Run it after writing a make.
- **Shallow** (`t.shallow = True`) when a callee needs the hardware, files, the display lists or the sound
  driver (most `nj*` drawing, `gd*`, `sd*`, `pd*`), or when running it needs game state you cannot build. Then
  each callee needs its signature in `SIGS` (a dict at the top of your test file, or already in
  `match/tests/common.py`): one letter an argument (`i` integer, `p` pointer, `f` float), then `>` and what
  comes back (`i`, `p`, `f`) if anything: `'njSetPaletteData': 'iip'`, `'task_create': 'ppii>p'`. Take
  signatures from the SDK headers or the callee's listing: a wrong count makes the test compare garbage.
  A stubbed call that returns a pointer returns 0x400 bytes of zeroed memory, never 0; an integer comes back
  as 0 to 3, varying with the run. To steer a routine by what a callee returns (a "not found" path, a 0
  pointer), replace the callee in both runs with a few instructions that log their arguments and return a
  value the test chooses: `_Calls` in `match/tests/model.py` and `_fakes()` in `match/tests/main.py` do this;
  import one of them. A test may also be shallow on some calls and deep on others (`t.shallow` per call).
- A routine's jump table (a `switch` compiled to one) works in tests: references to the routine itself are
  linked to where ours is laid.
- `match/try/testcov.py match/tests/FILE.py` lists the instructions of the game's routines that a test never
  runs: aim for none but the out-of-memory exits.
  In a signature, `p` is a pointer compared by value, except one into the routine's own stack frame, which
  compares as "stack" (where a local sits is the compiler's affair). `b16` (any number) is a pointer to that
  many bytes, whose contents are compared: use it for a struct or vertices the routine builds on its stack and
  hands to the callee (`'njDrawPolygon2DExSetData': 'b64i'` for four 16-byte vertices). `c` and `h` are a
  byte and a halfword (`Uint8`, `Uint16` parameters): only the low 8 or 16 bits are compared, since the game
  may leave junk above them that the callee never reads (check its listing: an `extu.b`, a `mov.b` store).
  Every float the callee reads needs its `f`: `tools/sigaudit.py` (part of the whole check) reads each faked
  callee's code and fails when a signature notes fewer floats than it uses. A C call that leaves out a float
  passes whatever is in the register: in the port, garbage.
- The machine's memory from `syMalloc` and the stack below the routine are filled with junk (the same in both
  runs), as on the board. A field or local the game sets and our C leaves unset shows as a difference.
- A task's work has its header (0x18 bytes) before it: make both (`_fade` in `screen.py`, `_tasks` in
  `common.py`).
- **Snapshots, for routines that live on the game's state** (a player's, an enemy's or a bullet's update and
  draw, anything reading many variables): `snap = t.snapshot('stage1_c')` makes the run start from all 32 MB
  of the game's RAM as it was during play, instead of the bare program. `work/ram/NAME.txt` says what was
  going on in each (the scene, the tasks alive by update routine); `stage1_a` to `stage1_d` are stage 1 with
  the ship firing and moving. `snap.tasks(UPDATE_ADDR)` gives the work of each live task with that update
  routine: pick one with `t.rng.choice(...)` and return it as the argument, so the routine runs on a real
  task. `snap.r32(a)`, `snap.r8(a)`, `snap.rf(a)`, `snap.bytes(a, n)` read the snapshot. Pokes and `t.mem`
  work as before, on top of it. Vary the task and the snapshot over the 25 calls; if a branch needs a state no
  snapshot has, poke it. A routine no snapshot has a task for needs a hand-made work struct, as before.
- A routine that reads the game's variables: poke them. The image is the program as loaded: initialised data
  as on the disc, everything else zero.
- "error: Hardware ..." means a callee touched a device: make the test shallow. "error: NoSig" names the
  callee to add to `SIGS`. "error: Limit" is a loop that did not end: the inputs are not what the routine
  expects (a count read from junk).
- Both runs touching the same bad address (the game writes through a failed allocation, say) counts as the
  same behaviour.
- "DIFFERS ... the game leaves X, ours Y": the C is wrong, or the test gives the routine something it reads
  uninitialised from the stack (rare). Read the listing at the place that computes that value.

## The data

A routine's own tables and initialised structs are defined in its `.c` and named in `match/names/FILE.tsv`
(kind `data`); `tools/check.sh` compares their bytes with the game's ("match  data"). Strings and unnamed
initialisers (`@stringBase0`, `@52`) are placed by the tool through the code that refers to them. Variables
without an initialiser (the game's bss, above 8C120000) are only declared `extern` in the header and named.
To see data: `python3 -c` with `work/main.bin` (address − 8C020000 is the file offset).

## Shared names to use

- `banks` (8C1E3C44, `Bank[16]`, `model.h`): the loaded banks. A model id is `bank << 16 | model`; a sprite
  id `bank << 16 | set << 8 | sprite`. The flags word every draw routine takes first is described at the top
  of `model.h`.
- `pads` (8C174D70, two `Pad *`, `main.h`): +8 held, +0xC not held, +0x10 pressed, +0x14 released.
- Screen on its side: `side_pos` (`text.h`) turns a player's-view position into the screen's.
- Sound: `snd_*` (`sound.h`); a sound number is bank file << 8 | index. Disc: `disc_*` (`disc.h`).
- `sprintf` (8C074D0C): names_sdk.tsv calls it `sscanf` (Sega's object is named so), but it is sprintf; use `sprintf`.
- Lights `light_*` (`light.h`), fog `fog_*` (`fog.h`), sprites `sprite_*` (`sprite.h`, `sprite2d.h`), text
  `text_*` (`text.h`), models `model_*` (`model.h`), motion `motion_*` (`motion.h`).

## What is known

`NOTES.md` ("The game's top level", "Running it") and `names_game.tsv`: the scenes (`g_mode`), the task
system (7 lists; a task's work follows its 0x18-byte header; update and draw routines take the work), the stage
script engine, the pads, the player. `work/tasks.tsv` lists every `task_create` call with its update and draw
routines and work size: a task kind's three routines belong in one file. `work/script_*.txt` are the stage
scripts, which call many routines directly. `sound_names.tsv` has the sounds' names.

## Reporting

When done with a range, report: the files written; per routine its grade and test result (the last lines of
`tools/check.sh FILE.c`) and the output of `tools/mutate.py FILE.c`; any routine not finished and why; anything found that others need (a struct shared
with another module, a correction to an existing name or header, a tool problem); and the names you gave to
things outside your range that should go into `names_game.tsv`.

## The test program

The disc's image holds a second program, the test program (the GAME TEST MENU that the NAOMI's BIOS runs for its
GAME TEST MODE: input test, game assignments, book-keeping, backup data clear), loaded at the same address as the
game. Its own code is 33 routines, in `match_test/` (laid out as `match/`); the rest of it is the libraries, the same
routines as the game's (`tools/crossmatch.py` says which, and writes `names_test.tsv`). Every tool works on it with
`IKA_PROG=test` in the environment (`tools/prog.py`): `IKA_PROG=test tools/lst.py -c ADDR`,
`IKA_PROG=test tools/check.sh F.c`, `IKA_PROG=test tools/mutate.py F.c`. Routines reached only through a table of
addresses are not found by the disassembler: `work/func_candidates_test.txt` lists the ones added by hand.
