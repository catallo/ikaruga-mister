/* nj_cnk_mvlist.c: the multi-light Easy chunk model's vertex list walker (njCnkEasyMultiVlist). The chunks are those of
   nj_cnk_vlist.c's (a 16-bit head with the type in its low byte, the size in words, the index of the first vertex, the
   count, the vertices); each chunk's vertices go to the screen-vertex buffer at 32 bytes an index by the routine of its type
   (0x29 VN, 0x2A VND8, 0x2C VNNF; the DepthQueue versions when the model reaches into the depth queue: nj_cnk_dq.on); any
   other type (the game's 0x23 among them) writes nothing and counts all its vertices as near the clip. The routines get the
   list's state (a local here) and the screen. The near and total counts are those of nj_cnk_vlist.c's. */
#include "sdk.h"
#include "nj_cnk_multi.h"

extern Sint32 nj_cnk_near;                  /* 8C130C40 */
extern Sint32 nj_cnk_total;                 /* 8C130C44 */
Uint32 njSqAddress(Uint32 addr);

/* 8C0421D6: njCnkEasyMultiVlist(list, vbuf): the vertex chunks of the list into the buffer at vbuf. Returns 0. */
Sint32 njCnkEasyMultiVlist(Sint16 *list, Float *vbuf)
{
    NJ_CNK_VLIST st;
    Sint32 head, size, index, count, near;
    Float *screen = (Float *)&_nj_screen_;

    for (;;) {
        head = *list++;
        if (head == 0xFF)
            break;
        size = (Uint16)*list++;
        index = *list++;
        count = *list++;
        if ((head & 0x8000) == 0) {
            nj_cnk_near = 0;
            nj_cnk_total = 0;
        }
        st.count = count;
        st.src = (Float *)list;
        head &= 0xFFFF7FFF;
        st.dst_c = vbuf + index * 8;
        st.dst = (Float *)njSqAddress((Uint32)st.dst_c);
        _nj_calc_vertex_ += count;
        if (nj_cnk_dq.on == 0) {
            if ((head & 0xFF) == 0x29)
                near = njCnkEasyMultiVertexVN(0.0f, 0.0f, 0.0f, 0.0f, &st, screen);
            else if ((head & 0xFF) == 0x2C)
                near = njCnkEasyMultiVertexVNNF(0.0f, 0.0f, 0.0f, 0.0f, &st, head, screen);
            else if ((head & 0xFF) == 0x2A)
                near = njCnkEasyMultiVertexVND8(0.0f, 0.0f, 0.0f, 0.0f, &st, screen);
            else
                near = count;
        } else {
            if ((head & 0xFF) == 0x29)
                near = njCnkEasyMultiVertexVNDepthQueue(0.0f, 0.0f, 0.0f, 0.0f, &st, screen);
            else if ((head & 0xFF) == 0x2C)
                near = njCnkEasyMultiVertexVNNFDepthQueue(0.0f, 0.0f, 0.0f, 0.0f, &st, head, screen);
            else if ((head & 0xFF) == 0x2A)
                near = njCnkEasyMultiVertexVND8DepthQueue(0.0f, 0.0f, 0.0f, 0.0f, &st, screen);
            else
                near = count;
        }
        nj_cnk_near += near;
        if ((head & 0xFF00) == 0x200 || (head & 0xFF) != 0x2C)
            nj_cnk_total += count;
        list += size * 2 - 2;
    }
    return 0;
}
