/* pod_fx.c: a pod's effect at its start (pod_fx.h): its task (list 3), its part made from the owner, a sound it plays, and
   the owner's first 0x40 bytes copied in. The task's end routine (its header's) stops the sound if one is playing. */
#include "sdk.h"
#include "task.h"
#include "sound.h"
#include "part.h"
#include "body.h"
#include "pod_fx.h"

extern void FUN_8c0c456c(void *work);           /* 8C0C456C: the effect's update (not yet written) */
extern void FUN_8c0c42c4(void *work);           /* 8C0C42C4: the effect's draw (not yet written) */
extern Uint8 DAT_8c0f79e8[];                      /* 8C0F79E8: the part's spec */
extern Uint8 DAT_8c0f7a00[];                      /* 8C0F7A00: the part's spec's second word */

/* 8C0C4D50: the effect's end: stops its sound when it has one (a port other than -1) */
void pod_fx_end(void *work)
{
    PodFx *f = work;

    if (f->sound != -1) {
        snd_shot_stop(f->sound);
    }
}

/* 8C0C4D6C: makes a pod's effect on its owner: a task (0x104 bytes, list 3) with its end routine, its part made from the
   owner (part_make), its state (team from the owner's byte at +0x39), and its sound (the owner's MIDI sound 0x100 at its
   place). Returns the effect's work, or 0 when there is no task. */
PodFx *pod_fx_make(Uint8 *owner)
{
    PodFx *f = task_create(FUN_8c0c456c, FUN_8c0c42c4, 0x104, 3);

    if (f != 0) {
        *(void (**)(void *))((Uint8 *)f - 0x0C) = pod_fx_end;
        f->unk_68 = 0;
        f->unk_6b = 0;
        f->unk_6a = 0;
        f->unk_8c = 0;
        f->team = owner[0x39];
        f->unk_78 = 40.0f;
        f->unk_88 = 0x4000;
        f->unk_80 = 0x2000;
        f->unk_84 = 0;
        f->unk_7c = 0;
        part_make((Uint8 *)f, (Sint32 *)owner, 0xF0, (Sint32)DAT_8c0f79e8, (Sint32)DAT_8c0f7a00);
        f->part.vel.x = 0.0f;
        f->part.vel.y = 0.0f;
        f->part.vel.z = 0.0f;
        f->unk_6c = 0;
        f->unk_70 = 0.0f;
        f->unk_6d = 0;
        f->unk_6e = 1;
        snd_midi_play(&f->part.pos, 0x100);
        f->sound = -1;
        {
            Sint32 *src = (Sint32 *)owner;
            Sint32 *dst = (Sint32 *)f->owner_copy;
            Sint32 i;

            for (i = 0; i < 16; i++) {
                dst[i] = src[i];
            }
        }
    }
    return f;
}
