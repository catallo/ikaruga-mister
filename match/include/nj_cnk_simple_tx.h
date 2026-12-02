/* nj_cnk_simple_tx.h: the Simple textured strip routines' prototypes (match/src/nj_cnk_simple_tex*.c) */
#ifndef NJ_CNK_SIMPLE_TX_H
#define NJ_CNK_SIMPLE_TX_H

#include "nj_cnk_simple.h"

Uint32 *njCnkSimpleTexture(Float ambient, Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleTextureD8(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleTextureD8Db(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleTextureDb(Float ambient, Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);


/* the clipped ones (nj_cnk_simple_texclip.c) */
Uint32 *njCnkSimpleTextureClip(Float ambient, Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleTextureD8Clip(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleTextureD8DbClip(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);
Uint32 *njCnkSimpleTextureDbClip(Float ambient, Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);

/* the near clips (nj_cnk_simple_texnear.c): a triangle with a vertex in front of the near plane and one behind it, with the
   triangle's u and v (scaled) each, as the blocks it makes at out; returns the next block */
Uint32 *njCnkSimpleTextureNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float ambient, Float sign,
                                   Float *a, Float *b, Float *c, Uint32 *out);
Uint32 *njCnkSimpleTextureDbNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float ambient, Float sign,
                                     Float *a, Float *b, Float *c, Uint32 *out);
Uint32 *njCnkSimpleTextureD8NearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float sign, Float *a,
                                     Float *b, Float *c, Uint32 *out);
Uint32 *njCnkSimpleTextureD8DbNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float *a, Float *b,
                                       Float *c, Uint32 *out);

#endif
