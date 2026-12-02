# sh4_fpu_approx.h

Bit-exact models of the SH-4's (SH7091 / SH7750) FIPR, FTRV, FSCA and FSRRA instructions, verified against a real
Dreamcast with no mismatches (the header says on what). Unchanged from its source:

- Source: https://gist.github.com/skmp/4bd7b38149fc455978b5104201573236 (with the write-up at
  https://skmp.dev/blog/sh4-fpu/)
- Author: Stefanos Kornilios Mitsis Poiitidis
- Licence: MIT (the notice is at the top of the header and must stay with it)

Used by `tools/sh4.py` (through `tools/sh4fpu.c`) and by the native port, so that both compute these instructions
as the arcade's SH-4 does.
