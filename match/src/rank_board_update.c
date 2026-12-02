/* rank_board_update.c: the update of the ranking task (rank_board_update.h; its draw is rank_board_draw.c, made by mode04_handler).
   Phase 0 makes the timeout task and goes to 2 (or straight to 2); 1 waits (3600 frames or a press); 2 sets the first page (the
   totals, the demo's difficulty); 3 slides the bar over the two lists and shows the next page; 4 waits for a choice (the pads change
   the chapter or the difficulty and start the page again, or any press ends the scene); 5 and a leaving scene go to g_mode when
   the fade is over. */
#include "sdk.h"
#include "game.h"
#include "screen.h"
#include "backup.h"
#include "rank_rows.h"
#include "rank_timeout.h"
#include "rank_board_update.h"

extern Uint8 DAT_8c174e18;              /* the difficulty setting in force */
extern Uint8 DAT_8c1e7d3c;              /* stage_state_q +0x18 */

/* 8C0D3308: the ranking's update (see the top of the file) */
void rank_board_update(RankBoardUpd *w)
{
    Uint16 side;
    Uint32 p1;
    Uint32 p2;
    Sint16 c;

    switch (w->phase) {
    case 0:
        if (DAT_8c174e0c == 0) {
            w->phase = 2;
        } else {
            DAT_8c174e0c = 0;
            rank_timeout_make();
            w->phase++;
        }
        break;
    case 1:
        w->intro++;
        if (w->intro > 0xE10 || (pad1_q[0]->pressed & 0x3070F) != 0 || (pad1_q[1]->pressed & 0x3070F) != 0) {
            w->phase = 2;
        }
        break;
    case 2:
        w->phase++;
        if (DAT_8c1e7d3c != 0) {
            w->cat[0] = 6;
        } else {
            w->cat[0] = 0;
        }
        w->cat[1] = -1;
        w->set[0] = w->set[1] = DAT_8c174e18;
        w->which = 0;
        w->turn = 0;
        w->panel = -320.0f;
        break;
    case 3:
        if (w->cat[0] >= 0) {
            rank_rows_slide(w->rows[0]);
        }
        if (w->cat[1] >= 0) {
            rank_rows_slide(w->rows[1]);
        }
        if (w->turn == 0) {
            if (w->cat[0] >= 0) {
                rank_rows_near(w->panel - 40.0f, -70.0f, w->rows[0]);
            }
            if (w->cat[1] >= 0) {
                rank_rows_near(w->panel + 40.0f, -70.0f, w->rows[1]);
            }
            w->panel = w->panel + 12.0f;
            if (w->panel > 390.0f) {
                w->turn++;
                w->wait = 300;
                w->which = (w->which + 1) & 1;
                if (g_attract_q == 0 || w->shown != 0) {
                    w->count = 0;
                    w->phase++;
                } else {
                    w->cat[w->which] += 2;
                    if (w->cat[w->which] >= 12) {
                        w->cat[w->which] = -1;
                        if (w->cat[0] == -1 && w->cat[1] == -1) {
                            fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 60);
                            w->phase = 5;
                        }
                    }
                }
            }
        } else if (w->turn == 1) {
            if (w->shown == 0 && (pad1_q[0]->pressed & 0xF7) != 0) {
                w->shown = 1;
                w->count = 0;
                w->phase = 4;
            } else {
                w->wait--;
                if (w->wait <= 0) {
                    w->turn++;
                    w->panel = 320.0f;
                }
            }
        } else if (w->turn == 2) {
            if (w->cat[0] >= 0) {
                rank_rows_near(w->panel - 40.0f, 70.0f, w->rows[0]);
            }
            if (w->cat[1] >= 0) {
                rank_rows_near(w->panel + 40.0f, 70.0f, w->rows[1]);
            }
            w->panel = w->panel - 12.0f;
            if (w->panel < -390.0f) {
                w->turn++;
                w->wait = 300;
                w->which = (w->which + 1) & 1;
                if (g_attract_q == 0 || w->shown != 0) {
                    w->count = 0;
                    w->phase++;
                } else {
                    w->cat[w->which] += 2;
                    if (w->cat[w->which] >= 12) {
                        w->cat[w->which] = -1;
                        if (w->cat[0] == -1 && w->cat[1] == -1) {
                            fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 60);
                            w->phase = 5;
                        }
                    }
                }
            }
        } else if (w->turn == 3) {
            if (w->shown == 0 && (pad1_q[0]->pressed & 0xF7) != 0) {
                w->shown = 1;
                w->count = 0;
                w->phase = 4;
            } else {
                w->wait--;
                if (w->wait <= 0) {
                    w->turn = 0;
                    w->panel = -320.0f;
                }
            }
        }
    case 4:
        if (w->hold == 0) {
            side = (w->which - 1) & 1;
            if ((pad1_q[0]->pressed & 0x3070F) != 0 || (pad1_q[1]->pressed & 0x3070F) != 0
                || (w->shown != 0 && (w->idle++, w->idle > 0x708))) {
                fade_start(0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000, 60);
                w->hold = 1;
                return;
            }
            if (w->phase == 4) {
                if (w->cat[0] >= 0) {
                    rank_rows_slide(w->rows[0]);
                }
                if (w->cat[1] >= 0) {
                    rank_rows_slide(w->rows[1]);
                }
                p1 = pad1_q[0]->pressed;
                p2 = pad1_q[1]->pressed;
                if ((p1 & 0x10) != 0 || (p2 & 0x10) != 0) {
                    c = w->cat[side];
                    if (c > 0) {
                        w->cat[w->which] = c - 1;
                    } else {
                        w->cat[w->which] = 11;
                    }
                    w->set[w->which] = DAT_8c174e18;
                    w->wait = 10;
                    w->phase = 3;
                    rank_rows_reset(w->rows[0]);
                    rank_rows_reset(w->rows[1]);
                    w->idle = 0;
                } else if ((p1 & 0x27) != 0 || (p2 & 0x27) != 0) {
                    c = w->cat[side];
                    if (c < 11) {
                        w->cat[w->which] = c + 1;
                    } else {
                        w->cat[w->which] = 0;
                    }
                    w->set[w->which] = DAT_8c174e18;
                    w->wait = 10;
                    w->phase = 3;
                    rank_rows_reset(w->rows[0]);
                    rank_rows_reset(w->rows[1]);
                    w->idle = 0;
                } else if (w->demo != 0) {
                    if ((backup.unk_13 == 3 && (p1 & 0x40) != 0) || (p2 & 0x40) != 0) {
                        if (DAT_8c174e18 != 0) {
                            DAT_8c174e18 = DAT_8c174e18 - 1;
                        } else {
                            DAT_8c174e18 = 2;
                        }
                        w->cat[w->which] = w->cat[side];
                        w->set[w->which] = DAT_8c174e18;
                        w->wait = 10;
                        w->phase = 3;
                        rank_rows_reset(w->rows[0]);
                        rank_rows_reset(w->rows[1]);
                        w->idle = 0;
                    } else if ((backup.unk_13 == 3 && (p1 & 0x80) != 0) || (p2 & 0x80) != 0) {
                        if (DAT_8c174e18 < 2) {
                            DAT_8c174e18 = DAT_8c174e18 + 1;
                        } else {
                            DAT_8c174e18 = 0;
                        }
                        w->cat[w->which] = w->cat[side];
                        w->set[w->which] = DAT_8c174e18;
                        w->wait = 10;
                        w->phase = 3;
                        rank_rows_reset(w->rows[0]);
                        rank_rows_reset(w->rows[1]);
                        w->idle = 0;
                    }
                }
            }
        }
        break;
    case 5:
        if (fade_busy == 0) {
            if (g_attract_q == 0) {
                g_mode = 2;
            } else if (credit_info.Player[0].Status == 2 || credit_info.Player[1].Status == 2) {
                g_mode = 2;
            } else {
                g_mode = 3;
            }
        }
    }
    if (w->hold != 0 && fade_busy == 0) {
        if (g_attract_q == 0) {
            g_mode = 2;
        } else if (credit_info.Player[0].Status == 2 || credit_info.Player[1].Status == 2) {
            g_mode = 2;
        } else {
            g_mode = 3;
        }
    }
}
