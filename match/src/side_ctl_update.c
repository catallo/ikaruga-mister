/* side_ctl_update.c: the side controller's update (side_ctl_update.h): the two ships are taken to the glows and let go
   by it at the end of the last stage's third phase (the boss has just fallen): the camera tweens, the glows and their
   spins grow, a burst wave goes off, the strips fly, the ring of bullets fires, and the stage is cleared and faded out. */
#include "sdk.h"
#include "game.h"
#include "task.h"
#include "script.h"
#include "player_update.h"
#include "tween.h"
#include "screen.h"
#include "sound.h"
#include "stage_load.h"
#include "stage_objs_e.h"
#include "hold.h"
#include "hold_side.h"
#include "hold_init.h"
#include "hold_fx.h"
#include "hold_strip.h"
#include "spark_mat.h"
#include "side_ctl.h"
#include "side_ctl_update.h"

extern Uint32 rand16(void);                 /* 8C079530 */
extern Float rand_f(void);                  /* 8C07954C */
extern void players_dec_26(void);           /* 8C08260C */
extern Uint32 DAT_8c175098;                 /* 8C175098: the screen's state (mode11.c) */
extern Uint8 DAT_8c200e1c;                  /* 8C200E1C: set for the stage's script: the boss core's ring wave (fig8_core_update) */

/* 8C0CF994: the side controller's update. 0: at its frame 24 the camera is let go (its tweens go a long way off), each side
   is taken (hold_side_init) and the capture's numbers are set; 1: the sides follow their ships, the capture goes on by 0x28
   a frame (the ships' flags 2 from 0x7200; from 0x7800 the hum, and every other frame the glows and spins grow); 2: until
   frame 50 the same growth, spins at 0x8000 and, from 31, 0x4000; at 66 the burst waves go off and the sparks are on;
   3: the second glow shrinks, four angles are drawn every other frame, the ships' motions are set at frames 35 and 65,
   and until 255 a strip is made for each side every other frame (by the ship's second kind of shot, at a random size and
   angle); past 255 the screen fades (red, then white); 4: the fire (side_ctl_fire), the glow's alpha down, at frame 40
   the stage's flag for the core's wave, at 68 the lists are cleared and the screen is white; 5: a fade to a dark
   colour and then to white; 6: when the fade is over everything is freed and the stage's objects e are made (no more
   update). Then, while the sparks are on, each side's two sparks, each side's place, and the frame goes up. */
void side_ctl_update(void *work)
{
    SideCtlWork *w = work;
    Sint32 i;
    Sint32 kind;
    Sint32 angle;
    Float a;

    switch (w->state) {
    case 0:
        if (w->frame == 24) {
            DAT_8c1e7e90->on = 0;
            tween_int_start(0x80, &stage_state_q.flags[12], &stage_state_q.cam_ang_add[0], -0x2300, 800);
            tween_int_start(0x80, &stage_state_q.flags[13], &stage_state_q.cam_ang_add[1], -0x500, 800);
            tween_int_start(0x80, &stage_state_q.flags[14], &stage_state_q.cam_ang_add[2], 0x900, 800);
            tween_float_start(-2.5f, 0x80, &stage_state_q.flags[10], &stage_state_q.cam_pos_add[1], 800);
            hold_side_init(0, (HoldWork *)w);
            hold_side_init(1, (HoldWork *)w);
            w->spin_stop = 0;
            w->spin_offset = 1.0f;
            w->spin_decay = 0.0075f;
            w->progress = 0;
            w->frame = 0;
            w->state++;
        }
        break;
    case 1:
        hold_follow(0, (HoldWork *)w);
        hold_follow(1, (HoldWork *)w);
        w->progress += 0x28;
        if (w->progress >= 0x7200) {
            ships_q[0]->motion_flags = 2;
            ships_q[1]->motion_flags = 2;
        }
        if (w->progress >= 0x7800) {
            if (w->port == -1) {
                w->port = snd_midi_play(0, 0x106);
            }
            if ((g_frame_run & 1) != 0) {
                w->glow_scale += 0.03f;
                w->spin_offset += 0.125f;
                w->spin_decay += 0.0003125f;
                if (w->glow_alpha != 0xFF) {
                    w->glow_alpha += 15;
                }
                if (w->side[0] >= 0) {
                    hold_spin_make((HoldWork *)w, 0);
                }
                if (w->side[1] >= 0) {
                    hold_spin_make((HoldWork *)w, 1);
                }
            }
        }
        if (hold_arrived(w) == 0) {
            break;
        }
        w->frame = 0;
        w->state++;
        break;
    case 2:
        if (w->frame < 50) {
            if ((g_frame_run & 1) != 0) {
                w->glow_scale += 0.03f;
                w->spin_offset += 0.125f;
                w->spin_decay += 0.0003125f;
                if (w->side[0] >= 0) {
                    hold_spin_make((HoldWork *)w, 0);
                }
                if (w->side[1] >= 0) {
                    hold_spin_make((HoldWork *)w, 1);
                }
            }
            if (w->frame > 30) {
                if (w->side[0] >= 0) {
                    hold_spin_make((HoldWork *)w, 0);
                }
                if (w->side[1] >= 0) {
                    hold_spin_make((HoldWork *)w, 1);
                }
            }
        }
        if (w->frame > 65) {
            w->sparks = 1;
            w->glow2_scale = 2.45f;
            if (w->side[0] >= 0) {
                hold_burst_wave((HoldWork *)w, 0);
            }
            if (w->side[1] >= 0) {
                hold_burst_wave((HoldWork *)w, 1);
            }
            w->spin_stop = 1;
            w->state++;
            snd_midi_play(0, 0x101);
            w->frame = 0;
        }
        break;
    case 3:
        if (w->glow2_scale > 0.15f) {
            w->glow2_scale -= 0.15f;
        }
        if ((g_frame_run & 1) != 0) {
            w->angle[0] = rand16();
            w->angle[1] = rand16();
            w->angle[2] = rand16();
            w->angle[3] = rand16();
        }
        if (w->frame == 35) {
            ships_q[0]->motion_flags = 0;
            ships_q[0]->frame = 0.0f;
            ships_q[0]->motion = 2;
            ships_q[0]->speed = 0.5f;
        }
        if (w->frame == 65) {
            ships_q[1]->motion_flags = 0;
            ships_q[1]->frame = 0.0f;
            ships_q[1]->motion = 2;
            ships_q[1]->speed = 0.5f;
        }
        if (w->frame < 0x100) {
            if (w->frame < 0x104) {
                if (w->side[0] >= 0) {
                    if ((ships_q[0]->mode & 0x10) == 0) {
                        kind = 1;
                    } else {
                        kind = 2;
                    }
                    if ((g_frame_run & 1) == 0) {
                        a = rand_f();
                        angle = 0x7000 - (rand16() & 0x3FFF);
                        hold_strip_make(a * 0.5f + 1.25f, 0, kind, &w->pos[0].x, angle);
                    } else {
                        a = rand_f();
                        angle = (rand16() & 0x3FFF) - 0x7000;
                        hold_strip_make(a * 0.5f + 1.25f, 0, kind, &w->pos[0].x, angle);
                    }
                }
                if (w->side[1] >= 0) {
                    if ((ships_q[1]->mode & 0x10) == 0) {
                        kind = 1;
                    } else {
                        kind = 2;
                    }
                    if ((g_frame_run & 1) == 0) {
                        a = rand_f();
                        angle = 0x7000 - (rand16() & 0x3FFF);
                        hold_strip_make(a * 0.5f + 1.25f, 0, kind, &w->pos[1].x, angle);
                    } else {
                        a = rand_f();
                        angle = (rand16() & 0x3FFF) - 0x7000;
                        hold_strip_make(a * 0.5f + 1.25f, 0, kind, &w->pos[1].x, angle);
                    }
                }
            }
        } else {
            DAT_8c175098 = 0x1000000;
            fade_set(0, 0xFF, 0, 0);
            fade_start(0x32FFC864, 0x32FFC864, 0x32FFC864, 0x32FFC864, 60);
            fade_start(0xC8FFFFFF, 0xC8FFFFFF, 0xC8FFFFFF, 0xC8FFFFFF, 4);
            w->sparks = 0;
            w->frame = 0;
            w->state++;
        }
        break;
    case 4:
        side_ctl_fire((SideCtl *)w, 0);
        side_ctl_fire((SideCtl *)w, 1);
        if (w->glow_alpha != 0) {
            w->glow_alpha -= 17;
        }
        if (w->frame == 40) {
            DAT_8c200e1c = 1;
        }
        if (w->frame == 68) {
            stage_clear_lists();
            fade_stop();
            fade_set(0xFF, 0xFF, 0xFF, 0xFF);
            players_dec_26();
            w->state++;
        }
        break;
    case 5:
        fade_start(0x78FF9632, 0x78FF9632, 0x78FF9632, 0x78FF9632, 25);
        fade_start(0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 60);
        w->state++;
        break;
    case 6:
        if (fade_busy == 0) {
            for (i = 0; i < 7; i++) {
                task_list_free(i, 199);
            }
            stage_objs_e();
            return;
        }
        break;
    }
    if (w->sparks != 0) {
        if (w->side[0] >= 0) {
            spark_mat_make(0, &w->matrix[0]);
            spark_mat_make(0, &w->matrix[1]);
        }
        if (w->side[1] >= 0) {
            spark_mat_make(1, &w->matrix[2]);
            spark_mat_make(1, &w->matrix[3]);
        }
    }
    if (w->side[0] >= 0) {
        side_ctl_place((SideCtl *)w, 0);
    }
    if (w->side[1] >= 0) {
        side_ctl_place((SideCtl *)w, 1);
    }
    w->frame++;
}
