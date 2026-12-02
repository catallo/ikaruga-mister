/* tm_page2.h: two of the test program's GAME TEST MENU pages (match_test/src/tm_page2.c) */
#ifndef TM_PAGE2_H
#define TM_PAGE2_H

#include "sdk.h"

/* a page's state as the page routines here use it: the first two fields are TmPageState's (tm_pages_b.h: its +2 is the
   cursor, there called unk_02); the page routines here also use +4 and +6, so they are given this wider block */
typedef struct {
    Sint16 page;        /* +0: the page number; set to 0 to leave the page for the menu */
    Sint16 cursor;      /* +2: the row (or the YES/NO choice) the cursor is on */
    Sint16 done;        /* +4: tm_clear_page: 0 until the backup is cleared, then not 0 */
    Sint16 blink;       /* +6: tm_clear_page: counts the frames of the COMPLETED message's blinking */
} TmPageWork;

extern char *tm_difficulty_names[4];        /* 8C05E58C: EASY, NORMAL, HARD, USER SELECT */
extern char *tm_extend_names[4];            /* 8C05E59C: NONE, TYPE 1, TYPE 2, TYPE 3 */
extern char *tm_assign_labels[4];           /* 8C05E5AC: DIFFICULTY, EXTEND, PLAYER STOCK, EXIT */

Sint32 tm_assign_page(TmPageWork *st);      /* 8C04E5DC */
Sint32 tm_clear_page(TmPageWork *st);       /* 8C04ECC8 */

#endif
