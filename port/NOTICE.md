# Notices for the port

## No game data

The port holds source code only. The game's program, graphics and sound come from the user's own copy, read at the
first start: the arcade's GD-ROM (`gdl-0010.chd`) and the DIMM board's PIC from MAME's set `ikaruga`.

## From the Capcom vs. SNK 2 port

The port began from [gibletto's cvs2-naomi-dc](https://github.com/gibletto/cvs2-naomi-dc) (GNU AGPL 3.0), its
`ports/port`: the renderer (`render/`), the AICA and its ARM7 (`snd/`), the MiSTer front end (`mister/`), the
launcher, the setup and package scripts (`tools/mister/`), and the reading of the GD-ROM (`host/unpack.c`,
`host/unpack_zip.c`, from its `naomi_gd.c` and `naomi_zip.c`). Where the DIMM board's DES key lies in the PIC is as
MAME's `naomigd.cpp` reads it (BSD-3-Clause).

## Libraries

The PC build links [SDL](https://libsdl.org) (zlib license).

`ext/libchdr` is [libchdr](https://github.com/rtissera/libchdr) (BSD-3-Clause), for reading the arcade's GD-ROM in a
CHD, with the decoders it carries: the LZMA SDK's (public domain), miniz (Unlicense), zstd's (BSD-3-Clause, or
GPLv2) and dr_flac (public domain, or MIT-0). Their licenses are in their files there.

`../third_party/sh4_fpu` is Stefanos Kornilios Mitsis Poiitidis's bit-exact models of the SH-4's FIPR, FTRV, FSCA and
FSRRA (MIT; its notice is in the header), which the port computes those instructions with.

The MiSTer package's `MiSTer_IKARUGA` is built from [Main_MiSTer](https://github.com/MiSTer-devel/Main_MiSTer)
(GPL 3) with the wrapper of `tools/mister/agpl` (GNU AGPL 3.0), and carries its licence and source (`MISTER.md`).

## Pinedra GPU

The MiSTer version draws with the Pinedra GPU core and its driver, which are their author's and are not part of
this project or its packages: the player installs Pinedra GPU himself.

## Trademarks

Ikaruga is a trademark of Treasure; Sega, NAOMI and Dreamcast are trademarks of Sega. This project is not
affiliated with or endorsed by Treasure or Sega.
