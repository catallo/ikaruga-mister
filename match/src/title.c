/* title.c: the title scene: its task (a draw routine only) and the menu it runs, with the operator's pages
   (book-keeping, config, CRT test, sound test); then a few routines of the players' state (the score and its
   extends, which players are in). The title screen itself and the menu's stack and cursor are the routines
   just before 8C0810D8, another file's. */
#include "sdk.h"
#include "task.h"
#include "screen.h"
#include "main.h"
#include "game.h"
#include "sound.h"
#include "sprite.h"
#include "text.h"
#include "title.h"

/* sscanf (8C074D0C, <stdio.h>'s prototype): so Sega's library names it, but it is sprintf (its _fmtout writes) */
Sint32 buIsReady(Sint32 drive);
Sint32 FUN_8c07fbac(void);                  /* the backup's settings into the game's (difficulty, stock, extend, sound) */
void FUN_8c07fe28(Uint8 a);
void FUN_8c07f670(const char *dir, Sint32 bank, void *files);   /* loads a directory's files into a bank */
Uint8 FUN_8c07f6a8(Sint32 bank);            /* the bank's state: 0 loaded */
void FUN_8c07fe10(void);                    /* the pads' repeat (DAT_8c1e7d0c) */
void FUN_8c080c34(TitleWork *w);            /* the fade towards w->fade */
void FUN_8c080e4c(TitleWork *w);            /* menu state 0: the title screen */
void FUN_8c080cf8(TitleWork *w);            /* pushes the menu's cursor and state */
void FUN_8c080d20(TitleWork *w);            /* pops them */
void FUN_8c080d48(TitleWork *w, Uint8 lo, Uint8 hi);    /* up and down move the cursor from lo to hi */
void FUN_8c080af4(void);                    /* the menu's stack emptied, cursor and state 0 */
void FUN_8c080dc8(void);                    /* a new game's state */
void FUN_8c080a74(Uint8 pl);                /* the player who pressed starts */
void FUN_8c080fd8(Sint32 pl);               /* a player joins */
extern Sint32 DAT_8c0dffc8[];               /* the files of the TITLE directory for FUN_8c07f670 */
extern SndTestFile DAT_8c0dea34, DAT_8c0dea68, DAT_8c0deaf0, DAT_8c0deba8, DAT_8c0dec10, DAT_8c0dec8c,
    DAT_8c0decd0, DAT_8c0ded18;             /* with the sounds' names (sound_names.tsv) */

char *extend_names[4] = { TSTR(0x000), TSTR(0x051), TSTR(0x058), TSTR(0x05F) };     /* NONE, TYPE 1-3 */
char *title_menu_items[8] = {               /* ARCADE, PRACTICE, RANKING, BOOK KEEPING, CONFIG, CRT TEST,
                                               SOUND TEST, EXIT */
    TSTR(0x0B3), TSTR(0x0BA), TSTR(0x0C3), TSTR(0x0CB), TSTR(0x0D8), TSTR(0x0DF), TSTR(0x0E8), TSTR(0x0F3),
};
char *config_items[10] = {                  /* SCREEN MODE, SOUND, DIFFICULTY, EXTEND, PLAYER STOCK, PLAYER
                                               CONTROL, SHOT, CHANGE, POWER RELEASE, EXIT */
    TSTR(0x103), TSTR(0x10F), TSTR(0x115), TSTR(0x120), TSTR(0x127), TSTR(0x134), TSTR(0x143), TSTR(0x14F),
    TSTR(0x15D), TSTR(0x0F3),
};
char *screen_names[2] = { TSTR(0x172), TSTR(0x06B) };          /* ROTATE, NORMAL */
char *stereo_names[2] = { TSTR(0x179), TSTR(0x17E) };          /* MONO, STEREO */
char *control_names[2] = { TSTR(0x06B), TSTR(0x172) };         /* NORMAL, ROTATE */
char *button_names[9] = {                   /* A, B, C, X, Y, Z, L, R, S+C */
    TSTR(0x185), TSTR(0x187), TSTR(0x189), TSTR(0x18B), TSTR(0x18D), TSTR(0x18F), TSTR(0x191), TSTR(0x193),
    TSTR(0x195),
};
char *bookkeeping_items[27] = {             /* NUMBER OF GAMES, PLAY TIME, AVERAGE, LONGEST and SHORTEST PLAY
                                               TIME, the histogram's title, its 20 minutes and "over 20" */
    TSTR(0x19C), TSTR(0x1AC), TSTR(0x1B6), TSTR(0x1C8), TSTR(0x1DA), TSTR(0x1ED), TSTR(0x209), TSTR(0x219),
    TSTR(0x229), TSTR(0x239), TSTR(0x249), TSTR(0x259), TSTR(0x269), TSTR(0x279), TSTR(0x289), TSTR(0x299),
    TSTR(0x2A9), TSTR(0x2B9), TSTR(0x2C9), TSTR(0x2D9), TSTR(0x2E9), TSTR(0x2F9), TSTR(0x309), TSTR(0x319),
    TSTR(0x329), TSTR(0x339), TSTR(0x349),
};
char *snd_test_items[3] = { TSTR(0x375), TSTR(0x37A), TSTR(0x37F) };     /* FILE, MIDI, OS */
SndTestFile *snd_test_files[8] = {          /* SFX_DEFAULT, SFX_MDSEL, SFX_ST01-ST05, SFX_ST05B */
    &DAT_8c0dea34, &DAT_8c0dea68, &DAT_8c0deaf0, &DAT_8c0deba8, &DAT_8c0dec10, &DAT_8c0dec8c, &DAT_8c0decd0,
    &DAT_8c0ded18,
};

#define menu DAT_8c1e7d14
#define backup DAT_8c1e4044
#define pad_rep DAT_8c1e7d0c
#define PRESSED (pad1_q[0]->pressed | pad1_q[1]->pressed)
/* a player's NLA_CREDIT_FLAG: an enum, which the game's compiler made 4 bytes and ours makes 1 */
#define CREDIT_STATUS(pl) (*(Sint32 *)&credit_info.Player[pl].Status)

/* 8C0810D8: menu state 1, the menu: ARCADE (to the mode select), PRACTICE (a stage, left and right choose
   it), RANKING, the operator's four pages, EXIT (back to the title screen and the attract) */
void title_menu(TitleWork *w)
{
    char buf[8];
    NJS_POINT3 p;
    Uint32 b, i;
    Float x, y;

    if (menu.cursor == 7 && (PRESSED & 7) != 0) {
        g_attract_q = 1;
        w->fade = 0;
        snd_shot_play(0, 1);
        FUN_8c080d20(w);
        return;
    }
    buIsReady(0);
    switch (menu.cursor) {
    case 0:
        b = pad1_q[0]->pressed & 0xF;
        if (b != 0 || (pad1_q[1]->pressed & 0xF) != 0) {
            FUN_8c080dc8();
            FUN_8c080a74(b == 0);
            w->next_mode = 5;
            stage_state_q.part = 0;
            snd_midi_play(0, 0xB);
            FUN_8c080af4();
            FUN_8c080cf8(w);
            menu.state = 6;
            return;
        }
        break;
    case 1:
        if ((pad_rep[0] | pad_rep[1]) & PAD_RIGHT) {
            w->stage++;
            if (w->stage > 4) w->stage = 0;
        } else if ((pad_rep[0] | pad_rep[1]) & PAD_LEFT) {
            if (w->stage != 0) w->stage--;
            else w->stage = 4;
        }
        b = pad1_q[0]->pressed & 0xF;
        if (b != 0 || (pad1_q[1]->pressed & 0xF) != 0) {
            DAT_8c174e20 = 1;
            FUN_8c080dc8();
            FUN_8c080a74(b == 0);
            w->next_mode = w->stage + 6;
            stage_state_q.part = w->stage_part;
            snd_midi_play(0, 0xB);
            FUN_8c080cf8(w);
            menu.state = 6;
            return;
        }
        break;
    case 2:
        if ((PRESSED & 7) != 0) {
            DAT_8c174e08 = 1;
            w->next_mode = 4;
            stage_state_q.part = 0;
            snd_midi_play(0, 0xB);
            FUN_8c080cf8(w);
            menu.state = 6;
            return;
        }
        break;
    case 3:
        if ((PRESSED & 7) != 0) {
            FUN_8c080cf8(w);
            menu.cursor = 0;
            menu.state = 2;
            snd_midi_play(0, 0xB);
            return;
        }
        break;
    case 4:
        if ((PRESSED & 7) != 0) {
            FUN_8c080cf8(w);
            menu.cursor = 0;
            menu.state = 3;
            snd_midi_play(0, 0xB);
            return;
        }
        break;
    case 5:
        if ((PRESSED & 7) != 0) {
            FUN_8c080cf8(w);
            menu.cursor = 0;
            menu.state = 4;
            w->fade = 0xFF;
            snd_midi_play(0, 0xB);
            return;
        }
        break;
    case 6:
        if ((PRESSED & 7) != 0) {
            FUN_8c080cf8(w);
            menu.cursor = 0;
            menu.state = 5;
            snd_midi_play(0, 0xB);
            return;
        }
        break;
    }
    FUN_8c080d48(w, 0, 7);
    x = -100.0f;
    y = -80.0f;
    p.z = 1.0019f;
    for (i = 0; i < 8; i++) {
        side_pos(1, (NJS_POINT2 *)&p, x, y);
        text_draw(0x4000400, title_menu_items[i], (SpritePos *)&p, 0);
        if (i == 1) {
            side_pos(1, (NJS_POINT2 *)&p, 180.0f, y);
            sscanf(buf, TSTR(0x0F8), w->stage + 1);                         /* "STAGE %d" */
            text_draw(0x4000600, buf, (SpritePos *)&p, 0);
        }
        y += 20.0f;
    }
    side_pos(1, (NJS_POINT2 *)&p, x - 16.0f, (Float)(menu.cursor * 20) + -80.0f);
    text_draw(0x4000400, TSTR(0x101), (SpritePos *)&p, 0);                  /* ">" */
}

/* 8C081548: left and right step a setting through 0 to max, round */
void option_step(Uint8 *v, Uint8 max)
{
    Uint32 b;

    b = PRESSED;
    if (b & PAD_LEFT) {
        if (*v != 0) *v -= 1;
        else *v = max;
    } else if (b & PAD_RIGHT) {
        if (*v < max) *v += 1;
        else *v = 0;
    }
}

/* 8C08159C: menu state 3, the config: the screen, the sound, the difficulty, the extends, the ships, the
   controls and the three buttons, kept in the backup's settings */
void title_config(TitleWork *w)
{
    char buf[8];
    NJS_POINT3 p;
    Uint32 b, i;
    Float x, y;

    switch (menu.cursor) {
    case 0:
        if (PRESSED & (PAD_LEFT | PAD_RIGHT)) backup.screen ^= 1;
        break;
    case 1:
        if (PRESSED & (PAD_LEFT | PAD_RIGHT)) backup.stereo ^= 1;
        break;
    case 2:
        b = PRESSED;
        if (b & PAD_RIGHT) {
            backup.difficulty++;
            if (backup.difficulty == 4) backup.difficulty = 0;
        } else if (b & PAD_LEFT) {
            if (backup.difficulty == 0) backup.difficulty = 3;
            else backup.difficulty--;
        }
        break;
    case 3:
        b = PRESSED;
        if (b & PAD_LEFT) {
            if (backup.extend != 0) backup.extend--;
            else backup.extend = 3;
        } else if (b & PAD_RIGHT) {
            backup.extend++;
            if (backup.extend == 4) backup.extend = 0;
        }
        break;
    case 4:
        b = PRESSED;
        if (b & PAD_RIGHT) {
            if (backup.stock == 9) backup.stock = 1;
            else backup.stock++;
        } else if (b & PAD_LEFT) {
            if (backup.stock == 1) backup.stock = 9;
            else backup.stock--;
        }
        break;
    case 5:
        if (PRESSED & (PAD_LEFT | PAD_RIGHT)) backup.control ^= 1;
        break;
    case 6:
        option_step(&backup.buttons[0], 7);
        break;
    case 7:
        option_step(&backup.buttons[1], 7);
        break;
    case 8:
        option_step(&backup.buttons[2], 8);
        break;
    case 9:
        if ((PRESSED & 7) != 0) {
            snd_shot_play(0, 1);
            FUN_8c080d20(w);
            return;
        }
        break;
    }
    FUN_8c080d48(w, 0, 9);
    x = -200.0f;
    y = -100.0f;
    p.z = 1.0019f;
    for (i = 0; i < 10; i++) {
        side_pos(1, (NJS_POINT2 *)&p, x, y);
        text_draw(0x4000400, config_items[i], (SpritePos *)&p, 0);
        side_pos(1, (NJS_POINT2 *)&p, 216.0f, y);
        switch (i) {
        case 0: text_draw(0x4000600, screen_names[backup.screen], (SpritePos *)&p, 0); break;
        case 1: text_draw(0x4000600, stereo_names[backup.stereo], (SpritePos *)&p, 0); break;
        case 2: text_draw(0x4000600, DAT_8c0de740[backup.difficulty], (SpritePos *)&p, 0); break;
        case 3: text_draw(0x4000600, extend_names[backup.extend], (SpritePos *)&p, 0); break;
        case 4:
            sscanf(buf, TSTR(0x199), backup.stock);                         /* "%d" */
            text_draw(0x4000600, buf, (SpritePos *)&p, 0);
            break;
        case 5: text_draw(0x4000600, control_names[backup.control], (SpritePos *)&p, 0); break;
        case 6: text_draw(0x4000600, button_names[backup.buttons[0]], (SpritePos *)&p, 0); break;
        case 7: text_draw(0x4000600, button_names[backup.buttons[1]], (SpritePos *)&p, 0); break;
        case 8: text_draw(0x4000600, button_names[backup.buttons[2]], (SpritePos *)&p, 0); break;
        }
        y += 20.0f;
    }
    side_pos(1, (NJS_POINT2 *)&p, x - 16.0f, (Float)(menu.cursor * 20) + -100.0f);
    text_draw(0x4000400, TSTR(0x101), (SpritePos *)&p, 0);                  /* ">" */
    FUN_8c07fbac();
}

/* 8C081B70: seconds into days, hours, minutes and seconds */
void time_split(Uint32 t, Uint32 *d, Uint32 *h, Uint32 *m, Uint32 *s)
{
    *d = t / 86400;
    t %= 86400;
    *h = t / 3600;
    t %= 3600;
    *m = t / 60;
    *s = t % 60;
}

/* 8C081BF4: menu state 2, the book-keeping: the games, the play times, and how many games lasted each minute */
void title_bookkeeping(TitleWork *w)
{
    Uint32 s, m, h, d;
    char hist[12];
    char buf[16];
    NJS_POINT3 p;
    Uint32 i, t;
    Float y;

    y = -270.0f;
    p.z = 1.0019f;
    for (i = 0; i < 27; i++) {
        side_pos(1, (NJS_POINT2 *)&p, -208.0f, y);
        text_draw(0x4000400, bookkeeping_items[i], (SpritePos *)&p, 0);
        if (i <= 4) {
            if (i == 0) {
                sscanf(buf, TSTR(0x199), backup.games);                     /* "%d" */
            } else if (i == 1) {
                time_split(backup.play_time, &d, &h, &m, &s);
                sscanf(buf, TSTR(0x359), d, h, m, s);                       /* "%dd% 2dh% 2dm% 2ds" */
            } else {
                if (i == 2) {
                    if (backup.games != 0) t = 0;
                    else t = backup.total / backup.games;
                } else if (i == 3) {
                    t = backup.longest;
                } else if (i == 4) {
                    t = backup.shortest;
                    if (t == -1) t = 0;
                }
                time_split(t, &d, &h, &m, &s);
                sscanf(buf, TSTR(0x36C), m, s);                             /* "%dm% 2ds" */
            }
            side_pos(1, (NJS_POINT2 *)&p, 208.0f, y);
            text_draw(0x4000600, buf, (SpritePos *)&p, 0);
        } else if (i >= 6) {
            sscanf(hist, TSTR(0x199), backup.histogram[i - 6]);             /* "%d" */
            side_pos(1, (NJS_POINT2 *)&p, 208.0f, y);
            text_draw(0x4000600, hist, (SpritePos *)&p, 0);
        }
        y += 20.0f;
    }
}

/* 8C081E38: a rectangle of one colour on the screen (between njDrawPolygon2DExStart and End) */
void crt_quad(Uint32 col, Float x, Float y, Float w, Float h)
{
    NJS_POLYGON_VTX v[4];

    v[0].x = x;
    v[0].y = y;
    v[0].z = 1.0019f;
    v[0].col = col;
    v[1].x = x;
    v[1].y = y + h;
    v[1].z = 1.0019f;
    v[1].col = col;
    v[2].x = x + w;
    v[2].y = y;
    v[2].z = 1.0019f;
    v[2].col = col;
    v[3].x = x + w;
    v[3].y = y + h;
    v[3].z = 1.0019f;
    v[3].col = col;
    njDrawPolygon2DExSetData(v, 4);
}

/* 8C081EA8: menu state 4, the CRT test: four rows of 16 steps, white, red, green and blue */
void title_crt(TitleWork *w)
{
    Uint32 i, j, col;
    Uint8 c;
    Float x, y;

    draw_blend(0);
    njDrawPolygon2DExStart(0);
    for (i = 0; i < 4; i++) {
        y = (Float)((i + 1) * 80);
        x = 64.0f;
        for (j = 0; j < 16; j++) {
            c = (j + 1) * 16 - 1;
            switch (i) {
            case 0: col = c << 16 | 0xFF000000 | c << 8 | c; break;
            case 1: col = c << 16 | 0xFF000000; break;
            case 2: col = c << 8 | 0xFF000000; break;
            case 3: col = c | 0xFF000000; break;
            }
            crt_quad(col, x, y, 32.0f, 64.0f);
            x += 32.0f;
        }
    }
    njDrawPolygon2DExEnd();
}

/* 8C081F94: menu state 5, the sound test: a bank file (loaded when chosen), then its MIDI sounds and one-shots
   played with a button; button 0x400 of player 1 stops them */
void title_sound(TitleWork *w)
{
    NJS_POINT3 p;
    SndTestFile *f;
    Uint32 i, n;
    Float x, y;

    if (menu.cursor == 0) {
        if ((pad_rep[0] | pad_rep[1]) & PAD_LEFT) {
            if (w->snd_file != 0) w->snd_file--;
            else w->snd_file = 7;
        } else if ((pad_rep[0] | pad_rep[1]) & PAD_RIGHT) {
            if (w->snd_file < 7) w->snd_file++;
            else w->snd_file = 0;
        } else if ((PRESSED & 7) != 0) {
            if (w->snd_file != 0)
                sfx_bank_load_q(snd_test_files[w->snd_file]->name, snd_test_files[w->snd_file]->bank);
            w->snd_shot = 0;
            w->snd_midi = 0;
            menu.cursor++;
            f = snd_test_files[w->snd_file];
            goto draw;
        }
    } else if (pad1_q[0]->pressed & 0x400) {
        snd_stop_all();
    } else {
        FUN_8c080d48(w, 1, 2);
    }
    f = snd_test_files[w->snd_file];
    if (menu.cursor == 1) {
        if ((pad_rep[0] | pad_rep[1]) & PAD_LEFT) {
            if (w->snd_midi != 0) w->snd_midi--;
            else w->snd_midi = f->nmidi - 1;
        } else if ((pad_rep[0] | pad_rep[1]) & PAD_RIGHT) {
            if (w->snd_midi < f->nmidi - 1) w->snd_midi++;
            else w->snd_midi = 0;
        } else if ((PRESSED & 7) != 0) {
            snd_midi_play(0, f->bank << 8 | w->snd_midi);
        }
    } else if (menu.cursor == 2) {
        if ((pad_rep[0] | pad_rep[1]) & PAD_LEFT) {
            if (w->snd_shot != 0) w->snd_shot--;
            else w->snd_shot = f->nshot - 1;
        } else if ((pad_rep[0] | pad_rep[1]) & PAD_RIGHT) {
            if (w->snd_shot < f->nshot - 1) w->snd_shot++;
            else w->snd_shot = 0;
        } else if ((PRESSED & 7) != 0) {
            snd_shot_play(0, f->bank << 8 | w->snd_shot);
        }
    }
draw:
    x = -168.0f;
    y = -60.0f;
    p.z = 1.0019f;
    if (menu.cursor == 0) n = 1;
    else n = 3;
    for (i = 0; i < n; i++) {
        side_pos(1, (NJS_POINT2 *)&p, x, y);
        text_draw(0x4000400, snd_test_items[i], (SpritePos *)&p, 0);
        side_pos(1, (NJS_POINT2 *)&p, -152.0f, y + 20.0f);
        if (i == 0) text_draw(0x4000400, f->name, (SpritePos *)&p, 0);
        else if (i == 1) text_draw(0x4000400, f->midi_names[w->snd_midi], (SpritePos *)&p, 0);
        else if (i == 2) text_draw(0x4000400, f->shot_names[w->snd_shot], (SpritePos *)&p, 0);
        y += 40.0f;
    }
    side_pos(1, (NJS_POINT2 *)&p, x - 16.0f, (Float)(menu.cursor * 40) + -60.0f);
    text_draw(0x4000400, TSTR(0x101), (SpritePos *)&p, 0);                  /* ">" */
}

/* 8C08231C: the title task's draw routine: waits for bank 2, plays the "may start" sound once a player has a
   credit, the fade, then the menu's state */
void title_draw(TitleWork *w)
{
    if (w->loaded == 0) w->loaded = FUN_8c07f6a8(2) == 0;
    if (w->coin_sound == 0 && (CREDIT_STATUS(0) == 2 || CREDIT_STATUS(1) == 2)) {
        w->coin_sound = 1;
        snd_midi_play(0, 0x2C);
    }
    FUN_8c07fe10();
    w->frames++;
    FUN_8c080c34(w);
    switch (menu.state) {
    case 0: FUN_8c080e4c(w); break;
    case 1: title_menu(w); break;
    case 2: title_bookkeeping(w); break;
    case 3: title_config(w); break;
    case 4: title_crt(w); break;
    case 5: title_sound(w); break;
    case 6:
        w->fade = 0xFF;
        w->timer = 0;
        menu.state++;
        break;
    case 7:
        if (w->timer++ > 25) {
            FUN_8c080d20(w);
            g_mode = w->next_mode;
        }
        break;
    }
}

/* 8C082450: scene 2, the title: its task (a draw routine only, list 0), black at once, the TITLE files into
   bank 2. Returns 0: run the tasks */
Sint32 mode02_title(void)
{
    TitleWork *w;

    DAT_8c174e20 = 0;
    DAT_8c174e40 = 0;
    FUN_8c07fbac();
    DAT_8c174e4c = 0;
    w = task_create(0, (void (*)(void *))title_draw, sizeof(TitleWork), 0);
    if (w != 0) {
        w->loaded = 0;
        w->frames = 0;
        w->timer = 0;
        w->snd_file = 0;
        w->snd_midi = 0;
        w->snd_shot = 0;
        w->stage = 0;
        w->stage_part = 0;
        w->unk_1c = 0;
        w->fade_now = 0xFF;
        if (menu.state == 0) w->fade = 0;
        else w->fade = 0xA0;
        w->coin_sound = 0;
        fade_set(0xFF, 0, 0, 0);
    }
    FUN_8c07fe28(0);
    FUN_8c07f670(TSTR(0x1273), 2, DAT_8c0dffc8);                             /* "TITLE" */
    return 0;
}

/* 8C082514: adds to a player's score; at the next extend's score the player has a ship more (and its sound),
   and the next is set by the extend setting: 1 every 2,000,000; 2 every 5,000,000; 3 at 15,000,000, then none */
void score_add(Uint8 pl, Sint32 n)
{
    stage_state_q.score[pl] += n;
    if (stage_state_q.extend_at[pl] != -1 && stage_state_q.score[pl] >= stage_state_q.extend_at[pl]) {
        stage_state_q.lives[pl]++;
        snd_midi_play(0, 0x15);
        switch (DAT_8c174e10) {
        case 0:
            break;
        case 1:
            stage_state_q.extend_at[pl] += 2000000;
            break;
        case 2:
            stage_state_q.extend_at[pl] += 5000000;
            break;
        case 3:
            if (stage_state_q.extend_at[pl] < 15000000) stage_state_q.extend_at[pl] = 15000000;
            else stage_state_q.extend_at[pl] = -1;
            break;
        }
    }
}

/* 8C0825DC: a player's +0x06 goes up by its +0x08, unless it is 0xFF */
void players_add_06(Uint8 pl)
{
    if (stage_state_q.unk_06[pl] < 0xFF) stage_state_q.unk_06[pl] += stage_state_q.unk_08[pl];
}

/* 8C08260C: +0x26 one less */
void players_dec_26(void)
{
    stage_state_q.unk_26--;
}

/* 8C082624: keeps which players are in, and takes them out; then player 0 joins */
void players_hold(void)
{
    DAT_8c1e7d20 = DAT_8c174e4c;
    DAT_8c174e4c = 0;
    FUN_8c080fd8(0);
}

/* 8C082644: the players kept by players_hold are in again (the settings first) */
void players_restore(void)
{
    DAT_8c174e4c = DAT_8c1e7d20;
    FUN_8c07fbac();
    if (U8(DAT_8c174e4c) & 1) FUN_8c080fd8(0);
    if (U8(DAT_8c174e4c) & 2) FUN_8c080fd8(1);
}
