/* tm_pages_a.c: the test program's GAME TEST MENU pages, part A (tm_pages_a.h): the page's text and numbers are loaded,
   the pads' bits are read from the text, the switches set the input lines, and a time in seconds is drawn. */
#include "sdk.h"
#include "tm_pages_a.h"

extern Sint32 DAT_8c0823fc;             /* 8C0823FC: not 0 selects the second page set */
extern Uint8 DAT_8c082404[];            /* 8C082404: the page sets' table, 0xAC bytes a set */
extern Uint8 DAT_8c0838d8[];            /* 8C0838D8: the pages, 0x200 bytes a set */
extern Uint8 DAT_8c0876d8[];            /* 8C0876D8: the pages' offsets, 0x400 bytes a set (+0x80 text, +0x84 numbers) */
extern Uint8 DAT_8c0ba694[];            /* 8C0BA694: the text cells, 16 bytes a row */
extern Uint8 DAT_8c0ba6d4;              /* 8C0BA6D4: the page's attribute byte */
extern Sint16 DAT_8c0ba494[];           /* 8C0BA494: the page's numbers */
extern TmPad *DAT_8c0ba6e0[];           /* 8C0BA6E0: the pointers to the two pads' work */
extern Uint8 DAT_8c081448[];            /* 8C081448: a status block; byte 5 holds the switch bits 0x10 and 0x20 */
extern Uint8 DAT_8c0ba6ec[];            /* 8C0BA6EC: the first input line's state (4 bytes) */
extern Uint8 DAT_8c0ba6e8[];            /* 8C0BA6E8: the second input line's state (4 bytes) */
extern char DAT_8c05e5bc[];             /* 8C05E5BC: "OVERFLOW", then the time formats "%5dD%2dH%2dM%2dS", ... */
extern void tm_text_printf(Float x, Float y, const char *fmt, ...);     /* 8C04F594 (tm_pages_b.c): the text drawn at (x, y) */
extern Uint32 __l_divu(Uint32 a, Uint32 b);        /* 8C04D3F8: the compiler's unsigned divide */
extern Uint32 __l_modu(Uint32 a, Uint32 b);        /* 8C04D490: the compiler's unsigned remainder */

/* 8C04DBD4: the page's text and numbers. The page set is 0, or 1 when DAT_8c0823fc is not 0; its table gives the rows,
   the columns and the count of numbers. Its text block (used when its first byte is 1) gives the attribute (the second
   byte) and the text, copied into the cells a row at a time. Its number block (when the count is not 0, used when its
   first byte is 1) gives each number as two bytes, the first the high byte. */
void tm_page_load(void)
{
    Sint32 set = (DAT_8c0823fc != 0);
    Uint32 rows = DAT_8c082404[0x94 + set * 0xAC];
    Uint32 cols = DAT_8c082404[0x96 + set * 0xAC];
    Uint32 count = DAT_8c082404[0x97 + set * 0xAC];
    Uint8 *block = DAT_8c0838d8 + set * 0x200 + *(Sint32 *)(DAT_8c0876d8 + set * 0x400 + 0x80);
    Uint8 *q;
    Sint32 i, j;

    if (block[0] == 1) {
        DAT_8c0ba6d4 = block[1];
        q = block + 2;
        for (i = 0; i < (Sint32)rows; i++) {
            for (j = 0; j < (Sint32)cols; j++) {
                DAT_8c0ba694[j + i * 16] = *q;
                q++;
            }
        }
    }
    if (count != 0) {
        block = DAT_8c0838d8 + set * 0x200 + *(Sint32 *)(DAT_8c0876d8 + set * 0x400 + 0x84);
        if (block[0] == 1) {
            for (i = 0; i < (Sint32)count; i++) {
                Uint8 *p = block + 1 + 2 * i;
                DAT_8c0ba494[i] = (Sint16)(((Sint8)p[0] << 8) + (Sint8)p[1]);
            }
        }
    }
}

/* 8C04DD50: the bits of pad n, from its cell row (DAT_8c0ba694 + 16 n: bytes 0 and 1). The pad's work (DAT_8c0ba6e0[n])
   gets the bits down now (held), up now (not_held), those that went down this time (pressed) and those that went up
   (released). Returns the cell's bit 0x40. */
Uint32 tm_pad_bits(Uint8 n)
{
    Uint8 *cell = DAT_8c0ba694 + n * 16;
    Uint32 w = (Uint32)cell[0] | ((Uint32)cell[1] << 8);
    Uint32 bits = 0;
    TmPad *pad;

    if (w & 0x80) {
        bits |= 0x08;
    }
    if (w & 0x02) {
        bits |= 0x04;
    }
    if (w & 0x01) {
        bits |= 0x02;
    }
    if (w & 0x8000) {
        bits |= 0x01;
    }
    if (w & 0x20) {
        bits |= 0x10;
    }
    if (w & 0x10) {
        bits |= 0x20;
    }
    if (w & 0x08) {
        bits |= 0x40;
    }
    if (w & 0x04) {
        bits |= 0x80;
    }
    pad = DAT_8c0ba6e0[n];
    pad->pressed = pad->not_held;
    pad->released = pad->held;
    pad->held = bits;
    pad->pressed &= bits;
    pad->not_held = ~bits;
    pad->released &= ~bits;
    return w & 0x40;
}

/* 8C04DE4C: the page is loaded, the two pads' bits read, and the two input lines set from them: line 1 is on when the
   switch 0x10 of the status block is off or the attribute's 0x80 is set; line 2 when the switch 0x20 is off or pad 0
   or pad 1 has bit 0x40. Each line keeps its state (byte 0), the inverse (byte 1), the pressed (byte 2) and the
   released (byte 3) edges. */
void tm_input_update(void)
{
    Uint8 pad0, pad1, on1, on2;

    tm_page_load();
    pad0 = (Uint8)tm_pad_bits(0);
    pad1 = (Uint8)tm_pad_bits(1);

    on1 = ((DAT_8c081448[5] & 0x10) == 0) || ((DAT_8c0ba6d4 & 0x80) != 0);
    DAT_8c0ba6ec[2] = DAT_8c0ba6ec[1];
    DAT_8c0ba6ec[2] = DAT_8c0ba6ec[2] & on1;
    DAT_8c0ba6ec[3] = DAT_8c0ba6ec[0];
    DAT_8c0ba6ec[3] = DAT_8c0ba6ec[3] & (on1 ^ 1);
    DAT_8c0ba6ec[0] = on1;
    DAT_8c0ba6ec[1] = on1 ^ 1;

    on2 = ((DAT_8c081448[5] & 0x20) == 0) | (pad0 != 0) | (pad1 != 0);
    DAT_8c0ba6e8[2] = DAT_8c0ba6e8[1];
    DAT_8c0ba6e8[2] = DAT_8c0ba6e8[2] & on2;
    DAT_8c0ba6e8[3] = DAT_8c0ba6e8[0];
    DAT_8c0ba6e8[3] = DAT_8c0ba6e8[3] & (on2 ^ 1);
    DAT_8c0ba6e8[0] = on2;
    DAT_8c0ba6e8[1] = on2 ^ 1;
}

/* 8C04F594 takes its two floats in fr4 and fr5 and its format and numbers on the stack after the four integer
   registers, which the caller passes over (0 here): the calls go through these types, one for each count of numbers */
typedef void (*TmTextStr)(Float x, Float y, Sint32 r4, Sint32 r5, Sint32 r6, Sint32 r7, char *fmt);
typedef void (*TmTextN2)(Float x, Float y, Sint32 r4, Sint32 r5, Sint32 r6, Sint32 r7, char *fmt,
                         Uint32 a, Uint32 b);
typedef void (*TmTextN3)(Float x, Float y, Sint32 r4, Sint32 r5, Sint32 r6, Sint32 r7, char *fmt,
                         Uint32 a, Uint32 b, Uint32 c);
typedef void (*TmTextN4)(Float x, Float y, Sint32 r4, Sint32 r5, Sint32 r6, Sint32 r7, char *fmt,
                         Uint32 a, Uint32 b, Uint32 c, Uint32 d);

/* 8C04DFAC: the time in seconds drawn at (x, y) as days, hours, minutes and seconds ("%5dD%2dH%2dM%2dS"); the time -1
   draws "OVERFLOW" at x + 7. */
void tm_time_dhms(Sint32 x, Sint32 y, Uint32 secs)
{
    Uint32 days, hours, mins, rest;

    if (secs == 0xFFFFFFFF) {
        tm_text_printf((Float)(x + 7), (Float)y, DAT_8c05e5bc);
        return;
    }
    days = __l_divu(secs, 86400);
    rest = __l_modu(secs, 86400);
    hours = __l_divu(rest, 3600);
    rest = __l_modu(rest, 3600);
    mins = __l_divu(rest, 60);
    rest = __l_modu(rest, 60);
    tm_text_printf((Float)x, (Float)y, DAT_8c05e5bc + 9, days, hours, mins, rest);
}

/* 8C04E080: the time in seconds drawn at (x, y) as hours, minutes and seconds ("%2dH%2dM%2dS"); the time -1 draws
   "OVERFLOW" at x + 1. */
void tm_time_hms(Sint32 x, Sint32 y, Uint32 secs)
{
    Uint32 hours, mins, rest;

    if (secs == 0xFFFFFFFF) {
        tm_text_printf((Float)(x + 1), (Float)y, DAT_8c05e5bc);
        return;
    }
    rest = __l_modu(secs, 86400);
    hours = __l_divu(rest, 3600);
    rest = __l_modu(rest, 3600);
    mins = __l_divu(rest, 60);
    rest = __l_modu(rest, 60);
    tm_text_printf((Float)x, (Float)y, DAT_8c05e5bc + 26, hours, mins, rest);
}

/* 8C04E140: the time in seconds drawn at (x, y) as minutes and seconds ("%2dM%02dS"); the time -1 draws "OVERFLOW"
   at x + 1. */
void tm_time_ms(Sint32 x, Sint32 y, Uint32 secs)
{
    Uint32 mins, rest;

    if (secs == 0xFFFFFFFF) {
        tm_text_printf((Float)(x + 1), (Float)y, DAT_8c05e5bc);
        return;
    }
    rest = __l_modu(secs, 86400);
    rest = __l_modu(rest, 3600);
    mins = __l_divu(rest, 60);
    rest = __l_modu(rest, 60);
    tm_text_printf((Float)x, (Float)y, DAT_8c05e5bc + 39, mins, rest);
}
