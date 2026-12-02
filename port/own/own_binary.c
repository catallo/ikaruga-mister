/* own_binary.c: the port's own reader of the model files' chunks (OWNLIB_PLAN.md), in place of the utility library's
   nu_binary.c. A file is chunks of a four-letter tag, a size and that many bytes; a chunk of models, motions or a
   texture list has pointers in it, kept as offsets from its start, and is followed by a POF0 chunk that says where
   they are. */
#include "sdk.h"

/* a file's 32-bit number, and a tag's four letters with the first in the top byte, as the game's own four-letter
   constants are */
static Uint32 word_at(const Sint8 *p)
{
    const Uint8 *b = (const Uint8 *)p;

    return b[0] | b[1] << 8 | b[2] << 16 | (Uint32)b[3] << 24;
}

static Uint32 tag_at(const Sint8 *p)
{
    const Uint8 *b = (const Uint8 *)p;

    return (Uint32)b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3];
}

/* the chunk at *fpos of the file in memory: its bytes in a block of their own (syMalloc), the pointers in it made
   addresses; its tag to *ptype; *fpos moves past it and its POF0 chunk. 0 at the file's end (a tag that is none of a
   chunk's: *ptype is '****') or without memory.

   The four bytes after a chunk are always taken as its POF0 chunk's tag, as the arcade's library took them: the game's
   files have one after every chunk.

   A POF0 chunk is steps from one pointer to the next, in words: a byte of 01 and six bits, two bytes of 10 and
   fourteen bits, four bytes of 11 and thirty bits; a byte of 00 is padding. A pointer that is 0 stays 0. */
void *nuReadBinary(Sint8 *wbuff, Uint32 *fpos, Uint32 *ptype)
{
    static const Uint32 chunks[] = { 'NJIN', 'NJCM', 'NJBM', 'NJTL', 'NJLI', 'NJCA', 'NMDM', 'NLIM', 'NCAM', 'NSSM' };
    const Sint8 *p = wbuff + *fpos;
    const Uint8 *q;
    Uint32 tag = tag_at(p), size = word_at(p + 4), left, at = 0, i;
    Sint8 *block;

    *fpos += 8;
    for (i = 0; i < sizeof chunks / sizeof chunks[0] && chunks[i] != tag; i++) ;
    if (i == sizeof chunks / sizeof chunks[0]) {
        *ptype = '****';
        return 0;
    }
    *ptype = tag;
    block = syMalloc(size);
    if (block == 0) return 0;
    for (i = 0; i < size; i++) block[i] = p[8 + i];
    p += 8 + size;
    *fpos += size + 4;
    if (tag_at(p) != 'POF0') return block;
    left = word_at(p + 4);
    q = (const Uint8 *)p + 8;
    *fpos += 4 + left;
    while (left != 0) {
        Uint32 b = *q++, step;

        left--;
        if (b < 0x40) continue;
        step = b & 0x3F;
        if (b >= 0x80) step = step << 8 | *q++, left--;
        if (b >= 0xC0) step = step << 16 | q[0] << 8 | q[1], q += 2, left -= 2;
        at += step * 4;
        if (*(Uint32 *)(block + at) != 0) *(Uint32 *)(block + at) += (Uint32)block;
    }
    return block;
}
