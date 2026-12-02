#!/bin/bash
# ikaruga: NAOMI GD-ROM (set ikaruga)
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy   # headless: no MAME window
# run.sh SET [mame args]; env RP=rompath NV=nvdir DBG=1 for debugger
s=$1; shift; rp=${RP:-roms}; nv=${NV:-nv/$s}
mkdir -p $nv snap/$s
exec nice -n 19 mame $s -rompath $rp -nvram_directory $nv -cfg_directory $nv -snapshot_directory ${SNAPDIR:-snap/$s} -diff_directory $nv -video none -sound none -nothrottle -skip_gameinfo -nowindow ${DBG:+-debug -debugger none} "$@"
