/* tm_pages_b.h: the test program's menu pages, part B (match_test/src/tm_pages_b.c) */
#ifndef TM_PAGES_B_H
#define TM_PAGES_B_H

#include "sdk.h"

/* 8C0BA6D8: the test menu's page state. page is the index of the page shown (into the page table DAT_8c05e518). */
typedef struct {
    Sint16 page;        /* +0: the page number, 0 to 4 */
    Sint16 unk_02;      /* +2: set to 4 at start, not read by the routines here */
} TmPageState;

extern TmPageState tm_page_state;                       /* 8C0BA6D8 */
extern Sint32 (*DAT_8c05e518[])(TmPageState *);         /* 8C05E518: the page routines, by page number */

Sint32 tm_call_then_zero(void);       /* 8C04F034 */
Sint32 tm_page_call(void);            /* 8C04F048 */
void tm_text_draw(Sint32 flags, const char *str, NJS_POINT3 *pos, Sint32 flag2);   /* 8C04F294 */
void tm_text_printf(Float x, Float y, const char *fmt, ...);                        /* 8C04F594 */

extern char tm_text_buf[];              /* 8C0BA790: tm_text_printf's string */

extern NJS_TEXPALETTE tm_pal_init;     /* 8C05E854: the palette record the font palettes are read into (zero) */
extern char *tm_pal_names[];           /* 8C05E860: the four palette files' names */
extern char tm_file_names[];           /* 8C05EA04: the file names; FONT16.PVR at +0x28 */

void tm_fonts_load(void);            /* 8C04F078 */
Sint32 tm_menu_init(void);           /* 8C04EEA0 */

extern void *tm_menu_blocks[2];         /* 8C0BA6E0: two 52-byte blocks from syMalloc, cleared */
extern Uint8 tm_flags_a[4];             /* 8C0BA6E8: cleared at start */
extern Uint8 tm_flags_b[4];             /* 8C0BA6EC: cleared at start */
extern Uint8 tm_probe_buf[];          /* 8C0BA990: the buffer FUN_8c048adc is given (with 0x3C84) */
extern void *tm_draw_fns[];            /* 8C05E870: the two routines that make the line's directions (tm_text_draw, by flags & 2) */
extern Float tm_font_widths[96];        /* 8C05E878: the width of each character (32 to 127) of the 16-dot font */
extern Float tm_font_scales[4];         /* 8C05E9F8: four scales (0, -0.5, -1, and a garbage fourth) for the line */
extern Float tm_line_widths[];          /* 8C0BA6F0: the width of each character of the string being drawn */
extern char tm_msgs[];                  /* 8C05E5BC: the messages (Can't use Backup! at +0x269, Please check your system. at +0x27B) */

#endif
