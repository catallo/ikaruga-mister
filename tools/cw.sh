#!/bin/bash
# cw.sh SRC.c OUT.obj : compile one file with CodeWarrior for Dreamcast (mwshc 2.4, SDK2.00's command-line build)
# under Wine, with the options of match/cflags.txt and match/include. Prints the compiler's messages; the object
# is an SH ELF with one .text section per function. (NOTES.md, "what made it": this is not yet the game's exact
# build of the compiler.)
set -u
I="$(cd "$(dirname "$0")/.." && pwd)"          # this tree (or a copy of it: tools/check_staged.sh)
S=${IKA_SDK:-$HOME/Downloads/romhacks/sdk}     # IKA_SDK: the folder with the compiler and Sega's SDK
T=$S/x_dc-gcc-cw/CodeWarrior/SDK2.00/Tools/Command_Line_Tools
K=$S/x_kunoichi202/kunoichi202   # Sega's headers: the NAOMI's (include.kn), then the Dreamcast's
w() { echo "Z:$(realpath -m "$1" | tr / '\\')"; }
# IKA_PROG=test (tools/prog.py): the test program's own headers before the game's
INC=; [ "${IKA_PROG:-}" = test ] && INC="-I$(w $I/match_test/include)"
rm -f "$2"
WINEPATH="$(w $T)" WINEPREFIX=$I/wine/prefix WINEDEBUG=-all DISPLAY= WAYLAND_DISPLAY= \
    timeout 120 wine $T/mwshc.exe $(cat $I/match/cflags.txt) $INC -I"$(w $I/match/include)" -I- -I"$(w $K/include.kn)" -I"$(w $K/include)" -c m \
    -o "$(w "$2")" "$(w "$1")" 2>&1 | tr -d '\r' |
    grep -v -E "^$|Usage Warning|Option ignored|select output type|while parsing option '-c'"
[ -s "$2" ]
