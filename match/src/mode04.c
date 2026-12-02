/* mode04.c: mode 4, the ranking scene's start (mode04.h): the scene's set (its mode from the backup, unless the game's
   own flags set it), the bank RANKING, the camera, the view (rank_view_make), and the scene's task (the ranking's update
   8C0D3308, its draw 8C0D2188, work 0x21C) with its two rows of 21 (rank_rows.h) set to 0 and placed from -268 on,
   then the fade from black over 60 frames. */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "camera.h"
#include "rank_scene.h"
#include "rank_rows.h"
#include "mode04.h"

extern Uint8 DAT_8c174e0c;              /* a flag the game sets when the scene comes up (not 0: the set is kept) */
extern Uint8 DAT_8c174e08;              /* a flag (not 0: the scene's task shows the game's mode) */
extern Uint8 DAT_8c174e18;              /* the scene's set (the demo's number, or 1) */
extern Uint8 DAT_8c174e44;              /* a count the set is taken from (mod 3) */
extern Uint8 DAT_8c1e4057;              /* the backup's byte 0x13: 3 is the demo's game */
extern Uint8 DAT_8c1e7d3c;              /* stage_state_q +0x18 */
extern void rank_board_update(void *work);   /* 8C0D3308: the ranking's task update (rank_board_update.c) */
extern void rank_board_draw(void *work);   /* 8C0D2188: the ranking's task draw (rank_board_draw.c) */
extern Sint32 __l_mods(Sint32 a, Sint32 b);     /* 8C078228: the compiler's signed remainder */
extern void fade_set(Uint32 a, Uint32 r, Uint32 g, Uint32 b);   /* 8C07A3FC: the fade's colour at once */
extern Sint32 fade_start(Uint32 c0, Uint32 c1, Uint32 c2, Uint32 c3, Uint32 frames);   /* 8C07A788 */

/* 8C0D3CFC: mode 4 starts. Unless DAT_8c174e0c is set, the scene's set (DAT_8c174e18) is the demo's game number from
   the backup (1 when attract runs with no DAT_8c174e08, a count mod 3 otherwise), or the backup's own; the stage's
   byte 0x18 is cleared. Then the RANKING bank, the camera, the view, and the task: its state byte at 0x210 is whether
   a game is set (DAT_8c174e08 or DAT_8c174e0c), the set and flags at 0x200 to 0x218 are cleared, each row of the two
   groups of 21 is 0 at its place from -268 (24 apart, 60 more after the first), and the task's state word at 0x1FA is 3.
   DAT_8c174e08 is cleared and the fade from black runs over 60 frames. Returns 0. */
Uint32 mode04_handler(void)
{
    Uint8 *w;
    RankRow *rows;
    Sint32 k;
    Sint32 i;
    Float y;
    Uint8 on;

    if (DAT_8c174e0c == 0) {
        DAT_8c1e7d3c = 0;
        if (DAT_8c1e4057 == 3) {
            if (g_attract_q == 0) {
                DAT_8c174e18 = 1;
            } else if (DAT_8c174e08 == 0) {
                DAT_8c174e18 = __l_mods(DAT_8c174e44, 3);
            } else {
                DAT_8c174e18 = 1;
            }
        } else {
            DAT_8c174e18 = DAT_8c1e4057;
        }
    }
    rank_bank_load(0);
    stage_cam_create_q(0);
    rank_view_make();
    w = task_create(rank_board_update, rank_board_draw, 0x21C, 0);
    if (w != 0) {
        *(Uint8 *)(w + 0x214) = DAT_8c1e4057 == 3;
        on = (DAT_8c174e08 != 0) || (DAT_8c174e0c != 0);
        *(Uint8 *)(w + 0x210) = on;
        *(Uint16 *)(w + 0x212) = 0;
        *(Uint8 *)(w + 0x218) = 0;
        *(Uint16 *)(w + 0x202) = DAT_8c174e18;
        *(Uint16 *)(w + 0x200) = DAT_8c174e18;
        *(Uint16 *)(w + 0x206) = 0;
        *(Uint16 *)(w + 0x1F8) = 0;
        *(Uint16 *)(w + 0x216) = 0;
        for (k = 0; k < 2; k++) {
            rows = (RankRow *)(w + 0xFC * k);
            y = -268.0f;
            for (i = 0; i < RANK_ROWS; i++) {
                rows[i].state = 0;
                rows[i].y = y;
                rows[i].slide = 0;
                rows[i].alpha = 0;
                y = y + 24.0f;
                if (i == 0) {
                    y = y + 60.0f;
                }
            }
        }
        *(Uint16 *)(w + 0x1FA) = 3;
    }
    DAT_8c174e08 = 0;
    fade_set(0xFF, 0, 0, 0);
    fade_start(0, 0, 0, 0, 60);
    return 0;
}
