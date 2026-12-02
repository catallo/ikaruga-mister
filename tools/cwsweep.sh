#!/bin/bash
# cwsweep.sh DLL PANEL : compile a small test with each byte of one settings panel changed (to 0, 1, 2, 4, 0xff),
# through mwccwrap (wine/prefix/drive_c/cwrun), and print each change that alters the code for `t->flags = 0x80`.
# The base settings are cwrun/prefs_release (Sega's template, release target).
set -u
I="$(cd "$(dirname "$0")/.." && pwd)"
R=$I/wine/prefix/drive_c/cwrun
DLL=$1; PANEL=$2
W=$R/sweep; rm -rf "$W"; mkdir -p "$W"
cp "$R/prefix_dc.h" "$W/"
cat > "$W/t.c" <<'EOF'
typedef struct Task { unsigned char flags; unsigned char dead; } Task;
void f(Task *t) { t->flags = 0x80; t->dead = 0; }
int g(int x) { return x | 0xC0; }
EOF
base=$(cd "$I" && .venv/bin/python -I - "$R/prefs_release/$PANEL.bin" <<'EOF'
import sys; print(open(sys.argv[1],'rb').read().hex())
EOF
)
run() {  # $1 = prefs dir; prints the code words of f and g
    (cd "$W" && WINEPREFIX=$I/wine/prefix WINEDEBUG=-all DISPLAY= WAYLAND_DISPLAY= \
        timeout 60 wine "$R/mwccwrap.exe" -dll "Z:$(echo $R/$DLL | tr / '\\')" -prefsdir "$1" -o t.o t.c > /dev/null 2>&1)
    [ -f "$W/t.o" ] || { echo "(no object)"; return; }
    (cd "$I" && .venv/bin/python -I tools/objdis.py "$W/t.o" | grep -v "^==" | awk '{printf "%s ", $2}')
    rm -f "$W/t.o"
}
ref=$(run "Z:$(echo $R/prefs_release | tr / '\\')")
echo "base ($PANEL = $base): $ref"
n=$(( ${#base} / 2 ))
for ((i = 0; i < n; i++)); do
    for v in 00 01 02 04 ff; do
        [ "${base:$((i*2)):2}" = "$v" ] && continue
        rm -rf "$W/p"; cp -r "$R/prefs_release" "$W/p"
        new="${base:0:$((i*2))}$v${base:$((i*2+2))}"
        echo -n "$new" | xxd -r -p > "$W/p/$PANEL.bin"
        out=$(run "Z:$(echo $W/p | tr / '\\')")
        [ "$out" != "$ref" ] && echo "byte $i = $v: $out"
    done
done
echo "sweep of $PANEL done"
