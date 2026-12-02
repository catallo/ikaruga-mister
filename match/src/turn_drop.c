/* turn_drop.c: a drop that falls until it is level with a ship, then turns (8 frames of 0x800 of its angle) toward the
   ship's side of the field, speeds up sideways for 20 frames and sails on until the area takes it (a burst of sparks
   and a sound, and it ends) or it is out of view. */
#include "sdk.h"
#include "part.h"
#include "area.h"
#include "aim.h"
#include "kill_burst.h"
#include "sound.h"
#include "player.h"
#include "player_update.h"
#include "turn_drop.h"

/* 8C0AE0E0: a turning drop's step. State 0: it falls by its speed; once the ship (aim_player_index) is above it,
   it stops falling and its side is set (dir: the drop is to the right of the ship). State 1: it turns 8 frames
   (its angle goes 0x800 a frame, the way dir says). State 2: 20 frames of sideways speed-up (0.025 a frame); then
   state 3: it moves sideways by its speed. In states 2 and 3 it ends when it is out of view, or when the area takes
   it: its speed flips, sparks and a sound. States 0 and 1 and later states return 0. */
Sint32 turn_drop_step(void *work)
{
    PartC *c = work;
    TurnFx *x = c->extra;

    if (c->unk_68 == 0) {
        Player *s;

        c->p.pos.y = c->p.pos.y + c->p.vel.y;
        s = ships_q[aim_player_index((Float *)&c->p.pos)];
        if (s->pos[1] > c->p.pos.y) {
            c->p.vel.y = 0.0f;
            if (c->p.pos.x > s->pos[0]) {
                x->dir = 0;
            } else {
                x->dir = 1;
            }
            x->unk_04 = 0.0f;
            x->count = 0;
            c->unk_68 = c->unk_68 + 1;
        }
        return 0;
    }
    if (c->unk_68 == 1) {
        Sint32 turn;

        if (x->dir == 0) {
            turn = -0x800;
        } else {
            turn = 0x800;
        }
        c->p.rot_y = c->p.rot_y + turn;
        x->count = x->count + 1;
        if (x->count == 8) {
            x->count = 0;
            c->unk_68 = c->unk_68 + 1;
        }
        return 0;
    }
    if (c->unk_68 == 2) {
        Float push;

        x->count = x->count + 1;
        if (x->count == 20) {
            c->unk_68 = c->unk_68 + 1;
        }
        if (x->dir == 0) {
            push = -0.025f;
        } else {
            push = 0.025f;
        }
        c->p.vel.x = c->p.vel.x + push;
    } else if (c->unk_68 != 3) {
        return 0;
    }
    c->p.pos.x = c->p.pos.x + c->p.vel.x;
    if (c->p.culled != 0) {
        return 1;
    }
    if (area_probe((Float *)&c->p.pos) == 0) {
        return 0;
    }
    c->p.vel.x = -c->p.vel.x;
    kill_burst(1.75f, 0xC2, &c->p.pos, &c->p.vel, 0x3FFF);
    snd_shot_play(&c->p.pos, 0x102);
    return 1;
}
