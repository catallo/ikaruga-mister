#!/bin/bash
# fc_run.sh [SECONDS] : Ikaruga in Flycast, headless (no window: SDL's offscreen driver), with its GDB stub on
# port 3263, its own config and data in flycast/ (the BIOS is flycast/data/flycast/naomi.zip, the epr-215*
# files of rom/ikaruga.zip). Runs in the background for SECONDS (default 300); then tools/fcsample.py 3263 ...
# The binary is ../flycast_gdb/flycast, a Flycast built with -DENABLE_GDB_SERVER=ON.
cd "$(dirname "$0")/.."
D=$PWD/flycast
XDG_CONFIG_HOME=$D/config XDG_DATA_HOME=$D/data HOME=$D SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy \
    timeout ${1:-300} nice -n 19 ../flycast_gdb/flycast -config audio:backend=null \
    -config config:Debug.GDBEnabled=yes -config config:Debug.GDBPort=3263 "$PWD/roms/ikaruga.zip" > "$D/last-run.log" 2>&1 &
echo "flycast started (log: $D/last-run.log)"
