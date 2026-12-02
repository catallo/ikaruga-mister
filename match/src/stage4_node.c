/* stage4_node.c: the node hook of stage 4's part model (stage4_node.h). */
#include "sdk.h"
#include "ikmath.h"
#include "stage4_node.h"

extern Sint32 DAT_8c0f6a28[3];          /* 8C0F6A28: the part's place (x, y, z) on the field, as words (game data) */
extern Sint32 DAT_8c0f6a34[3];          /* 8C0F6A34: the far point's place (x, y, z) (game data) */

/* 8C0BC180: the part's node hook: its matrix is turned about Y by its angle (rot_y + 0x8000); its place is the first
   table's point through the matrix to the field (its z 0); its far point is the second table's point through it; its
   scale is 1.0004 */
void stage4_part_node(void *work)
{
    Stage4Node *w = work;
    Sint32 a[3];
    Sint32 b[3];

    a[0] = DAT_8c0f6a28[0];
    a[1] = DAT_8c0f6a28[1];
    a[2] = DAT_8c0f6a28[2];
    b[0] = DAT_8c0f6a34[0];
    b[1] = DAT_8c0f6a34[1];
    b[2] = DAT_8c0f6a34[2];
    njRotateY(0, w->p.rot_y + 0x8000);
    point_to_field((NJS_POINT3 *)a, (NJS_POINT2 *)&w->p.pos);
    w->p.pos.z = 0.0f;
    point_to_field((NJS_POINT3 *)b, &w->far);
    w->scale = 1.0004f;
}
