/* nu_binary.c: Njutil's binary files (the SDK's nuBinary.c, 8C06FE5C-8C06FF...): a file read whole into memory, and
   its parts read one at a time, with the words the POF0 table lists fixed up to where the block is */
#include "sdk.h"
#include "nu_binary.h"

/* 8C06FE5C: reads the file fname whole into a new block (syMalloc: its sectors, plus 8 bytes). 0 if the file is not
   found, is not one sector size, or there is no memory */
Sint8 *nuOpenBinary(const char *fname)
{
    GDFS hn;
    Sint32 nsct;
    Sint8 *buf;

    hn = gdFsOpen(fname, 0);
    if (hn == 0) return 0;
    if (gdFsGetFileSctSize(hn, &nsct) == 1) {
        buf = syMalloc(nsct * 0x800 + 8);
        if (buf != 0) {
            if (gdFsRead(hn, nsct, buf) == 0) {
                gdFsClose(hn);
                return buf;
            }
            syFree(buf);
        }
    }
    gdFsClose(hn);
    return 0;
}

/* 8C06FEC0: frees a block nuOpenBinary gave */
void nuCloseBinary(Sint8 *wbuff)
{
    syFree(wbuff);
}

/* 8C06FEC6: reverses the bytes of a 32-bit value (the file's big-endian words to this machine's order) */
Uint32 nuSwapCNK(Uint32 cnk)
{
    return cnk << 24 | (cnk & 0xFF00) << 8 | (cnk & 0xFF0000) >> 8 | cnk >> 24;
}

/* 8C06FEEC: reads the part of a binary file in memory at wbuff + *fpos. Its tag (four letters, stored in *ptype;
   a tag not known gives 0x2A2A2A2A and NULL), its size, and its data, copied to a new block (NULL if no memory).
   If a POF0 table follows, each word it lists that is not 0 gets the block's address added to it. *fpos moves past
   what was read. */
void *nuReadBinary(Sint8 *wbuff, Uint32 *fpos, Uint32 *ptype)
{
    Sint8 *p, *q, *block;
    Uint32 tag, size, pof;
    Uint8 b;
    Sint32 at, v;

    p = wbuff + *fpos;
    syMemCopy(&tag, p, 4);
    syMemCopy(&size, p + 4, 4);
    *fpos += 8;
    tag = nuSwapCNK(tag);
    switch (tag) {
    case 0x4E4A494E: case 0x4E4A434D: case 0x4E4A424D: case 0x4E4A544C: case 0x4E4A4C49:
    case 0x4E4A4341: case 0x4E4D444D: case 0x4E4C494D: case 0x4E43414D: case 0x4E53534D:
        *ptype = tag;
        break;
    default:
        *ptype = 0x2A2A2A2A;
        return 0;
    }

    block = syMalloc(size);
    if (block == 0) return 0;
    syMemCopy(block, p + 8, size);
    q = p + 8 + size;
    *fpos += size;

    syMemCopy(&tag, q, 4);
    *fpos += 4;
    tag = nuSwapCNK(tag);
    if (tag != 0x504F4630) return block;        /* not POF0: nothing to fix up */

    syMemCopy(&pof, q + 4, 4);
    *fpos += 4;
    q += 8;
    at = 0;
    while (pof != 0) {
        b = *(Uint8 *)q;
        q++;
        *fpos += 1;
        pof--;
        if ((b & 0xC0) == 0) continue;          /* padding */
        if ((b & 0xC0) == 0x40) {
            v = b & 0x3F;
        } else if ((b & 0xC0) == 0x80) {
            v = (b & 0x3F) << 8 | *(Uint8 *)q;
            q++;
            *fpos += 1;
            pof--;
        } else {
            v = (b & 0x3F) << 24 | *(Uint8 *)q << 16 | *(Uint8 *)(q + 1) << 8 | *(Uint8 *)(q + 2);
            q += 3;
            *fpos += 3;
            pof -= 3;
        }
        at += v * 4;
        if (*(Uint32 *)(block + at) != 0)
            *(Uint32 *)(block + at) += (Uint32)block;
    }
    return block;
}
