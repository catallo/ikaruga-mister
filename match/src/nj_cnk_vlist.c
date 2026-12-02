/* nj_cnk_vlist.c: the Easy chunk model's vertex list walker (njCnkEasyVlist), and the routine that maps a main-RAM address to
   the store queue that writes to it */
#include "sdk.h"
#include "nj_cnk.h"

/* the totals the lists make for the model being drawn: how many vertices are not in front of 1.0 (the near clip's
   candidates), and how many vertices in all */
Sint32 nj_cnk_near;                         /* 8C130C40 */
Sint32 nj_cnk_total;                        /* 8C130C44 */

/* 8C02DCE4: the store-queue address (E0, E1 or E2 and the low 24 bits) of a main-RAM or texture-memory address, by its
   upper bits (0 outside them). Bits 16-28 of the address: below 0xC00 and 0xE00..0xFFF are 0; 0xC00-0xCFF the first
   region, 0xD00-0xDFF the second (E1), 0x1000-0x108F the third (E2), above that the address itself. The SDK's. */
Uint32 njSqAddress(Uint32 addr)
{
    Sint16 hi = (Sint16)((addr >> 16) & 0x1FFF);
    Uint32 low = (addr << 8) >> 8;
    Uint32 q;

    if (hi >= 0xC00) {
        if (hi >= 0xD00) {
            if (hi >= 0xE00) {
                if (hi >= 0x1000) {
                    if (hi >= 0x1090)
                        return addr;
                    q = 0xE2000000;
                    return q | low;
                }
                return 0;
            }
            q = 0xE1000000;
        } else {
            q = 0xE0000000;
        }
        return q | low;
    }
    return 0;
}

/* 8C041B7C: njCnkEasyVlist(list, vbuf): the vertex chunks of a model's vertex list, to the screen-vertex buffer at vbuf.
   A chunk is a 16-bit head (the type in its low byte, flags above: 0x8000 means it continues the last list's totals),
   its size in words, the index of its first vertex and the vertex count, then the vertices; the list ends at a head of
   0xFF. Each chunk's vertices go to vbuf at 16 bytes an index, by the routine of its type (0x22 V, 0x23 VD8, 0x24 V1,
   0x29 VN, 0x2A VND8 (then the type is taken as 0x23), 0x2B VN1, 0x2C VNNF; another type leaves the buffer as it is).
   The near totals are nj_cnk_near (the routines' returns, or the count of a chunk of another type) and nj_cnk_total (the
   counts, except VNNF's whose flags are not 2). Returns the last chunk's head, its 0x8000 cleared (sign-extended; the game returns whatever its caller held in r11 for a
   list with no chunk: 0 here). */
Uint32 njCnkEasyVlist(Sint16 *list, Float *vbuf)
{
    Sint32 head;
    Sint32 last = 0;
    Sint32 type;
    Sint32 near;
    Uint32 size;
    Sint32 index, count;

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
        head &= 0xFFFF7FFF;
        nj_cnk_vlist.count = count;
        nj_cnk_vlist.src = (Float *)list;
        nj_cnk_vlist.dst_c = vbuf + index * 4;
        nj_cnk_vlist.dst = (Float *)njSqAddress((Uint32)nj_cnk_vlist.dst_c);
        type = head & 0xFF;
        _nj_calc_vertex_ += count;
        if (type == 0x29) {
            near = njCnkEasyVertexVN((NJ_CNK_LIGHT_E *)&nj_cnk_easy_light);
        } else if (type == 0x2A) {
            near = njCnkEasyVertexVND8((NJ_CNK_LIGHT_E *)&nj_cnk_easy_light);
            head = 0x23;
        } else if (type == 0x2C) {
            near = njCnkEasyVertexVNNF((NJ_CNK_LIGHT_E *)&nj_cnk_easy_light, head);
        } else if (type == 0x2B) {
            near = njCnkEasyVertexVN1((NJ_CNK_LIGHT_E *)&nj_cnk_easy_light);
        } else if (type == 0x22) {
            near = njCnkEasyVertexV((NJ_CNK_LIGHT_E *)&nj_cnk_easy_light);
        } else if (type == 0x24) {
            near = njCnkEasyVertexV1((NJ_CNK_LIGHT_E *)&nj_cnk_easy_light);
        } else if (type == 0x23) {
            near = njCnkEasyVertexVD8((NJ_CNK_LIGHT_E *)&nj_cnk_easy_light);
        } else {
            near = count;
        }
        nj_cnk_near += near;
        if ((head & 0xFF00) == 0x200 || (head & 0xFF) != 0x2C)
            nj_cnk_total += count;
        last = head;
        list += size * 2 - 2;
    }
    return last;
}
