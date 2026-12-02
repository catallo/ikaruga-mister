#!/bin/sh
# own_check.sh: the port's own library against the decompiled one, routine by routine (OWNLIB_PLAN.md). Each check
# program is linked once with the decompiled objects (port/build_pc) and once with the port's own
# (port/build_pc_own), and the two outputs compared. Run from the repository's root after `make -C port pc` and
# `make -C port pc IKA_OWN=1`.
set -e
T=${TMPDIR:-/tmp}/own_check.$$
mkdir -p "$T"
D=port/build_pc/c
O=port/build_pc_own/own
CC="gcc -m32 -msse2 -mfpmath=sse -O1 -fno-pie -no-pie -w"
# the game's names at the game's places (the check maps memory there)
SYMS=$(grep -E '^(_IFNANS|_IFINFS|_NIFINFS|_IFZEROS|_NIFZEROS|_IFONES|_NIFONES|_HLFPAIS|_PAIS|_NPAIS|_QUOPAIS|_NHALFS|_NQUOTS|atans_c|atans_k|c_errno) ' port/build_pc/gen/host_defs.ld | sed 's/ = /=/; s/;//; s/^/-Wl,--defsym=/')
SYMS="$SYMS -Wl,--defsym=_nj_screen_=0x8C11EB08 -Wl,--defsym=nj_flags=0x8C11EB6C"
fail=0
one() {     # name, the decompiled objects, the port's own, the program's arguments
    $CC port/tools/$1.c $2 $SYMS -o "$T/a" -lm
    $CC port/tools/$1.c $3 $SYMS -o "$T/b" -lm
    "$T/a" $4 > "$T/a.txt"
    "$T/b" $4 > "$T/b.txt"
    if cmp -s "$T/a.txt" "$T/b.txt"; then echo "$1: the same ($(tail -1 "$T/a.txt"))"; else echo "$1: DIFFERENT"; diff "$T/a.txt" "$T/b.txt" | head -5; fail=1; fi
}
one own_matrix_check "$D/nj_matrix.o" "$O/own_matrix.o" ""
one own_math_check "$D/nj_matrix.o $D/nj_3d_vec.o $D/nj_3d_view.o $D/nj_3d_collide.o $D/nj_camera.o $D/nj_3d_atan.o $D/nj_3d_libm.o" \
    "$O/own_matrix.o $O/own_math.o" work/main.bin
# the decompiled objects' variables are the arcade's, at its places: every name the objects leave to the image
image_syms() {
    nm -u "$@" | awk 'NF == 2 { print $2 }' | sort -u > "$T/need"
    SYMS=$(awk 'NR == FNR { need[$1] = 1; next } ($1 in need) && $2 == "=" && $3 ~ /^0x/ { sub(/;/, "", $3); print "-Wl,--defsym=" $1 "=" $3 }' "$T/need" port/build_pc/gen/host_defs.ld)
    # (a routine the game or the host calls by its address' name: the decompiled objects' own name for it)
    ALIAS=$(awk 'NR == FNR { need[$1] = 1; next } ($1 in need) && $2 == "=" && $3 !~ /^0x/ { sub(/;/, "", $3); print "-Wl,--defsym=" $1 "=" $3 }' "$T/need" port/build_pc/gen/host_defs.ld)
}
TEXD="$D/nj_texman.o $D/nj_tex2.o $D/nj_texfmt.o $D/nj_texsize.o $D/nj_texload.o $D/nj_palette.o $D/nu_texture.o $D/nu_texreq.o $D/nu_texbuf.o $D/nu_texfile.o $D/nu_binary.o"
image_syms $TEXD
one own_tex_check "$TEXD" "$O/own_tex.o $O/own_texload.o $O/own_binary.o" work/main.bin
image_syms $D/sy_malloc.o
one own_heap_check "$D/sy_malloc.o" "$O/own_sys.o" work/main.bin
# the board: the decompiled library on the host's emulated I/O board and boot ROM service, the port's own on the host's
# switches; host/jvs.c is built for each (its devices are the check's)
NLD="$D/nla_credit.o $D/nla_flags.o $D/nla_jvs.o $D/nla_time.o $D/nlb_credit.o $D/nlb_vblank.o $D/nlc_jamma_ack.o $D/nlc_jamma_init.o $D/nlc_jamma_none.o $D/nlc_jamma_old.o $D/nlc_jamma_read.o"
H=port/build_pc/host
image_syms $NLD $H/bios.o $H/backup.o
# the library's routines under the names this check, as the game, calls them by
nm -u port/build_pc/gen/obj/main.o port/build_pc/gen/obj/game.o port/build_pc/gen/obj/attract.o | awk 'NF == 2 { print $2 }' | sort -u > "$T/need"
ALIAS="$ALIAS $(awk 'NR == FNR { need[$1] = 1; next } ($1 in need) && $2 == "=" && $3 ~ /^nla/ { sub(/;/, "", $3); print "-Wl,--defsym=" $1 "=" $3 }' "$T/need" port/build_pc/gen/host_defs.ld)"
# (the library's own variables at the arcade's places, as the game's build puts them: the host reads them there)
{ echo "SECTIONS {"; grep -E '/nl[abc]_[a-z_]*\.o\(' port/build_pc/gen/place.ld | sed 's|\*/obj/|*|'; echo "}"; echo "INSERT AFTER .bss;"; } > "$T/place.ld"
one own_board_check "$NLD $H/bios.o $H/backup.o port/host/jvs.c -DIKA_MISTER $ALIAS -Wl,-T,$T/place.ld -lpthread" \
    "$O/own_board.o port/host/jvs.c -DIKA_MISTER -DIKA_OWN" work/main.bin
[ -n "$KEEP" ] && echo "kept: $T" || rm -r "$T"
exit $fail
