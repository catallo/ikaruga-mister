/* own_state.c: the draw state the game sets by hand, the port's own (OWNLIB_PLAN.md), in place of
   match/src/nj_state.c: the texture filter, the blend of what is drawn with what is there, and the picture's back
   colour.

   The state is kept as the PowerVR keeps it, four words a polygon carries (the control word, ISP, TSP and texture
   word: nj_param, which the start-up and the texture routines still share): host/ta.c makes the renderer's state of
   them. The TSP word has the filter in bits 13-14 and the blend's two factors in bits 29-31 (what is drawn) and
   26-28 (what is there). */
#include "sdk.h"
#include <string.h>
#include "nj_draw2d.h"

extern NJS_SCREEN _nj_screen_;
int kmSetBackGroundRenderState(Uint32 *rs);
int kmSetBackGroundPlane(Uint32 **v, int type, int size);

void njTextureFilterMode(Int mode)
{
    nj_param[2] = (nj_param[2] & 0xFFFF9FFF) | (Uint32)mode;
}

/* the PowerVR's code for each of the library's blend factors from NJD_COLOR_BLENDING_DESTALPHA (2) on: the
   destination's alpha, the other colour, their inverses, the source's alpha and its inverse, one, zero. The two
   before them are not factors but pairs: 0 sets both (the inverse of the source's alpha, and the source's alpha);
   1 was never a code, and the arcade shifts 0xFF in for it, as here */
static const Uint32 factor[12] = { 0xFF, 0xFF, 6, 2, 7, 3, 5, 3, 4, 2, 1, 0 };

void njColorBlendingMode(Int target, Int mode)
{
    if (mode == NJD_COLOR_BLENDING_BOTHINVALPHA)
        nj_param[2] = (nj_param[2] & 0x03FFFFFF) | 0xB0000000;
    else if (target == NJD_SOURCE_COLOR)
        nj_param[2] = (nj_param[2] & 0x1FFFFFFF) | factor[mode] << 29;
    else
        nj_param[2] = (nj_param[2] & 0xE3FFFFFF) | factor[mode] << 26;
}

/* what the picture starts as: a plane behind everything, a colour at its top left, top right and bottom left
   corners */
void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    Uint32 corner[3][8], *plane[3], state[36];
    const Float far = 1e-5f;
    Sint32 i;

    memset(corner, 0, sizeof corner);
    memset(state, 0, sizeof state);
    for (i = 0; i < 3; i++) {
        corner[i][0] = i == 2 ? 0xF0000000 : 0xE0000000;        /* (a PowerVR vertex: the last one ends it) */
        memcpy(&corner[i][3], &far, 4);
        plane[i] = corner[i];
    }
    memcpy(&corner[1][1], &_nj_screen_.w, 4);
    memcpy(&corner[2][2], &_nj_screen_.h, 4);
    corner[0][6] = col1, corner[1][6] = col2, corner[2][6] = col3;
    kmSetBackGroundRenderState(state);
    kmSetBackGroundPlane(plane, 0, 0x20);
}
