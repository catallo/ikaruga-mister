/* tm_page3.h: the test program's bookkeeping page and the two text directions (match_test/src/tm_page3.c) */
#ifndef TM_PAGE3_H
#define TM_PAGE3_H

#include "sdk.h"
#include "tm_pages_a.h"
#include "tm_pages_b.h"

/* the bookkeeping page's second state: a Sint16 at +4 of the page state it is given (8C0BA6DC). It is past the
   4 bytes of TmPageState, which has the page at +0 and unk_02 at +2. */
typedef struct {
    Sint16 page;        /* +0: the page number (0 goes back to the menu's first page) */
    Sint16 unk_02;      /* +2 */
    Sint16 step;        /* +4: 0 for the first page, 1 for the second, 2 after the second page is left */
} TmBookState;

Sint32 tm_bookkeeping(TmPageState *ps);                                         /* 8C04E860 */
void tm_dirs_angle(NJS_POINT3 *pos, Sint32 angle, Float *a, Float *b);          /* 8C04F1F4 */
void tm_dirs_angle_plus90(NJS_POINT3 *pos, Sint32 angle, Float *a, Float *b);   /* 8C04F14C */

#endif
