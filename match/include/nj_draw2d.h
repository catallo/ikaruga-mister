/* nj_draw2d.h: Ninja's 2D draw state and vertex buffers, for match/src/nj_draw2d.c (the draw routines) and
   nj_state.c (the state they set, and the buffers' headers). Addresses are game RAM (8C...) or the store queues
   (E0...), as the code computes them: a store-queue block is written through SQ_PTR and sent with SQ_SEND. */
#ifndef NJ_DRAW2D_H
#define NJ_DRAW2D_H

#include "sdk.h"
#include "port_sq.h"

/* the globals (the game's own variables) */
extern Uint32 *nj_param;            /* 8C11ECC8: the PVR parameter block, 8 words: 0 the control word, 2 the blend and
                                       filter word, 3 the texture word, 6 the colour mode (njSetkmColorMode) */
extern Uint32 *nj_buf;              /* 8C11ECCC: the buffer record: word 0 the current buffer (a store-queue address),
                                       word 2 the other kind's buffer (for the translucent ones) */
extern Uint32 *nj_end;              /* 8C11EF38: the record's word that njEndVertex sets (nj_buf, or nj_buf + 2) */
extern Uint32 *nj_vtx_write;        /* 8C11EF34: the next vertex block to write (the Start routines set it to the first block) */
extern Uint32 nj_flags;             /* 8C11EB6C: the mode flags: bit 10 and bit 12 pick the colour mode's offset bits */
extern Float nj_back_w;             /* 8C11EB30: the background plane's width (vertex 1's x) */
extern Float nj_back_h;             /* 8C11EB34: the background plane's height (vertex 2's y) */

/* the state's routines (nj_state.c) */
void njSetkmColorMode(Uint32 mode);
Uint32 *njStartVertexNonTexOpaque(void);
Uint32 *njStartVertexNonTexTrans(void);
Uint32 *njStartVertexTexOpaque(void);
Uint32 *njStartVertexTexTrans(void);
void njEndVertex(Uint32 p);

#endif
