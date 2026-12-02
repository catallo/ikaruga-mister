/* pause.c: the pause menu: Start pauses the game for the player (pause_press), the menu's task (pause_menu) with
   its items and their text (pause_text) and its creation (pause_menu_create). NOTES.md, "The game's top level". */
#include "sdk.h"
#include "task.h"
#include "text.h"
#include "sprite.h"
#include "sound.h"
#include "backup.h"
#include "padrep.h"
#include "main.h"
#include "game.h"
#include "script.h"
#include "pause.h"

void menu_reset(void);                 /* the title menu's state reset (start.c) */
void FUN_8c080a20(void);                /* the scene after a game's end: the ranking's set-up (scene 4) */
void FUN_8c080a74(Sint32 pl);           /* a player's game ended: the operator's flag (cont.c) */
void FUN_8c07afb0(Uint32 flags);        /* draw_blend: the texture filter, fog and blending for what is drawn next */
void snd_stop_all(void);               /* sound.c: silence, at the end of a scene */
extern Uint8 DAT_8c174e20;              /* not 0: practice (the menu has Restart, the continue screen's start) */
extern char DAT_8c0e018c[];             /* the game's strings of this part: the pool, STR(off) */
extern NJS_POLYGON_VTX pause_quad[4];  /* the translucent quad behind the menu (8C0E00E8) */
#define STR(off) ((char *)DAT_8c0e018c + (off))

/* 8C08566C: the pause menu's work starts: Continue Game chosen, the menu up, no frames; the buttons' repeats
   cleared */
void pause_init(PauseWork *w)
{
    w->seen[0] = 0;
    w->seen[1] = 0;
    w->on = 1;
    w->item = 0;
    w->frames = 0;
    pad_repeat_init(0);
}

/* 8C085688: a player's Start, while the pause is for him (DAT_8c174e38 bit pl): the first press that is let go
   (its release) is marked in seen[pl]; then a press of Start in the menu gives the pause up for him */
void pause_press(Uint8 *seen, Uint32 pl)
{
    Uint8 bit = (Uint8)(1 << (pl & 0x1F));

    if ((DAT_8c174e38 & bit) != 0) {
        if (seen[pl] == 0) {
            if ((pad1_q[pl]->released & PAD_START) != 0) seen[pl] = 1;
        } else if ((pad1_q[pl]->pressed & PAD_START) != 0) {
            DAT_8c174e38 &= (Uint8)~bit;
        }
    }
}

/* 8C0856E4: a line of the menu's text: x and y in cells of 16 dots (x from the right edge), drawn with the
   screen's flags, at depth 1.0021 */
void pause_text(char *s, Float y, Float x)
{
    Float pos[3];

    pos[0] = 640.0f - x * 16.0f;
    pos[1] = y * 16.0f;
    pos[2] = 1.0021f;
    text_draw(0x4000000, s, (SpritePos *)pos, 0);
}

/* the sounds stop and the game's sound flags are cleared: the start of each way out of the pause */
#define PAUSE_SOUNDS_OFF() do { snd_stop_all(); snd_mute = 0; pause_sounds = 0; } while (0)

/* Quit (the menu's last item): the records are added, the menu's state reset, and the scene becomes 2 (the
   title) */
#define PAUSE_QUIT() do { PAUSE_SOUNDS_OFF(); backup_add_time(); backup_add_game(0); backup_add_game(1); \
        menu_reset(); FUN_8c080a20(); g_mode = 2; } while (0)

/* Restart (practice): the two players' games are added and the stage begins again (the scene that started it) */
#define PAUSE_RESTART() do { PAUSE_SOUNDS_OFF(); backup_add_game(0); backup_add_game(1); \
        if ((DAT_8c174e4c & 1) != 0) { stage_state_q.unk_02[4] = 0; FUN_8c080a74(0); } \
        if ((DAT_8c174e4c & 2) != 0) { stage_state_q.unk_02[5] = 0; FUN_8c080a74(1); } \
        g_mode = g_mode_prev; stage_state_q.section = 0; } while (0)

/* 8C085734: the pause menu's task (its draw routine): the pause ends when nobody holds it (pause_end), a
   player's Start toggles the menu, and then its items (Continue Game; Restart in practice; Quit) are chosen with
   the buttons and drawn with the arrow. While the menu is up the game's frames are not run (the task is on list 6) */
void pause_menu(PauseWork *w)
{
    Uint32 pl;
    Uint32 x;
    Uint8 pressed;

    if (DAT_8c174e4c == 0) return;
    pause_press(w->seen, 0);
    pause_press(w->seen, 1);
    if (DAT_8c174e38 == 0) {
        pause_init(w);
        pause_end = 1;
        return;
    }
    pl = DAT_8c174e38 >> 1;
    if ((pad1_q[pl]->pressed & 1) != 0) w->on ^= 1;
    if (w->on == 0) return;

    if (DAT_8c174e20 == 0) {
        if ((pad1_q[pl]->pressed & 0x30) != 0) w->item ^= 1;
        if (w->item == 0) {
            if ((pad1_q[pl]->pressed & 7) != 0) DAT_8c174e38 &= (Uint8)~(1 << (pl & 0x1F));
        } else if (w->item == 1) {
            if ((pad1_q[pl]->pressed & 7) != 0) PAUSE_QUIT();
        }
    } else {
        if ((pad1_q[pl]->pressed & 0x10) != 0) {
            if (w->item == 0) w->item = 2;
            else w->item--;
        } else if ((pad1_q[pl]->pressed & 0x20) != 0) {
            if (w->item == 2) w->item = 0;
            else w->item++;
        }
        pressed = (Uint8)(pad1_q[pl]->pressed & 7);
        if (w->item == 0) {
            if (pressed != 0) DAT_8c174e38 &= (Uint8)~(1 << (pl & 0x1F));
        } else if (w->item == 1) {
            if (pressed != 0) PAUSE_RESTART();
        } else if (w->item == 2) {
            if (pressed != 0) PAUSE_QUIT();
        }
    }

    if ((w->frames & 0x1F) < 24) {
        if ((DAT_8c174e38 & 1) != 0) pause_text(STR(0xB3), 4.0f, 15.0f);
        if ((DAT_8c174e38 & 2) != 0) pause_text(STR(0xB6), 26.0f, 15.0f);
    }
    pause_text(STR(0xB9), 7.0f, (Float)(w->item * 2 + 17));
    pause_text(STR(0xBB), 7.0f, 15.0f);
    pause_text(STR(0xCC), 7.0f, 17.0f);
    x = 19;
    if (DAT_8c174e20 != 0) {
        pause_text(STR(0xDB), 7.0f, (Float)x);
        x += 2;
    }
    pause_text(STR(0xE4), 7.0f, (Float)x);

    pause_quad[0].col = 0xB0000000;
    pause_quad[1].col = 0xB0000000;
    pause_quad[2].col = 0xB0000000;
    pause_quad[3].col = 0xB0000000;
    FUN_8c07afb0(0);
    njDrawPolygon2DExStart(1);
    njDrawPolygon2DExSetData(pause_quad, 4);
    njDrawPolygon2DExEnd();
    w->frames += 1;
}

/* 8C085B58: the pause menu's task starts (work 8 bytes, a draw routine on list 6), its level 0xFF */
void pause_menu_create(void)
{
    PauseWork *w = task_create(0, (void (*)(void *))pause_menu, sizeof(PauseWork), 6);

    if (w != 0) {
        pause_init(w);
        ((Task *)w - 1)->level = 0xFF;
    }
}
