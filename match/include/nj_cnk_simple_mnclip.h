/* nj_cnk_simple_mnclip.h: the Simple multi-light chunk model's near clips (match/src/nj_cnk_simple_mnclip.c), the
   triangles with a vertex behind the near plane cut at it; the polygon and textured strips (nj_cnk_simple_mpoly.c,
   nj_cnk_simple_mtex.c) call them. Each returns the next store-queue block. */
#ifndef NJ_CNK_SIMPLE_MNCLIP_H
#define NJ_CNK_SIMPLE_MNCLIP_H

#include "sdk.h"

/* 8C045518: the plain form, the colour from m0 to m3 and o0 to o2 */
Uint32 *njCnkSimpleMultiPolygonNearClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Float *a, Float *b,
                                        Float *c, Uint32 *out);

/* 8C048864: the textured form (u and v of the three vertices, the colour words m0 and o0 to o2; o1 and o2 are stack words) */
Uint32 *njCnkSimpleMultiTextureNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float m0, Float o0,
                                        Float o1, Float o2, Float *a, Float *b, Float *c, Uint32 *out);

/* 8C0474A8: the Diff textured form (the colour words times m1 to m3 plus o0 to o2) */
Uint32 *njCnkSimpleMultiTextureDiffNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float m0, Float m1,
                                            Float m2, Float m3, Float o0, Float o1, Float o2, Float *a, Float *b, Float *c,
                                            Uint32 *out);

/* 8C046F24: the environment form of the Diff near clip (the uv from the normals) */
Uint32 *njCnkSimpleMultiTextureDiffEnvNearClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Float *a,
                                               Float *b, Float *c, Uint32 *out);

/* 8C048368: the environment form (the uv from the normals and the scroll) */
Uint32 *njCnkSimpleMultiTextureEnvNearClip(Float m0, Float o0, Float o1, Float o2, Float *a, Float *b, Float *c, Uint32 *out);

#endif
