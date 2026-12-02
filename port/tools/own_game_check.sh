#!/bin/sh
# own_game_check.sh: the game with the decompiled library (port/build_pc) and with the port's own
# (port/build_pc_own), side by side (OWNLIB_PLAN.md): the same stage played as a game from a blank save by the same
# script (the shot held, nobody steering, a life given back when one is lost), no window and no sound, and twelve of
# its frames compared pixel by pixel; the library's counts at the end compared too, and a running sum of every strip
# either build gave the renderer (IKA_STRIPSUM, host/ta.c): the same sums are the same pictures in every frame.
#   port/tools/own_game_check.sh <stage 1-5> [NAME=value ...]     (IKA_DRAW_EXACT=0 IKA_DRAW_CULL=1: as the MiSTer draws)
# Run from the repository's root after `make -C port pc` and `make -C port pc IKA_OWN=1`.
stage=${1:-4}
shift
T=${TMPDIR:-/tmp}/own_game.$$
frames="700 1200 1700 2200 2700 3200 3700 4200 4700 5200 5700 6200"
P="300:start,720:coin,760:down"
f=780
k=1
while [ $k -lt $stage ]; do P="$P,$f:right"; f=$((f + 20)); k=$((k + 1)); done
P="$P,880:start"
for b in build_pc build_pc_own; do
    mkdir -p "$T/$b"
    env SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=disk SDL_DISKAUDIOFILE=/dev/null IKA_TIMEOUT=900 IKA_SAVE=0 "$@" \
        IKA_STRIPSUM=1 IKA_MENU=2 IKA_TEST_LIVES=1 IKA_AUTOFIRE=1000 IKA_PRESS="$P" IKA_SHOT=$(echo $frames | tr ' ' ,) \
        IKA_SHOTDIR="$T/$b" IKA_FRAMES=6300 IKA_FPS=0 timeout 900 port/$b/ikaruga > "$T/$b/log.txt" 2>&1 &
done
wait
same=$(python3 -I port/tools/shotdiff.py "$T/build_pc" "$T/build_pc_own" $frames | tee "$T/diff.txt" | grep -c ': 0 of ')
# the counts: the frames run, the Easy chunks drawn by kind, their corners walked and written (how many of them went
# through the PowerVR's parameter stream is the one thing meant to differ)
# and the sum of every strip given to the renderer, each 250 frames
counts() { grep -a "^ika: " "$1" | grep -a "frames run\|Easy textured\|strips to frame" | sed 's/, [0-9]* straight to the decoder//'; }
counts "$T/build_pc/log.txt" > "$T/a.txt"
counts "$T/build_pc_own/log.txt" > "$T/b.txt"
counts="the counts and every strip the same"
cmp -s "$T/a.txt" "$T/b.txt" || counts="the counts or the strips DIFFERENT"
echo "stage $stage $*: $same of 12 frames the same in every pixel; $counts ($(grep -ac 'frames run' "$T/build_pc_own/log.txt") finished)"
grep -v ': 0 of ' "$T/diff.txt" | head -12
[ "$counts" = "the counts and every strip the same" ] || { diff "$T/a.txt" "$T/b.txt" | cut -c1-300 | head -6; echo "(kept: $T)"; }
[ "$same" = 12 ] && [ "$counts" = "the counts and every strip the same" ] && rm -r "$T"
