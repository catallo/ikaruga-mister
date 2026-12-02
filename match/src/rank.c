/* rank.c: the ranking table (rank_insert puts a score into the boards), the name the player typed (its checks,
   its codes and characters) and the three labels SP, BS, ED that go under the letters. NOTES.md, "The game's top
   level". */
#include <stdio.h>
#include "sdk.h"
#include "text.h"
#include "sprite.h"
#include "game.h"
#include "script.h"
#include "rank.h"

Sint32 __l_mods(Sint32 a, Sint32 b);    /* CodeWarrior's run-time remainder, as % compiles to */
Sint32 syRtcGetDate(SYS_RTC_DATE *date);   /* the date and time into stamp (8 bytes; the first 4 are used): RTC */

extern Uint8 DAT_8c174e18;              /* the ranking's set of boards (0, 1, 2): the backup's setting */
extern Uint8 DAT_8c1e7d40[];            /* each board's rank for the new score (0xFF: none), 6 of them */
extern Uint8 DAT_8c1e7d9c[];            /* the scores of the players: 0x30 a player, 8 bytes a board */
extern Uint8 DAT_8c1e7dcc[];            /* the second group's scores (boards 6 to 11) */
extern Uint8 DAT_8c1e4060[];            /* the ranking table (RankEntry, 0x140 a board, 0xF00 a set) */
extern Uint32 DAT_8c1e7d0c[2];          /* each player's pad as 8C07FD70 makes it (title.h) */
extern char DAT_8c0e018c[];             /* the game's strings of this part (see cont.c) */
extern char DAT_8c0e01e4[], DAT_8c0e01e8[], DAT_8c0e01ec[], DAT_8c0e01f0[], DAT_8c0e01f4[], DAT_8c0e01f8[];
extern char DAT_8c0e01fc[], DAT_8c0e0200[];

#define STR(off) ((char *)DAT_8c0e018c + (off))

/* 8C084178: a player's new score goes into the boards at the rank DAT_8c1e7d40 gives each (0xFF: none): the entries
   from that rank down move one place, the new one takes its place (score, the two numbers of the record, the
   stage on board 0 (5 from the last stage), the name, the date). Boards 0-5 unless stage_state_q.unk_18 is set,
   then boards 6-11 (their scores from DAT_8c1e7dcc) */
void rank_insert(Uint32 pl, Uint8 *name)
{
#ifdef __MWERKS__
    Uint32 stamp = 0;
    Uint8 *st = (Uint8 *)&stamp;
#else
    /* the host: syRtcGetDate writes a whole SYS_RTC_DATE (9 bytes, to the age of the moon at +8), which the game's
       frame had room for after its word; a host compiler put a saved register there (the ARM's: rank_enter's w, whose
       low byte the write cleared, so the entry's state never moved on and every press entered the name again) */
    union { Uint32 w; Uint8 b[16]; } stamp_host = { 0 };
    Uint8 *st = stamp_host.b;
#define stamp stamp_host.w
#endif
    Uint8 digit, stage;
    Uint32 set = (Uint32)DAT_8c174e18 * 0xF00;
    Uint32 k, i;
    Uint8 *board, *src, *e;
    Uint8 pos;

    syRtcGetDate((SYS_RTC_DATE *)&stamp);
    digit = (Uint8)__l_mods(*(Sint16 *)st, 10);
    for (k = (stage_state_q.unk_18 == 0) ? 0 : 6; k < ((stage_state_q.unk_18 == 0) ? 6 : 12); k++) {
        pos = DAT_8c1e7d40[k % 6];
        if (pos == 0xFF) continue;
        board = DAT_8c1e4060 + set + k * 0x140;
        if (stage_state_q.unk_18 == 0)
            src = DAT_8c1e7d9c + 8 * k + (pl & 0xFF) * 0x30;
        else
            src = DAT_8c1e7dcc + 0x30 + 8 * (k - 6);
        if (k == 0 || k == 6) stage = (g_mode_prev == 12) ? 5 : (Uint8)(g_mode_prev - 6);
        else stage = 0xFF;
        if (pos < 19) {
            for (i = 19; i > pos; i--) {
                Uint8 *d = board + 16 * i, *s = board + 16 * (i - 1);
                Uint32 j;
                for (j = 0; j < 16; j++) d[j] = s[j];
            }
        }
        e = board + 16 * pos;
        *(Uint32 *)(e + 0) = *(Uint32 *)(src + 0);
        *(Uint16 *)(e + 4) = *(Uint16 *)(src + 6);
        *(Uint16 *)(e + 6) = *(Uint16 *)(src + 4);
        e[8] = stage;
        e[9] = name[0];
        e[10] = name[1];
        e[11] = name[2];
        e[12] = digit;
        e[13] = st[2];
        e[14] = st[3];
    }
#ifndef __MWERKS__
#undef stamp
#endif
}

/* 8C084554: a name the game does not allow is changed: blank, AAA, XXX, XX and X X become TRE, SEX becomes H !
   (a C string compare with the name's NUL at its place 3, and a copy of the four bytes of the replacement) */
#define NAME_IS(a, b, res) do { const Uint8 *p_ = (a); const char *q_ = (b); \
        while (*p_ == (Uint8)*q_ && *q_ != 0) { p_++; q_++; } \
        res = (*p_ == (Uint8)*q_) ? 0 : 1; } while (0)
#define NAME_SET(dst, src) do { Uint8 i_; for (i_ = 0; i_ < 4; i_++) (dst)[i_] = (Uint8)(src)[i_]; } while (0)

void name_fix(NameWork *w)
{
    Uint32 r;

    NAME_IS(w->name, DAT_8c0e01e4, r);
    if (r == 0) { NAME_SET(w->name, DAT_8c0e01e8); return; }
    NAME_IS(w->name, DAT_8c0e01ec, r);
    if (r == 0) { NAME_SET(w->name, DAT_8c0e01e8); return; }
    NAME_IS(w->name, DAT_8c0e01f0, r);
    if (r == 0) { NAME_SET(w->name, DAT_8c0e01f4); return; }
    NAME_IS(w->name, DAT_8c0e01f8, r);
    if (r == 0) { NAME_SET(w->name, DAT_8c0e01e8); return; }
    NAME_IS(w->name, DAT_8c0e01fc, r);
    if (r == 0) { NAME_SET(w->name, DAT_8c0e01e8); return; }
    NAME_IS(w->name, DAT_8c0e0200, r);
    if (r == 0) NAME_SET(w->name, DAT_8c0e01e8);
}

/* 8C0846B0: the name is entered: fixed, put in the boards for player pl, the work's frames cleared, its state on */
void rank_enter(Uint32 pl, NameWork *w)
{
    name_fix(w);
    rank_insert(pl, w->name);
    w->frames = 0;
    w->state++;
}

/* 8C0846E8: the character a code stands for (A-Z, 0-9, the symbols; a space for any other) */
Uint32 name_char(Uint32 c)
{
    if (0x40 < (c & 0xFF) && (c & 0xFF) < 0x5B) return c;
    if (0x5A < (c & 0xFF) && (c & 0xFF) < 0x65) return c - 0x2B;
    switch (c & 0xFF) {
    case 0x65: return 0x21;
    case 0x66: return 0x3F;
    case 0x67: return 0x40;
    case 0x68: return 0x23;
    case 0x69: return 0x24;
    case 0x6A: return 0x25;
    case 0x6B: return 0x26;
    default: return 0x20;
    }
}

/* 8C084764: the code of a character (the letters, digits and symbols above; any other is the space, 0x6C) */
Uint32 name_code(Uint32 c)
{
    if (0x40 < (c & 0xFF) && (c & 0xFF) < 0x5B) return c;
    if (0x2F < (c & 0xFF) && (c & 0xFF) < 0x3A) return c + 0x2B;
    c &= 0xFF;
    if (c == 0x21) return 0x65;
    if (c == 0x3F) return 0x66;
    if (c == 0x40) return 0x67;
    return 0x6C;
}

/* a label of two letters under the letters: the first at x - 8, y; the second at x + 8, y + 16 (the same flags
   with 0x100): name_draw_sp (S, P), name_draw_bs (B, S), name_draw_ed (E, D) below. Offsets from 8C0E018C */
#define NAME_LABEL(flags, x, y, off1, off2) do { SpritePos pos_; pos_.z = 1.0019f; \
        side_pos(0, (NJS_POINT2 *)&pos_, (x) - 8.0f, (y)); \
        text_draw((flags) | 0x100, STR(off1), &pos_, 0); \
        side_pos(0, (NJS_POINT2 *)&pos_, ((x) - 8.0f) + 16.0f, (y) + 16.0f); \
        text_draw((flags) | 0x100, STR(off2), &pos_, 0); } while (0)

/* 8C0847AC: the label SP (the space: "S" and "P") */
void name_draw_sp(Uint32 flags, Float x, Float y)
{
    NAME_LABEL(flags, x, y, 0x78, 0x7A);
}

/* 8C084830: the label BS ("B" and "S") */
void name_draw_bs(Uint32 flags, Float x, Float y)
{
    NAME_LABEL(flags, x, y, 0x7C, 0x78);
}

/* 8C0848B4: the label ED ("E" and "D") */
void name_draw_ed(Uint32 flags, Float x, Float y)
{
    NAME_LABEL(flags, x, y, 0x7E, 0x80);
}

extern char DAT_8c0e00cc[];             /* the cursor's two bytes: "_" */
extern Float DAT_8c0e00d0[];            /* the ranking's places: x, y, z of each player, 12 bytes a player */

/* 8C08493C: the ranking's draw (or the name entry's): the time left (Your Name? n), each board row of the player
   (its score, its place as Top, 2nd, 3rd or nth, and (ALL) or (Cn)) with its rank on the boards, and the name's
   three letters under the cursor, the cursor's "_" and BS, ED under the letters; pl 0 is drawn above the middle,
   pl 1 below. flags: the screen's flag word (bit 28 blinks the cursor, given by 0x10000000 when the frame is) */
void rank_draw(NameWork *w, Uint32 flags)
{
    Uint32 base = 0x4000000;        /* the player's text flags (0x200 added for player 1) */
    Uint32 fl_row = 0x200;
    Uint32 r8;
    Uint8 pl = w->pl;
    Uint8 rec_pl;
    Uint8 k, k2;
    Float fx, fy, fz, fx15;
    Float *tp = &DAT_8c0e00d0[3 * pl];
    Float p[3];
    SpritePos lp;
    char two[2];
    char one[2];
    char buf_t[24], buf_row[24], buf_rank[24], buf_k[24];
    Uint32 letter_flags;
    Sint32 secs;

    if (pl == 1) base = 0x4000200;
    two[0] = DAT_8c0e00cc[0];
    two[1] = DAT_8c0e00cc[1];
    secs = 30 - (Sint32)((Uint32)w->timer / 60);
    if (secs < 0) secs = 0;
    sprintf(buf_t, STR(130), secs);
    text_draw(base, buf_t, (SpritePos *)tp, 0);

    rec_pl = (stage_state_q.unk_18 != 0) ? 2 : pl;
    fx = tp[0] - 64.0f;
    fy = tp[1];
    fz = tp[2];
    for (k = 0; k < 6; k++) {
        Uint8 rank = DAT_8c1e7d40[k];
        Uint8 *rec;
        Uint32 score;

        if (rank == 0xFF) continue;
        rec = (Uint8 *)&stage_state_q + 0x78 + 48 * rec_pl + 8 * k;
        score = *(Uint32 *)rec;
        sprintf(buf_row, STR(145), score);
        p[0] = fx;
        p[2] = fz;
        p[1] = (pl == 0) ? fy + 144.0f : fy - 144.0f;
        text_draw(fl_row, buf_row, (SpritePos *)p, 0);

        if (rank == 0) sprintf(buf_rank, STR(149));
        else if (rank == 1) sprintf(buf_rank, STR(153));
        else if (rank == 2) sprintf(buf_rank, STR(157));
        else sprintf(buf_rank, STR(161), rank + 1);
        p[0] = fx;
        p[2] = fz;
        p[1] = (pl == 0) ? fy + 208.0f : fy - 80.0f;
        text_draw(fl_row, buf_rank, (SpritePos *)p, 0);

        if (k == 0) sprintf(buf_k, STR(167));
        else sprintf(buf_k, STR(173), k);
        p[0] = fx;
        p[2] = fz;
        if (pl == 0) {
            p[1] = fy + 208.0f;
            text_draw(base, buf_k, (SpritePos *)p, 0);
        } else {
            p[1] = fy - 80.0f;
            text_draw(0, buf_k, (SpritePos *)p, 0);
        }
        fx -= 16.0f;
    }

    if (pl == 0) fx15 = 40.0f;
    else if (pl == 1) fx15 = 344.0f;
    letter_flags = flags | 0x4000102;
    lp.z = 1.0017f;
    lp.sx = 2.0f;
    lp.sy = 2.0f;
    for (k2 = 0; k2 < 3; k2++) {
        side_pos(0, (NJS_POINT2 *)&lp, fx15, 32.0f);
        if (w->name[k2] != 0x20) {
            one[0] = (char)w->name[k2];
            one[1] = 0;
            text_draw(letter_flags, one, &lp, 0);
        }
        if (k2 >= w->cursor) {
            r8 = 0x4000000;
            if (k2 == w->cursor) {
                if ((g_frame & 2) != 0) r8 |= 0x10000000;
                if (w->letter == 0x6C) name_draw_sp(0x4000000, fx15, 32.0f);
                else if (w->letter == 0x6D) name_draw_bs(0x4000000, fx15, 32.0f);
                else if (w->letter == 0x6E) name_draw_ed(0x4000000, fx15, 32.0f);
            }
            side_pos(0, (NJS_POINT2 *)&lp, fx15, 44.0f);
            text_draw(r8 | 0x102, two, &lp, 0);
        }
        fx15 += 32.0f;
    }
    if (w->cursor == 3) {
        Uint32 f4 = 0x4000000;
        if ((g_frame & 2) != 0) f4 |= 0x10000000;
        if (w->blink == 0) name_draw_bs(f4, fx15, 32.0f);
        else name_draw_ed(f4, fx15, 32.0f);
    }
}
