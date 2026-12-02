#!/bin/bash
# check.sh [--accept] : the whole accuracy check, in one go. Run it after every change to match/.
#   1. tools/difftest.py --selftest: the SH-4 interpreter against routines whose results are known
#   2. tools/difftest.py: every routine with a test in match/tests/, the game's against ours, run on the same
#      inputs; they must do the same (match/tests.tsv)
#   3. tools/matchcheck.py: compile match/src with CodeWarrior, grade each routine against the game's bytes
#      (match, near, diff), write match/PROGRESS.md, compare with the baseline (match/status.tsv; --accept takes
#      a lower grade), and lay the matched routines into build/main.bin, which must be the game's program
#   4. tools/ikpack.py: build/IKARUGA.BIN, the disc's encrypted game file, which must be the disc's own
#   5. tools/sigaudit.py: every test's signatures note all the float arguments the game's callees read
#   6. tools/namecheck.py: no name is given to two addresses in the names files
#   8. tools/difftest.py with IKA_PROG=test: the test program's routines (match_test/) against the disc's, run
#   7. tools/argorder.py: every declaration of a routine has its float arguments where the definition has them (on the
#      SH-4 the floats travel apart, so a different order runs the same there; natively it does not)
# Exit 0 only if every source compiles, nothing got worse, no run differs, both files are identical to the originals and no
# signature is short.
#
# check.sh NAME.c : one source alone (its tests, then its grades); writes nothing but its object. For working on
# a file while others are being worked on.
cd "$(dirname "$0")/.."
mkdir -p work/match
if [ -n "$1" ] && [ "$1" != --accept ]; then
    .venv/bin/python -I tools/difftest.py --file "$1"; t=$?
    .venv/bin/python -I tools/matchcheck.py --file "$1"
    .venv/bin/python -I tools/sigaudit.py | grep -v '^0 signature'
    .venv/bin/python -I tools/namecheck.py | grep -v '^0 name'
    .venv/bin/python -I tools/argorder.py | grep -v '^0 declarations'
    exit $t
fi
.venv/bin/python -I tools/difftest.py --selftest | tail -1; s=${PIPESTATUS[0]}
.venv/bin/python -I tools/difftest.py > work/match/difftest.log; t=$?
grep -v "same on" work/match/difftest.log
echo "run against the game: $(grep -c 'same on' work/match/difftest.log) routines the same, $(grep -c -v 'same on' work/match/difftest.log) not"
.venv/bin/python -I tools/matchcheck.py "$@" | tee work/match/matchcheck.log; a=${PIPESTATUS[0]}
# a source that does not compile (error N in the summary) fails the check, even for routines new to the baseline
grep -qE ', error [1-9][0-9]* of ' work/match/matchcheck.log && { echo "check: a source does not compile (matchcheck: error)"; a=1; }
.venv/bin/python -I tools/ikpack.py; b=$?
.venv/bin/python -I tools/sigaudit.py; g=$?
.venv/bin/python -I tools/namecheck.py | tail -1; n=${PIPESTATUS[0]}
.venv/bin/python -I tools/argorder.py | tail -1; o=${PIPESTATUS[0]}
# the disc's other program, the test program (tools/prog.py; match_test/): its routines against ours, run
IKA_PROG=test .venv/bin/python -I tools/difftest.py > work/match/difftest_test.log; tt=$?
grep -v "same on" work/match/difftest_test.log
echo "the test program, run against the disc's: $(grep -c 'same on' work/match/difftest_test.log) routines the same, $(grep -c -v 'same on' work/match/difftest_test.log) not"
[ $s = 0 ] && [ $t = 0 ] && [ $a = 0 ] && [ $b = 0 ] && [ $g = 0 ] && [ $n = 0 ] && [ $o = 0 ] && [ $tt = 0 ] && echo "check: OK" || { echo "check: FAILED"; exit 1; }
