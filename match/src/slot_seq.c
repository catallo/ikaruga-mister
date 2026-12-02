/* slot_seq.c: a slot's sequence (slot_seq.h): one of an object's twelve slots (slot_spread.c). It counts 16 frames
   with a sprite, makes a ribbon from its place (ribbon_make) and a sound (slot 0 only), then fades its sprite and ends. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sprite.h"
#include "sound.h"
#include "ribbon.h"
#include "slot_seq.h"

extern Uint8 DAT_8c1e7d50;                  /* 8C1E7D50: a stage flag (bit 1: the debris is kept) */
Float rand_f(void);                         /* 8C07954C: -1 to 1 */
Sint32 rand16(void);                        /* 8C079530: 0 to 0xFFFF */

/* 8C0C92C4: a slot's sequence's update. Set up at phase 0 (sprite 0x10903, scale 1.6); phase 1 counts 16 frames, shrinking the
   scale by 0.1 a frame; at 16 it makes a ribbon of the slot's place (its team from mode, its step from offset, width 0.75)
   and, for slot 0, plays a sound, then goes to phase 2 (sprite 0x10900, scale 4, a new angle); phase 2 takes the scale
   three quarters of its size each frame (a new angle) until it is 0.5 or less, and ends. Ends at once while the stage
   flag's bit 1 is set. */
void slot_seq_update(void *work)
{
    SlotSeq *w = work;

    if ((DAT_8c1e7d50 & 2) != 0) {
        task_end(w);
        return;
    }
    if (w->phase == 0) {
        w->sprite = 0x10903;
        w->scale = 1.6f;
        w->count = 0;
        w->phase = 1;
    }
    if (w->phase == 1) {
        w->count = w->count + 1;
        if (w->count == 16) {
            Uint8 *o = w->obj;

            ribbon_make(w->mode, (Float *)(o + 0x1B4 + 12 * w->slot), w->offset, 0.75f);
            if (w->slot == 0) {
                snd_shot_play(0, 0x102);
            }
            w->phase = 2;
            w->angle = rand16();
            w->scale = 4.0f;
            w->sprite = 0x10900;
        } else {
            w->scale = w->scale - 0.1f;
        }
    } else if (w->phase == 2) {
        if (w->scale > 0.5f) {
            w->angle = rand16();
            w->scale = w->scale * 0.75f;
        } else {
            task_end(w);
        }
    }
}

/* 8C0C919C: a slot's sequence's draw: a sprite at the slot's place (the camera's distance behind), its scale both ways, its
   angle, its id; a sprite 0x10903 gets a second one, scaled by (2 - scale) and a random swell, with id 0x10A02 */
void slot_seq_draw(void *work)
{
    SlotSeq *w = work;
    Uint8 *o = w->obj;
    Float *p = (Float *)(o + 0x1B4 + 12 * w->slot);
    NJS_POINT2 scale;
    Sint32 flags;

    njPushMatrixEx();
    njTranslate(0, p[0], p[1], p[2] - (Float)DAT_8c1e7e90->dist);
    scale.x = w->scale;
    scale.y = w->scale;
    flags = (w->mode & 1 ? 7 : 4) << 16 | 0x1800000;
    sprite_draw_here_z(1.001f, flags, w->sprite, &scale, w->angle);
    if (w->sprite == 0x10903) {
        Float swell = (2.0f - w->scale) * (rand_f() * 0.125f + 1.0f);

        scale.x = swell;
        scale.y = swell;
        sprite_draw_here_z(1.001f, flags, 0x10A02, &scale, 0);
    }
    njPopMatrixEx();
}

/* 8C0C93E8: makes a slot's sequence (task 0x1C bytes: update 8C0C92C4, draw 8C0C919C, list 4): its object, its slot number,
   its mode and its step; phase 0, count 0 */
void slot_seq_make(Uint8 *obj, Uint8 slot, Uint8 mode, Sint32 offset)
{
    SlotSeq *w = task_create(slot_seq_update, slot_seq_draw, 0x1C, 4);

    if (w != 0) {
        w->obj = obj;
        w->offset = offset;
        w->slot = slot;
        w->mode = mode;
        w->phase = 0;
        w->angle = 0;
    }
}
