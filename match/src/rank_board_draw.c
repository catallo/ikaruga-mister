/* rank_board_draw.c: the draw of the ranking task (rank_board_draw.h; its update is 8C0D3308, made by mode04_handler): the arrows
   that show the other difficulties, then each of the work's two lists of 21 rows: the first row is the header
   (RANKING, the difficulty, the chapter's name, with two "|" marks and the bars' sprites when the page waits), the others
   the place, the score (and the chain), the ship, the name and the date of a record of the backup; a row is drawn only
   when its level (+8) is not 0, in two columns (the second with flag bit 24 set), its level put in draw_color_a. Last, the
   sliding bar's quad. */
#include "sdk.h"
#include "game.h"
#include "sprite2d.h"
#include "text.h"
#include "backup.h"
#include "rank_text.h"
#include "rank_board_draw.h"

#define sprintf sscanf                  /* the C library's sprintf (8C074D0C): see attract.c */

extern Uint8 DAT_8c174e18;              /* the difficulty setting in force */
extern char DAT_8c115744[];             /* the strings of this page (the pool of the file 8C0D2188 is in) */
extern char *DAT_8c1156ac[12];           /* the lists' chapter names ("(ALL/1-PLAYER)" ...) */
extern char *DAT_8c1156dc[3];           /* "EASY", "NORMAL", "HARD" */
extern NJS_POINT3 DAT_8c1156e8[5];      /* where the header's bars (two or three sprites) go */
extern char *DAT_8c115724[6];           /* the ships' marks: "1" to "5" and "A" */

#define STR(off) (DAT_8c115744 + (off))

typedef struct SetNames {
    char *name[3];
} SetNames;

/* 8C0D2188: the ranking's draw (see the top of the file) */
void rank_board_draw(RankBoard *w)
{
    SetNames sets;
    SpritePos pos;
    NJS_POINT3 bar;
    char buf[32];
    NJS_POLYGON_VTX q[4];
    Sint32 k;
    Sint32 i;
    Sint32 j;
    Sint32 cat;
    Sint32 set;
    RankRow *row;
    RankEntry *e;
    Uint32 flags;
    Uint32 f;
    Uint32 v;

    w->count++;
    if (w->shown != 0 && w->demo != 0 && w->phase == 4 && w->hold == 0 && (w->count & 0x3F) > 0x10) {
        if (DAT_8c174e18 == 0) {
            text_printf(1.0f, 2.0f, STR(0x11B));
            text_printf(22.0f, 2.0f, STR(0x121));
        } else if (DAT_8c174e18 == 1) {
            text_printf(1.0f, 2.0f, STR(0x129));
            text_printf(24.0f, 2.0f, STR(0x12F));
        } else if (DAT_8c174e18 == 2) {
            text_printf(1.0f, 2.0f, STR(0x135));
            text_printf(24.0f, 2.0f, STR(0x13D));
        }
    }
    for (k = 0; k < 2; k++) {
        cat = w->cat[k];
        if (cat < 0) {
            continue;
        }
        set = w->set[k];
        row = w->rows[k];
        for (i = 0; i < RANK_ROWS; i++, row++) {
            for (j = 0; j < 2; j++) {
                if (j == 0) {
                    flags = 0;
                } else {
                    flags = 0x1000000;
                }
                flags |= 0x20000000;
                if (((Uint8 *)&row->alpha)[j] == 0) {
                    continue;
                }
                *((Uint8 *)&draw_color_a + 3) = ((Uint8 *)&row->alpha)[j];
                if (i == 0) {
                    pos.z = 1.0016f;
                    side_pos(1, (NJS_POINT2 *)&pos, -80.0f, row->y);
                    pos.x = -80.0f;
                    pos.y = row->y;
                    sets = *(SetNames *)DAT_8c1156dc;
                    rank_text_draw(flags, (Float *)&pos, STR(0x143));
                    side_pos(1, (NJS_POINT2 *)&pos, 88.0f, row->y + 8.0f);
                    text_draw(flags, STR(0x14B), &pos, 0);
                    side_pos(1, (NJS_POINT2 *)&pos, 112.0f, row->y + 8.0f);
                    text_draw(flags, sets.name[set], &pos, 0);
                    side_pos(1, (NJS_POINT2 *)&pos, 0.0f, row->y + 40.0f);
                    flags |= 0x100;
                    text_draw(flags, DAT_8c1156ac[cat], &pos, 0);
                    if (w->shown != 0 && w->phase == 4 && w->hold == 0 && (w->count & 0x3F) > 0x10) {
                        buf[0] = 0x7C;
                        buf[1] = 0;
                        side_pos(1, (NJS_POINT2 *)&pos, 0.0f, (row->y + 40.0f) - 16.0f);
                        text_draw(flags, buf, &pos, 0);
                        buf[0] = 0x7D;
                        side_pos(1, (NJS_POINT2 *)&pos, 0.0f, (row->y + 40.0f) + 16.0f);
                        text_draw(flags, buf, &pos, 0);
                    }
                    if (cat == 0 || cat == 6) {
                        bar = DAT_8c1156e8[0];
                        sprite_draw_pos(0x21000000, 0x20100, (SpritePos *)&bar, 0);
                        bar = DAT_8c1156e8[1];
                        sprite_draw_pos(0x21000000, 0x20101, (SpritePos *)&bar, 0);
                    } else {
                        bar = DAT_8c1156e8[2];
                        sprite_draw_pos(0x21000000, 0x20100, (SpritePos *)&bar, 0);
                        bar = DAT_8c1156e8[3];
                        sprite_draw_pos(0x21000000, 0x20102, (SpritePos *)&bar, 0);
                    }
                    bar = DAT_8c1156e8[4];
                    sprite_draw_pos(0x21000000, 0x20103, (SpritePos *)&bar, 0);
                } else {
                    e = &backup.rank[set][cat][i - 1];
                    pos.z = 1.0016f;
                    pos.sx = 0.5f;
                    pos.sy = 1.0f;
                    side_pos(1, (NJS_POINT2 *)&pos, -152.0f, row->y);
                    switch (i) {
                    case 1:
                        text_draw(flags | 0x200, STR(0x14D), &pos, 0);
                        break;
                    case 2:
                        text_draw(flags | 0x200, STR(0x151), &pos, 0);
                        break;
                    case 3:
                        text_draw(flags | 0x200, STR(0x155), &pos, 0);
                        break;
                    default:
                        sprintf(buf, STR(0x159), i);
                        text_draw(flags | 0x200, buf, &pos, 0);
                        break;
                    }
                    if (cat != 0 && cat != 6) {
                        side_pos(1, (NJS_POINT2 *)&pos, 56.0f, row->y);
                        v = (Uint16)e->unk_04;
                        if (v < 100) {
                            sprintf(buf, STR(0x15E), e->score, v);
                        } else {
                            sprintf(buf, STR(0x166), e->score, v);
                        }
                    } else {
                        side_pos(1, (NJS_POINT2 *)&pos, 16.0f, row->y);
                        sprintf(buf, STR(0x16C), e->score);
                    }
                    f = flags | 0x200;
                    text_draw(f, buf, &pos, 0);
                    side_pos(1, (NJS_POINT2 *)&pos, 56.0f, row->y);
                    if (e->unk_08 != 0xFF) {
                        text_draw(f, DAT_8c115724[e->unk_08], &pos, 0);
                    }
                    side_pos(1, (NJS_POINT2 *)&pos, 128.0f, row->y);
                    buf[0] = e->name[0];
                    buf[1] = e->name[1];
                    buf[2] = e->name[2];
                    buf[3] = 0;
                    text_draw(f, buf, &pos, 0);
                    side_pos(1, (NJS_POINT2 *)&pos, 220.0f, row->y);
                    sprintf(buf, STR(0x16F), e->unk_0c, e->unk_0d, e->unk_0e);
                    flags |= 0x202;
                    text_draw(flags, buf, &pos, 0);
                }
            }
        }
    }
    if (w->turn != 1 && w->turn != 3) {
        q[3].z = 1.0017f;
        q[2].z = 1.0017f;
        q[1].z = 1.0017f;
        q[0].z = 1.0017f;
        q[1].col = 0xFFFFFF;
        q[0].col = 0xFFFFFF;
        q[3].col = 0x7FFFFFFF;
        q[2].col = 0x7FFFFFFF;
        if (w->turn == 0) {
            side_pos(1, (NJS_POINT2 *)&q[0], -240.0f, w->panel - 70.0f);
            side_pos(1, (NJS_POINT2 *)&q[1], 240.0f, w->panel - 70.0f);
            side_pos(1, (NJS_POINT2 *)&q[2], -240.0f, w->panel);
            side_pos(1, (NJS_POINT2 *)&q[3], 240.0f, w->panel);
        } else if (w->turn == 2) {
            side_pos(1, (NJS_POINT2 *)&q[0], 240.0f, w->panel + 70.0f);
            side_pos(1, (NJS_POINT2 *)&q[1], -240.0f, w->panel + 70.0f);
            side_pos(1, (NJS_POINT2 *)&q[2], 240.0f, w->panel);
            side_pos(1, (NJS_POINT2 *)&q[3], -240.0f, w->panel);
        }
        draw_blend(0x1000000);
        njDrawPolygon(q, 4, 1);
    }
}
