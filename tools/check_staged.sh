#!/bin/bash
# check_staged.sh : the whole check (tools/check.sh) on exactly what is staged in git, in a copy of its own
# (work/staged), so that files still being written, new or old, play no part. The grades and test results
# it writes (match/PROGRESS.md, status.tsv, tests.tsv) are copied back, for the commit. Big inputs (the disc, the
# snapshots, Ghidra's output, the Wine prefix) are linked, not copied.
set -u
cd "$(dirname "$0")/.."
R=$PWD
T=$R/work/staged
rm -rf "$T"
mkdir -p "$T/work" "$T/build"
git checkout-index -a -f --prefix="$T/"
ln -s "$R/.venv" "$T/.venv"
ln -s "$R/wine" "$T/wine"
ln -s "$R/rom" "$T/rom"
for d in "$R"/work/*; do
    case "$(basename "$d")" in match|mutants|staged) ;; *) ln -s "$d" "$T/work/$(basename "$d")" ;; esac
done
"$T/tools/check.sh" "$@"; s=$?
cp "$T/match/PROGRESS.md" "$T/match/status.tsv" "$T/match/tests.tsv" "$R/match/" 2>/dev/null
cp "$T/match_test/tests.tsv" "$R/match_test/" 2>/dev/null
exit $s
