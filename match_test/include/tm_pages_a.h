/* tm_pages_a.h: the test program's GAME TEST MENU pages, part A (match_test/src/tm_pages_a.c) */
#ifndef TM_PAGES_A_H
#define TM_PAGES_A_H

#include "sdk.h"

/* a pad's work (the pointers at 8C0BA6E0, by pad number): the state of its bits and their changes */
typedef struct {
    Uint8 unk_00[8];
    Uint32 held;            /* +8: the bits down now */
    Uint32 not_held;        /* +0xC: the bits up now (the inverse of held) */
    Uint32 pressed;         /* +0x10: the bits that went down this time */
    Uint32 released;        /* +0x14: the bits that went up this time */
} TmPad;

void tm_page_load(void);                                    /* 8C04DBD4 */
Uint32 tm_pad_bits(Uint8 n);                                /* 8C04DD50 */
void tm_input_update(void);                                 /* 8C04DE4C */
void tm_time_dhms(Sint32 x, Sint32 y, Uint32 secs);         /* 8C04DFAC */
void tm_time_hms(Sint32 x, Sint32 y, Uint32 secs);          /* 8C04E080 */
void tm_time_ms(Sint32 x, Sint32 y, Uint32 secs);           /* 8C04E140 */

#endif
