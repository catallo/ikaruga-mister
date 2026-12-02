# The port without Sega's libraries (begun 2026-11-30)

The aim: a MiSTer (and PC) release that stands where the Capcom vs. SNK 2 ports stand. Their repository has the
decompiled game and none of Sega's libraries: the arcade build links the builder's own SDK, and the ports "do what
Sega's libraries did" in code of their own. Ours compiles the decompiled libraries in: of match/src, 340 files
(51,000 lines) are Treasure's game and 149 files (24,000 lines) are Sega's: Ninja, the 3D library (81 files, 16,000
lines), the sound library (45, 4,600), the NAOMI library (16, 2,400), Shinobi (7, 900).

What is to be written: the calls the game makes, done by code of the port's own (port/own/), with the data's formats
(the chunk models, the motions, the textures: the SDK's public headers describe them) and the machine's behaviour
(the SH-4's FTRV, FIPR, FSCA, FSRRA: port/include/sh4_fpu_host.h) as what it has to agree with. Kamui is already the
port's own (host/kamui.c).

## What the game calls

Counted from the PC build's objects (the game's undefined names that a library file defines):
- Ninja, 99 names: the matrix stack and its maths (njPushMatrixEx, njPopMatrixEx, njTranslate, njRotateX/Y/Z, njScale,
  njCalcPointEx, njGetMatrix, njSetMatrix, njUnitMatrix, njCalcScreen, njSetCamera, njSetPerspective, atan2f ...: about
  25); the 2D and 3D primitives (njDrawPolygon2DEx*, njDrawTexture2DEx*, njDrawTexture3DEx*, njDrawLine*, njDrawPolygon:
  about 20); the chunk models (njCnkEasy/EasyMulti/Simple/SimpleMulti x DrawObject/DrawModel/DrawMotionLink,
  njCnkEasyDrawShapeMotion, njCnkModelClip, njSetConstantAttr/Material, the lights: about 20); the textures
  (nuLoadTexture*, njSetTexture*, njReleaseTexture, the palette: about 15); fog, fade, the back colour, the clip; the
  system's start and end; njCollisionCheckSS, njStartMotionObj, njMotionTransformEx.
- the sound library, 41 names (sdMidi*, sdShot*, sdMemBlk*, the servers).
- Shinobi, 9 (syMalloc, syFree, the clock, sbInitSystem ...); the NAOMI library (the credits, the JVS board, the
  backup).

## How

- port/own/ holds the port's own files. `make pc IKA_OWN=1` (and `mister`) builds with them, leaving out the
  decompiled files they stand for (port/own/REPLACES lists them); without it the build is as before, so the two can
  be run side by side: the same script, the pictures compared pixel by pixel, the game's state by its counts.
- The game's state must not move: a routine whose answer the game's logic reads (the matrices, the collision, the
  motion) gives the same bits. A routine that only draws may give the same picture another way: that is where the
  MiSTer's time goes (94% of a late frame of stage 4 is drawing, 6% the game), so the drawing is written for the
  MiSTer first: a model's chunks to the back end's vertices in one step, no PowerVR parameter stream between.
- The decompiled library files stay in the repository while the arcade build (goal 2) is made from them. Whether
  it can link an SDK's own libraries instead, as CvS2's does, is open (work/libmatch_mw.tsv names 1,997 pieces of the
  game's image as SDK library objects; whether an SDK of Ikaruga's versions can be had is not checked).

## Order

1. The matrix stack and the maths (nj_matrix.c and what stands beside it). Bit for bit.
2. The 2D and 3D primitives, straight to rd.
3. The chunk models: Easy, then EasyMulti, then the Simple ones, their motions and shapes. The big one.
4. The textures and palettes; fog, fade, lights, camera; the start and end.
5. The sound library's calls; Shinobi's and the NAOMI library's.

Not clean-room: the port's own code is written by people (and a model) who have read the decompiled libraries. What
that means for a release is to be weighed, with the CvS2 project's example.

## State

(each slice: what it replaces, how it was checked)

### 1. The matrix stack (2026-11-30)

port/own/own_matrix.c in place of match/src/nj_matrix.c: 19 routines (the stack in the game's buffer, translate,
scale, the three turns and njRotateEx, the unit corner, a point through the matrix, njPostMultiMatrix, the two
quaternion calls), with nj_matrix.c's plain floats while the draw routines run.
- port/tools/own_matrix_check.c: 3,000,000 random calls of the 19 made of each library; the current matrix, a matrix
  in memory and every answer the same bits throughout.
- the PC game, both builds (`make pc`, `make pc IKA_OWN=1`), a blank save, stage 4 and stage 1 as games with the shot
  held, 6,600 frames: six frames of each the same in every pixel, with the exact maths and with the MiSTer's (plain
  maths, the fast strip routes); the strip writers' counts the same.
Not yet built for the MiSTer with IKA_OWN=1.

### 2. The maths beside it (2026-11-30)

port/own/own_math.c in place of nj_3d_vec.c, nj_3d_view.c, nj_3d_collide.c, nj_camera.c, nj_3d_atan.c and
nj_3d_libm.c: njCalcPoint, njCalcVector, njGetTranslation, njTan, njSetPerspective, njControl3D, njCollisionCheckSS,
njCameraExLookAt, njRotateZCameraEx, atan2f and the C library's helpers under it. All feed the game's logic: the
arcade's bits. The arctangent's constants are read from the arcade's image, not kept in the source.
- port/tools/own_math_check.c: 4,000,000 random calls (any float at all for the arctangent and its helpers, spheres
  as near touching as floats come): every answer the same bits. Seven one-line changes tried on the port's own file:
  six caught; the seventh changes nothing a finite matrix can show.
- port/tools/own_check.sh builds and runs both checks.

### 3. The Easy chunk models (2026-11-30)

port/own/own_cnk.c in place of nj_cnk_object.c, nj_cnk_clip.c, nj_cnk_plist.c, nj_cnk_vlist.c, nj_cnk_vertex.c,
nj_cnk_strip.c, nj_cnk_easyclip.c, nj_cnk_nearclip.c and nj_cnk_easy_vnnf.c: njCnkEasyDrawModel, njCnkEasyDrawObject,
njCnkModelClip and the object tree's walk. A model's vertices go to the screen in the host's plain floats (NEON on the
MiSTer), its strips' triangles straight to the renderer (host/ta.c's ika_ta_own_state and ika_ta_own_strip): no
PowerVR parameter is written. What is drawn is what the MiSTer's fast routes in the decompiled files drew.
Still the decompiled library's under it: the draw state's four PowerVR words (nj_param), the texture list, the
light's and material's settings. Not drawn: a bump-mapped chunk as a bump map (the run's last lines count them).

### 4. The polygons, strips and lines drawn by hand (2026-11-30)

port/own/own_prim.c in place of nj_draw2d.c, nj_draw3d.c, nj_draw_line.c, nj_calc_line.c, nj_cnk_tex3d.c and
nj_cnk_texclip.c: njDrawPolygon2DEx*, njDrawTexture2DEx*, njDrawPolygon, njDrawTexture3DEx*, njDrawTexture3DEx,
njDrawLineEx*, njDrawLine2DExSetStrip, njDrawLine3DExSetStrip. Each strip (a line's segment: a quad) straight to the
renderer.

### 5. The multi-light models (2026-11-30)

In own_cnk.c, in place of nj_cnk_mplist.c, nj_cnk_mpoly.c, nj_cnk_mtex.c, nj_cnk_mvertex.c, nj_cnk_mvlist.c and
nj_cnk_mvnnf.c: njCnkEasyMultiDrawModel, njCnkEasyMultiDrawObject. The strip walks are written once for the Easy and
the multi-light vertices. The lights' sum at a vertex is still made as the decompiled files' plain route made it
(double sums), to be compared; a quicker one for the MiSTer is to come, compared by its pictures.

### 6. Motions and the camera's motion (2026-11-30)

port/own/own_motion.c in place of nj_mot_core.c, nj_mot_interp.c, nj_mot_obj.c, nj_mot_link.c and nj_3d_motion.c, and
of host/lib.c's bodies for three routines never decompiled (the camera's motion 8C058BDC, its short angle): a
motion's nodes read in the SDK's public format, a value between two keys along a line or (a spline motion's places
and scales) the Overhauser spline, the object tree walked with each object's place put on the matrix. The values go
onto the matrix stack the game reads back: the decompiled files' sums. Not read, as in the decompiled library: a
motion's quaternion keys and event keys (the run's last lines count any: none in the whole game). Still stand-ins,
as before: the three shape routines (njStartShapeEx, njSetCurShapeInfoSlot, _njCnkPushPopShape).

### 7. The Simple models (2026-11-30)

port/own/own_cnk_simple.c in place of the 26 files nj_cnk_simple_*.c (6,000 lines) and nj_cnk_easy_bump.c. The
arcade's library has some seventy strip writers for these, picked by a chunk's attributes from tables in the image.
What the game's models come to was counted with the decompiled library built with gcc's --coverage and played through
the whole game and the attract loop (port/build_pc_cov; IKA_NODRAW): with one light, vertices with a normal and
vertices with a colour; lit textured strips, textured strips with colours of their own, lit two-sided ones, lit plain
ones, each whole and cut at the near depth; with the light set, vertices with a normal, textured strips and plain
strips wrapped in the environment's picture, not cut. Those are written; any other kind (an environment map with one
light, weighted vertices, a bump map, the depth queue's fade, a cut multi-light strip) is passed over and counted
(own_cnk_undone: none in the whole game). Never run by the game either, in the files of slices 3 and 5: the Easy
models' weighted vertices, the multi-light models' vertex colours, weighted vertices and depth queue; they are
written there, untried.

### 8. Lights, fog, fade, the constant material, the camera (2026-11-30)

port/own/own_light.c in place of nj_light.c and nj_3d_light.c (the single lights and the two light sets as the game
sets them, njCalcScreen); port/own/own_misc.c in place of nj_misc2.c, nj_3d_fog.c and nj_fade.c (njSetConstantAttr,
njSetConstantMaterial, njSetCamera, the camera object's motion set, njCnkEasyDrawShapeMotion, njInitShape,
njSetShapeList, the fog's table, colour and switch, the fade, njExitSystem).

### 9. The draw state the game sets by hand; the last callers of the chunk headers (2026-11-30)

port/own/own_state.c in place of nj_state.c (njTextureFilterMode, njColorBlendingMode, njSetBackColor).
nj_cnk_start.c and nj_cnk_material.c have no caller left and are out of the own build.

### The multi-light vertices the quick way (2026-11-30)

own_cnk.c's multi_quick (own_cnk_quick; IKA_OWN_QUICK=0 or 1; the MiSTer's default, off on the PC): the multi-light
models' vertices in single precision, a direction light met in the model's own space so that no normal is turned
unless a point light needs it. It rounds other than the compared way: stage 4 as a game, twelve frames against the
decompiled library's, at most 38 of 307,200 pixels differ, each by one level of 256
(port/tools/own_game_check.sh 4 IKA_DRAW_EXACT=0 IKA_DRAW_CULL=1 IKA_OWN_QUICK=1).

### 10. The start-up and the frame (2026-11-30)

port/own/own_system.c in place of nj_system.c and nj_frame.c: njInitSystem, njInitGlobal, njInit3D,
njInitVertexBufferEx, njCalcVertexBufferSize, njClipZ, njFogDisable, the callbacks, njStartDraw, njRender. Nothing
is done for the PowerVR's vertex buffers and DMA: no one writes to them any more. The library's variables stay
where the arcade has them in the game's memory (the game's own code reads the screen's by address): the own file
declares them and tools/gen_host.py's host_defs.ld places the names. Checked as the others, and by stage 1's
pictures (the perspective and the back colour are not strips).

### On the MiSTer (2026-11-30)

`make mister IKA_OWN=1 IKA_PGO=use` (the profile recorded with the own build's `IKA_PGO=gen` binary on stage 4 and
stage 2 as games: port/mister/pgo_own, not in the repository). 240 lines, a whole stage as a game with the shot held
(work/mister_bench/full.sh), frames late of the stage's:

| | decompiled library | the port's own | own, the multi-light vertices the quick way |
|---|---|---|---|
| stage 4 (25,010 frames) | 4.0% | 1.9% | 1.4% |
| stage 4's worst 10 seconds | 36% | 21% | 14% |
| stage 2 (19,288 frames) | 0.8% | 0.8% | 0.8% |

The stripped binary is 918 KB (1,139 KB with the decompiled library). The own build ran those stages unattended; its
pictures on the MiSTer have not been captured and compared yet (the PC's are compared; the MiSTer's NEON vertex
routes and the quick lights are other sums). The MiSTer's game is still the decompiled library's build; the own
one is beside it (bin/ikaruga-pinedra.own).

### 11. The textures, the palettes and the loaders (2026-11-30)

port/own/own_tex.c, own_texload.c and own_binary.c (740 lines) in place of nj_texman.c, nj_tex2.c, nj_texfmt.c,
nj_texsize.c, nj_texload.c, nj_palette.c and the utility library's nu_texture.c, nu_texreq.c, nu_texbuf.c,
nu_texfile.c, nu_binary.c (2,160 lines). With them all 76 of the decompiled Ninja and utility files are out of the
own build.

- The two tables the game gives (the images in texture memory, known by a global index and counted by their users;
  the names a list's entries point at, with the two PowerVR words) are kept as the SDK's header lays them out. A
  texture's kind is one row of a table (mip levels, codebook, palette, rectangle, small codebook), and its bytes come
  from that: no size tables read from the arcade's image.
- An image takes the room the arcade's library took, its few unused bytes included, so that the texture words are the
  same in both builds and they can be compared. Texture memory itself is still the port's (host/kamui.c's
  ika_tex_take and ika_tex_give, host/ta.c's ika_vram_write), decoded when a strip is drawn with the words.
- The loaders: a list's files read whole (nuLoadTexture) or a piece a call (nuLoadTextureReq: the same number of
  calls as the arcade's, so a load takes the same frames), a PVM in memory, a palette file, a model file's chunks with
  their POF0 pointers (nuReadBinary).
- Not written, because the game has none (counted in own_tex_undone, 0 over the whole game): list entries in memory,
  on a surface, in the system's area, or continuing the entry before; a palette inside a PVM; the kinds with a
  codebook and a palette both; njReLoadTextureLodNumG (the game's queue for it is never filled).
- Where it is meant to differ from the arcade's library: a texture with no global index read whole from a file gets
  an index of the library's own (the arcade's entered it under the mark of a free image); small-codebook textures
  over 64 x 64 are refused (it read past its size tables); pieces of a file after its texture's end are passed over
  in both loaders (it failed the whole read and not the piece-a-call one). The disc has none of these: all 322 PVR
  files have a global index, as have the 93 PVMs' entries.

Checked by port/tools/own_tex_check.c (own_check.sh): every kind, colour format and size loaded and released, then
6,000 random loads and releases of lists that share images and palette banks in tables and a texture memory that run
out, the palettes and a model file's chunks; the returns, both tables, the words and texture memory's bytes are the
same with either set of objects. 37 changes made on purpose to the own files were each caught by it but one that
changes nothing below 65,536 words. And by the whole game and 100,000 frames of attract, whose sums now take in each
strip's texels as decoded and the palettes.

### 12. The system's start, the heap, the clock (2026-11-30)

port/own/own_sys.c (130 lines) in place of the system library's sbinit.c, sb_teardown.c, sy_malloc.c, sy_rtc.c,
sy_sys.c, gd_ci.c and gd_fs.c (920 lines): sbInitSystem, sbExitSystem, syMalloc, syFree, syRtcGetDate,
syRtcDateToCount, buIsReady, gdFsReMount.

- The heap is Kernighan and Ritchie's (a ring of free blocks in address order, first fit from where the last search
  ended), with the arcade's 32-byte units and its cut from a free block's top end, so every block is at the arcade's
  address and memory the game reads before setting it has what it had. The ring's head stays at the arcade's place
  (8C11B170, below the heap). Interrupts are masked while the ring changes: lowering the mask is where the port
  delivers a waiting one (host/lib.c's set_imask), so the delivery points are the same too.
- The rest of the arcade's start (fibers, the Maple bus, callbacks, the GD-ROM's file system, the clock's chip) was
  already stand-ins that did nothing; none of it is called now. There is still no clock: the date is zeros, as it has
  been (the rankings' date stamps are 0). A real date from the host is a choice left open: it changes what a ranking
  entry stores.
- Checked by port/tools/own_heap_check.c (own_check.sh): 2,000,000 random syMalloc and syFree calls in a heap that
  runs out, every address and the heap's own bytes the same with either object; changes made on purpose to the own
  file were caught. And by the whole game and 100,000 frames of attract.

### 13. The sound library (2026-11-30)

port/own/own_snd.c (800 lines) in place of Sega's sound library, sd_*.c and sd2_*.c (47 files, 5,100 lines). The
sounds are still made by the disc's own driver (MANATEE.DRV, the AICA's ARM7 program, run on the port's emulated
chip): this is the SH-4's side of it, written to the driver's interface in sound memory.

- The driver's start (the image to sound memory, the ARM7 let go, the wait for its 'EXEC'), the banks (an MLT's
  layout into the driver's bank map and its segments to their rooms, a bank file to its room), the commands (16
  bytes each, queued, handed over 32 at a time at a vertical blank when the driver has taken the last lot), the
  ports' volume, pan and speed fades (a step a blank), the ports' states read back.
- The emulated ARM7 runs with the game's frames and a little more at every read of sound memory (the port's model of
  the G2 bus). So the reads are the arcade library's, in its order (a port's state is read field by field though the
  game looks only at its flags), and the samples the chip makes are the same, every one.
- Sound memory is filled with the word 'DMPD' before the driver goes in, as the arcade's library fills it (the
  driver's turn counter reads so until its first turn); found by comparing the two builds' sound memory.
- Not written, because the game has none (counted in own_snd_undone, 0 over the whole game): the PCM streams, the
  ports' pitch, the CPU's way of copying, a bank or segment sent in more than one piece. The arcade's finish asks the
  driver to stop and waits for its answer; here the queued commands go over, the ARM7 is held and sound memory
  filled (the game's end is not in any comparison: the runs end by frame count).

Checked by the sums: IKA_STRIPSUM now prints, with the strips' sum, a sum of every sample the chip has made
(host/snd_host.c), and own_full_check.sh compares both. IKA_SNDTRACE=1 prints each frame's count of sound memory
reads and a sum of the driver's first 64 KB, and IKA_SNDTRACE=<frame> with IKA_SNDDUMP=<file> writes sound memory at
that frame: how a difference is found. The whole game (150,000 frames) and 100,000 frames of attract give the same
pictures and the same samples as the decompiled build. Of nine changes made on purpose to the own file, six were
caught within 9,000 frames of the game (a wrong command number, a state field not read, the fill word, a fade's
step, a segment not rounded to 32 bytes, the master volume's shift); three were not in that length: the odd lot's
padding record (nothing plays from it), the commands that go over while a bank file is sent (they went a moment
later), a sound's priority shifted wrongly.

### 14. The board: switches, coins, credits, the backup memory (2026-11-30)

port/own/own_board.c in place of the NAOMI board library's eleven files (nla_*.c, nlb_*.c, nlc_*.c), and of three
pieces the host had written from Sega's code to hold them up, which the own build now leaves out (-DIKA_OWN):
host/bios.c's boot ROM credit service (a transcription of the ROM), host/jvs.c's I/O board answering JVS packets and
the library's thirteen acknowledge handlers, host/backup.c's backup routines (the library's, as the arcade's code does
them). With it no decompiled library file is in the own build: its 343 objects are the game's.

- The arcade's library talks JVS to an I/O board and hands the coins to a service in the boot ROM. The own board takes
  the host's switches and coin counters as they are (host/jvs.c samples the keyboard, the pads, the MiSTer's inputs
  once a frame) and writes each frame's report where the game looks: main.c's jvs_read reads the library's own tables
  (nlaJAMMAInput through nlaJAMMAAcknowledgeIndex, sized by nlaJAMMAInfo, nlaJAMMANodes), which stay at the arcade's
  places. A press reaches the game in the same frame as before (the scripted runs press by frame number).
- The credits by a NAOMI's rules, from its settings' record: the chutes common or one a player, a coin's worth by its
  slot, a bonus coin, coins a credit, a most, free play, what a start and a continue take; a coin a frame; a service
  switch held seven frames a credit, nine in a row at most between coins. The settings are the board's defaults (the
  menu that changes them is the boot ROM's). Left out: the ROM's other service mode, the old JAMMA coin meters, the
  board's running time (nothing shows it), the test mode's hold on the credits (nothing sets it).
- The backup memory keeps what the arcade's keeps, where it keeps it, so one backup.bin serves both builds: the
  credits' record in two banks with a check word each, and the game's own part (settings, rankings) in two copies
  with a head each. When neither bank is whole the credits start at nothing and the game's part is left alone (the
  arcade's library clears the whole memory).
- **Found on the way: the decompiled-library build loses the saves.** Its routine that writes a bank's check
  (FUN_8c0708ba) was never decompiled and is an empty stand-in, so after a coin the first bank is no longer whole; at
  the next start the library mends it the wrong way round, and at the start after that it finds neither bank whole and
  clears all 32 KB, the game's settings and rankings with them. Shown with a marked byte in the game's part: gone at
  the third start in build_pc, kept in build_pc_own. (The MiSTer ran with IKA_SAVE_MODE=off, which never writes the
  file.) To mend in the decompiled build: decompile FUN_8c0708ba and FUN_8c0709e8, or give the host stand-ins.

Checked three ways:
- port/tools/own_board_check.c (in own_check.sh): the check program is the game. Linked once with the decompiled
  library on the host's emulated I/O board and boot ROM service, once with the own board, it plays 30 rounds of 20,000
  frames of random switches, coins and service presses with the game's calls (the board's settings as a cabinet is
  used, with a coin every other frame so the counters pass 4,096, with the service switches going all the time; 27
  rounds with settings of their own) and 12 rounds of the game's part kept and got back (sizes that fit and that do
  not, a head or a copy spoiled, the second copy left old). Everything the game gets back and the backup memory's
  bytes are summed: the same in every round.
- 47 changes made on purpose to own_board.c: 42 caught. Four change nothing that can be seen (the common chute's
  second bonus count, a bonus left over at the most, which a start clears anyway, the counter's flag at the start,
  two coins in one read, which a board that counts once a frame never gives). The fifth, the bank's check over fewer
  bytes, the check cannot see (the decompiled build never writes that word): it is covered by the file itself, which
  an independent reading of the format (a few lines of Python) finds whole, and which the decompiled build takes: a
  credit paid in the own build started a game in the decompiled one.
- own_full_check.sh: the whole game (a coin, the five chapters, the ending, the ranking: 150,000 frames), 100,000
  frames of attract and the hidden menu give the same pictures and the same sound samples as the decompiled build.

### 15. The shapes: the last boss's head (2026-11-30)

A playthrough on the MiSTer: the last boss's head was missing in its final phase. The head is drawn by
njCnkEasyDrawShapeMotion (shape_pts.c's shape_draw, from fig8_draw): a model whose vertices move between key shapes
(the SDK's "compact shape"). Nine routines of Ninja under it had never been decompiled and were empty stand-ins in
both builds, so the model's vertices were never set and nothing of it was drawn.

- Decompiled first, as every reference is: match/src/nj_shape.c (njSetNextShapeNodeEx, njStartShapeEx,
  njSetCurShapeInfoPtr, njSetCurShapeInfoSlot, njCalcShapeVlist, njGetShapeGroupID, _njCnkPushPopShape,
  njSetShapeVlist, _njSetShapeVlistSub), each proved by running against the game's routine (same on 25 calls, every
  instruction reached; the mutation tool's 29 breaks all caught).
- Then the port's own, in own_motion.c beside the motions' walk: a shape motion's node for each object, a record for
  each vertex chunk of its model (keys of a frame and a shape; which of a shape's key vertex chunks is the chunk's),
  the chunk's vertices written between the two key shapes around the frame (positions, normals, colours, whichever the
  keys have), with the arcade's sum. A key group's two shapes and rate are found once a shape motion and kept in the
  game's shape buffer, as the arcade keeps them.
- Checked: the whole game gives the same strips and sound in both builds, now with 2.1 million more corners drawn
  (the head) than before. IKA_NODRAW=2 (host/video.c) rasterises only the frames IKA_SHOT names, so a picture from
  deep in a run costs a run that draws nothing: the boss's final phase at frames 94,400 to 99,000 of the scripted game.
- With it the whole scripted game meets no stand-in that should do something: the two it still meets are the Maple
  bus's set-up (nothing to set up) and 8C0B2248, which is an empty routine in the arcade too.

### The arcade build and the libraries

The decompiled library files stay in match/src; a build without IKA_OWN=1 still compiles them. A release can leave
them out, and an arcade build can still be made by whoever has Sega's library files: work/libmatch_mw2.tsv matches
about 300 KB of the arcade's image to objects of the SDK's own Ninja2, shinobi2, kamui2, sg_sd2 and Njutil libraries
(../sdk/x_kunoichi202/kunoichi202/lib/Mwerks), so the game's C can be linked with those, as CvS2's arcade build is.
Not done: the arcade link itself (goal 2), and whether the SDK's NAOMI board library (nla*) is the game's version.

### What is left

No decompiled library file is in the own build, and nothing transcribed from the boot ROM. What it still has that
is not the game's own code or the port's:
- tools/gen_host.py's stand-ins for the routines the image's own tables point at (the strip writers' tables, the
  motion's, the texture loader's states, the board's acknowledge handlers): names nothing calls;
- the game's image itself (main.bin), which has Sega's library code in it as bytes the port never runs: the game's
  data is read from it. A release ships no image; the player's own disc gives it.

Not built or timed on the MiSTer yet: everything after own_system.c (the textures, the system's start and heap, the
sound library, the board). port/build_mister_own compiles with all of it.

Texture memory could go too: the own library could hand the renderer decoded
texels when a texture is loaded, and the PowerVR's twiddled bytes and the words that find them would not be kept.

### How the two builds are compared

- IKA_STRIPSUM=1 (host/ta.c): every strip and quad given to the renderer is summed as it goes, by either way in (the
  PowerVR parameter stream's decoder, the own library's calls): its state, its corners' places, texture places and
  colours. The sum is printed every 250 frames. Two builds that print the same lines drew the same pictures in every
  frame. (An offset colour's alpha is left out: nothing draws with it, and the arcade's cut multi-light corners leave
  whatever was there.) The background plane's corners and colours and the fog's table, colour and density are summed
  with them, as are a strip's texels (the checksum of the texture as decoded) and, at every print, the palettes. IKA_STRIPDUMP=n prints frame n's strips, to find what differs.
- IKA_NODRAW=1: nothing is rasterised, so a run costs a tenth: the whole game in three minutes.
- port/tools/own_full_check.sh game | attract | menu: both builds, the whole game (a credit, the five chapters, the
  ending, the ranking: 150,000 frames), the attract loop (30,000), the hidden menu's practice (6,000), their sums
  compared. port/tools/own_game_check.sh <stage>: a stage as a game with the pictures drawn too, twelve compared
  pixel by pixel.
- Both run with IKA_DRAW_EXACT=0 IKA_DRAW_CULL=1: the decompiled files' fast routes, which the MiSTer runs.

