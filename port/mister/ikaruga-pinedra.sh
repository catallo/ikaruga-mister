#!/bin/sh
# /media/fat/games/ikaruga/ikaruga-pinedra [args]: the native Ikaruga on the Pinedra GPU, as the Ikaruga wrapper starts
# it on the core loaded as "Ikaruga Pinedra". IKA_* settings from env.txt beside it, NAME=value a line.
# Modelled on CvS2's cvs2-pinedra.sh (ports/port/mister there).
cd "$(dirname "$0")" || exit 1
mkdir -p logs saves
# Pinedra Collection's "no start animation", as its own games take it
grep -qx 'splash=0' /media/fat/pinedra/settings/all.cfg 2>/dev/null && export PND_SPLASH=0
# no multisampling, as the board drew
export PND_MSAA=0
# the driver one frame ahead, not its default: a frame shown a vblank or two sooner
export PND_FRAMES_AHEAD=1
# the sound thread (SDLAudio) on CPU1, off the game thread's CPU0
export PND_AUDIO_CORE=1
# the ARM at 1000 MHz while the game runs (Pinedra's driver sets it and puts it back); PND_CPU_MHZ=800 in env.txt if the
# board doesn't take it
export PND_CPU_MHZ=1000
# Pinedra Collection's "Enable 240p mode": drawn in 240 lines, which a 15 kHz CRT shows without interlace
grep -qx 'crt_240p=1' /media/fat/pinedra/settings/all.cfg 2>/dev/null && export PND_240P=1
if [ -f env.txt ]; then
    set -a
    . ./env.txt
    set +a
fi
[ "$PND_240P" = 1 ] || unset PND_240P

# the textures' smaller copies: Pinedra's driver makes them for the textures the game has none of (PND_MIPMAPS), and the
# core reads far less texture memory for what is drawn small: the stages that ran late (2 and 4) no longer wait for it.
# The OSD's "Mipmaps" option says on or off (the wrapper gives PND_MIPMAPS; a line in env.txt says otherwise); on without
# either. Which copy the 3D takes in a picture of fewer lines is the OSD's "3D textures" (sharp or soft), which the game
# reads as it starts; look.txt here ("soft") is what an older wrapper, without the options, left
export PND_MIPMAPS="${PND_MIPMAPS:-1}"
[ "$(cat look.txt 2> /dev/null)" = soft ] && [ -z "$IKA_GL1_ADD" ] && export IKA_GL1_ADD="lod=0"

# the game's data: the program image (main.bin) and the disc's files (romfs/), in games/ikaruga/data. The game makes
# them itself at its first start (a minute, shown on the OSD) from the arcade's GD-ROM as MAME's set has it, in
# games/ikaruga/roms/ikaruga: gdl-0010.chd and ikaruga.zip (or its PIC alone, 317-5081-jpn.pic). Both are looked for
# on a USB drive or a network share before the SD card, as MiSTer's cores look for their games; the data is made
# beside the GD-ROM it comes from. IKA_DATA, IKA_ROM_DIR in env.txt name other folders.
has() { timeout 10 ls "$1" 2> /dev/null | grep -iqE "$2"; }
for m in /media/usb0 /media/usb1 /media/usb2 /media/usb3 /media/usb4 /media/usb5 /media/network /media/fat/cifs /media/fat; do
    d=$m/games/ikaruga
    if [ -z "$IKA_DATA" ] && has "$d/data" '^main\.bin$'; then
        export IKA_DATA="$d/data"
    fi
    if [ -z "$IKA_ROM_DIR" ] && has "$d/roms/ikaruga" '^gdl-0010\.chd$'; then
        export IKA_ROM_DIR="$d/roms/ikaruga"
    fi
done
if [ -z "$IKA_DATA" ]; then
    if [ -z "$IKA_ROM_DIR" ]; then
        echo "no game data and no GD-ROM: put gdl-0010.chd and ikaruga.zip in games/ikaruga/roms/ikaruga" > logs/last-run.log
        exit 12
    fi
    # the first start: the game unpacks the GD-ROM into data/ beside roms/ (host/unpack.c), and goes on
    export IKA_DATA="${IKA_ROM_DIR%/roms/ikaruga}/data"
    mkdir -p "$IKA_DATA" 2> /dev/null
fi
export IKA_MAIN_BIN="$IKA_DATA/main.bin"
export IKA_DISC="$IKA_DATA/romfs"
# the backup SRAM (backup.bin) on the SD card, whichever card the data is on
export IKA_SAVE_DIR="$PWD/saves"
# when backup.bin (scores, settings, book-keeping) is written: scene = when the scene changes (the title, a stage, the
# ranking) and at the game's end, on a thread of its own: the default. A score is on the card once the game has left
# the ranking; while a stage plays nothing is compared or written. exit = only as the game ends; osd = when the OSD is
# opened, as an FPGA core writes its NVRAM; auto = whenever it changes, at most every 2 s (the game's clocks change it
# that often: the card is written all through play); off = never (read at the start, left as it is)
export IKA_SAVE_MODE="${IKA_SAVE_MODE:-scene}"
# the game runs until quit (Start and Coin held two seconds, or the menu's restart): no frame limit, no alarm
export IKA_FRAMES=0
export IKA_TIMEOUT=0
# the frame-time log (perf_<time>.log: the late frames, with the scene and the time in step, render and sound)
export IKA_SHOTDIR="$PWD/logs"
# env.txt here: settings for the game and the driver, a NAME=value a line (IKA_*, PND_*), as gibletto's ports have
[ -f env.txt ] && { set -a; . ./env.txt; set +a; }
# the size of the picture the core draws is the OSD's "Resolution" (the game reads it as it starts; without it 640x240,
# Pinedra's 240p: a 15 kHz screen shows it without interlace, at half the lines. The fewer pixels the core fills, the
# better stages 2, 4 and 5 keep their speed). res.txt here is what an older wrapper, without the options, left: IKA_RES
[ -f res.txt ] && [ -z "$IKA_RES" ] && export IKA_RES="$(cat res.txt)"
# a file named gl1.txt here: its words are the renderer's options (IKA_GL1, rd_gl1_options: less pool clut atlas order ...)
[ -f gl1.txt ] && export IKA_GL1="$(cat gl1.txt)"
# a file named armjit.txt here: its number is IKA_ARMJIT2, the sound CPU's translator's mode (15: all of it; a test)
[ -f armjit.txt ] && export IKA_ARMJIT2="$(cat armjit.txt)"
# a file named fpuplain.on here: IKA_FPU_PLAIN=1, the FPU as plain float maths (a measurement, not the SH-4's bits)
[ -f fpuplain.on ] && export IKA_FPU_PLAIN=1
# a file named prof.on here: the sampling profiler (logs/prof.txt, written at exit or on a kill -USR1)
# (the file holding 1: the wall-clock sampler of the game thread, IKA_PROF_WALL; empty: CPU time, every thread)
[ -f prof.on ] && export IKA_PROF="$PWD/logs/prof.txt" IKA_PROF_WALL="$(cat prof.on)"
# without prof.on: the sampler can be started in a running game (kill -USR2 the game: start, or start over; kill -USR1:
# the samples to logs/prof.txt)
[ -f prof.on ] || export IKA_PROF_LATE="$PWD/logs/prof.txt"
# --test (the wrapper's, after the Test switch ended the game): the test program, the GAME TEST MENU, on test.bin
export IKA_TEST_BIN="$IKA_DATA/test.bin"
if [ "$1" = --test ]; then
    if [ ! -f "$IKA_TEST_BIN" ] || [ ! -x bin/ikaruga-test ]; then
        echo "no test program: $IKA_TEST_BIN (made from the GD-ROM at a start of the game) or bin/ikaruga-test is missing" > logs/last-test.log
        exit 0
    fi
    export IKA_MAIN_BIN="$IKA_TEST_BIN"
    exec bin/ikaruga-test > logs/last-test.log 2>&1
fi
exec bin/ikaruga-pinedra "$@" > logs/last-run.log 2>&1
