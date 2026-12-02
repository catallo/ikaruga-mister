/* nj_cnk_simple.h: what the Simple chunk model's files share (match/src/nj_cnk_simple_*.c): the Simple vertex routines
   and the strip routines' prototypes. The Simple screen-vertex buffer's entries are 32 bytes (one store-queue block):
   word 0 zn (minus the view z), 1 and 2 screen x and y, 3 1/zn, 4 the colour word or the light's intensity, 5 the
   specular (intensity to the 17th power) or 0, 6 and 7 the view-space x and the view-space y (negated for a normal). */
#ifndef NJ_CNK_SIMPLE_H
#define NJ_CNK_SIMPLE_H

#include "nj_cnk.h"

#define CNK_PUT8(A, W0, W1, W2, W3, W4, W5, W6, W7) { \
    volatile Uint32 *q_ = SQ_PTR(A); \
    q_[0] = (W0); q_[1] = (W1); q_[2] = (W2); q_[3] = (W3); q_[4] = (W4); q_[5] = (W5); q_[6] = (W6); q_[7] = (W7); \
}

Sint32 njCnkSimpleVertexV(NJ_CNK_LIGHT_E *light);
Sint32 njCnkSimpleVertexV1(NJ_CNK_LIGHT_E *light);
Sint32 njCnkSimpleVertexVD8(NJ_CNK_LIGHT_E *light);
Sint32 njCnkSimpleVertexVN(NJ_CNK_LIGHT_E *light);
Sint32 njCnkSimpleVertexVN1(NJ_CNK_LIGHT_E *light);
Sint32 njCnkSimpleVertexVND8(NJ_CNK_LIGHT_E *light);
Sint32 njCnkSimpleVertexVNNF(NJ_CNK_LIGHT_E *light, Sint32 head);

/* the vertex list the Simple vertex routines read, through their light: the 16 bytes after the light's five words (the
   single light is at 8C11EFE0, so its list is at 8C11EFF4; the Easy light's list is at 8C11EFD0) */
#define SIMPLE_VLIST(L) ((NJ_CNK_VLIST *)((Uint8 *)(L) + 0x14))

extern NJ_CNK_LIGHT_E nj_cnk_simple_light;  /* 8C11EFE0: the Simple single light (nj_light.c) */

/* the vertex list walker and the polygon list of the Simple single-light model (nj_cnk_simple_list.c) */
void njCnkSimpleVlist(Sint16 *list, Float *vbuf);
void njCnkSimplePlist(Sint16 *p, Sint32 near, Float *vbuf);

Uint32 *njCnkSimplePolygon(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out);

/* the SDK's intensity vertex starts (njkm_.obj, not in the SDK headers): c is the colour (four floats), s the specular
   (the H forms take it too); each returns the first vertex block */
Uint32 *njStartVertexNonTexOpaqueIntens(Float *c);          /* 8C058300 */
Uint32 *njStartVertexNonTexTransIntens(Float *c);           /* 8C05834C */
Uint32 *njStartVertexTexOpaqueIntens(Float *c);             /* 8C058392 */
Uint32 *njStartVertexTexTransIntens(Float *c);              /* 8C058404 */
Uint32 *njStartVertexTexOpaqueIntensH(Float *c, Float *s);  /* 8C05844E */
Uint32 *njStartVertexTexTransIntensH(Float *c, Float *s);   /* 8C0584BC */

#endif
