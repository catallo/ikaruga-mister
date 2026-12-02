/* own_out.h: where the port's own library (port/own, OWNLIB_PLAN.md) puts what it draws: the renderer's strips (rd.h:
   screen x and y, 1/w, u and v, two ARGB colours a corner, and a state), with no PowerVR parameter written between.
   The state still comes from the four words a PowerVR polygon carries (the control word, ISP, TSP and texture word),
   which the library's set-up routines keep: host/ta.c makes it of them as it does for the parameter stream. */
#ifndef OWN_OUT_H
#define OWN_OUT_H
#include <stdint.h>
#include "../render/rd.h"
#include "pack4.h"

const RD_STATE *ika_ta_own_state(uint32_t pcw, uint32_t isp, uint32_t tsp, uint32_t tcw);
/* tested: every triangle of it is to be drawn (its maker left out the ones facing away and the smallest) */
void ika_ta_own_strip(const RD_STATE *s, const RD_VTX *v, int n, int tested);
void ika_ta_own_quad(const RD_STATE *s, const RD_VTX *q);     /* four corners in order around it */

/* the texture memory (host/kamui.c, host/ta.c): size bytes of it taken (where they are, or 0xFFFFFFFF when there is no
   room) and given back, bytes put into it; and the form of the palette's entries (0 ARGB1555, 1 RGB565, 2 ARGB4444,
   3 ARGB8888) */
uint32_t ika_tex_take(uint32_t size);
void ika_tex_give(uint32_t at);
void ika_vram_write(uint32_t at, const void *src, uint32_t n);
void kmySetPaletteMode(uint32_t mode);

#endif
