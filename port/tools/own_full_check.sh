#!/bin/sh
# own_full_check.sh: the whole game with the decompiled library (port/build_pc) and with the port's own
# (port/build_pc_own), side by side (OWNLIB_PLAN.md), nothing rasterised: each plays the same script and sums every
# strip and quad it gives the renderer (IKA_STRIPSUM, host/ta.c) and every sample of sound the chip makes
# (host/snd_host.c), printing the sums every 250 frames. The same lines from both are the same pictures in every frame
# and the same sound.
#   port/tools/own_full_check.sh game       a credit, the five chapters (the shot held, lives given back), the ending,
#                                           the ranking: 150,000 frames
#   port/tools/own_full_check.sh attract    no credit: the title, the demonstrations, the ranking: 30,000 frames
#   port/tools/own_full_check.sh menu       the title's hidden menu, practice of chapter 1 without a credit (a
#                                           demonstration's rules), 6,000 frames
# and NAME=value after it for the game's environment. Both draw as the MiSTer does (IKA_DRAW_EXACT=0 IKA_DRAW_CULL=1).
# Run from the repository's root after `make -C port pc` and `make -C port pc IKA_OWN=1`.
what=${1:-game}
shift
case $what in
game)    set -- IKA_PRESS=300:start,760:coin,800:start,900:start,1000:start,1100:start IKA_TEST_LIVES=1 IKA_AUTOFIRE=1300 IKA_FRAMES=150000 "$@" ;;
attract) set -- IKA_FRAMES=30000 "$@" ;;
menu)    set -- IKA_MENU=1 IKA_PRESS=300:start,760:down,880:start IKA_FRAMES=6000 "$@" ;;
*)       echo "own_full_check.sh game|attract|menu [NAME=value ...]"; exit 2 ;;
esac
T=${TMPDIR:-/tmp}/own_full.$$
mkdir -p "$T"
for b in build_pc build_pc_own; do
    env SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=disk SDL_DISKAUDIOFILE=/dev/null IKA_TIMEOUT=3500 IKA_SAVE=0 IKA_FPS=0 \
        IKA_DRAW_EXACT=0 IKA_DRAW_CULL=1 IKA_NODRAW=1 IKA_STRIPSUM=1 IKA_TRACE=1 "$@" timeout 3400 port/$b/ikaruga > "$T/$b.log" 2>&1 &
done
wait
lines() { grep -a "^ika: " "$1" | grep -a "frames run\|Easy textured\|strips to frame\|sound to frame\|: scene " | sed 's/, [0-9]* straight to the decoder//'; }
lines "$T/build_pc.log" > "$T/a.txt"
lines "$T/build_pc_own.log" > "$T/b.txt"
scenes=$(grep -a ": scene " "$T/b.txt" | sed 's/.*scene //' | awk '!seen[$0]++' | tr '\n' ' ')
if [ -s "$T/a.txt" ] && cmp -s "$T/a.txt" "$T/b.txt" && grep -aq "frames run" "$T/b.txt"; then
    echo "$what: every strip of $(grep -a 'frames run' "$T/b.txt" | sed 's/ika: //') the same ($(grep -ac 'strips to frame' "$T/b.txt") sums; scenes $scenes)"
    grep -a "own library" "$T/build_pc_own.log" | sed 's/^ika: /  /'
    rm -r "$T"
else
    echo "$what: DIFFERENT, first at:"
    diff "$T/a.txt" "$T/b.txt" | head -4 | cut -c1-200
    echo "(kept: $T; IKA_STRIPDUMP=<frame> prints a frame's strips)"
    exit 1
fi
