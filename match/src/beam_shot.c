/* beam_shot.c: the shots that fire a beam. beam_shot_make makes one (a shot_model_make with 6 extra bytes, the
   update beam_shot_update) for the spec's kind (+0x39): kind 0 and kind 1 set its speed, its fade and its sound. */
#include "sdk.h"
#include "sound.h"
#include "body.h"
#include "shot_model.h"
#include "beam_shot.h"

extern void FUN_8c0a9354(Float y, Sint32 limit, Sint32 flags, Sint32 kind);   /* 8C0A9354: spark_seq_make (spark_seq.c)/* in the definition's order: on the SH-4 the floats travel apart, so the order did not show; natively it does */

/* 8C0A9CD8: a beam shot's update. Its extra block (+0x180): its first byte is the phase, its counter (+2) runs
   each step and its limit is at +4. Phase 0: past 100 steps the beam is made (lbeam_make_full, its kind by the
   spec's side) and its MIDI sound starts. Phase 1: at 0xA0 its one-shot starts; past the limit it fades out and
   its byte at +0x6D is set, and the phase moves on. Then its MIDI sound is followed, and once its speed (+0x18)
   has grown to 0.1 (phase 1 of +0x6B) it returns 1 when its first byte is set. It moves by its speed. */
Sint32 beam_shot_update(void *work)
{
    Uint8 *w = work;
    Uint8 *p = *(Uint8 **)(w + 0x180);

    if (p[0] == 0) {
        if (*(Uint16 *)(p + 2) > 100) {
            w[0x6D] = 0;
            lbeam_make_full((w[0x2A] & 1) ? 0x11 : 0x22, (Sint32)w, (Sint32)(w + 0x88), (Sint32)(w + 0x20),
                            (Sint32)(w + 0x6D));
            w[0x69] = snd_midi_play((NJS_POINT3 *)(w + 0x88), 0x109);
            p[0] = p[0] + 1;
        }
    } else if (p[0] == 1) {
        if (*(Uint16 *)(p + 2) == 0xA0) {
            w[0x68] = snd_shot_play((NJS_POINT3 *)(w + 0x88), 0x119);
        }
        if (*(Uint16 *)(p + 4) < *(Uint16 *)(p + 2)) {
            if (*(Sint8 *)(w + 0x68) != -1) {
                snd_shot_fade(*(Sint8 *)(w + 0x68), 120);
                w[0x68] = 0xFF;
            }
            w[0x6D] = 0x80;
            p[0] = p[0] + 1;
        }
    }
    w[0x69] = snd_midi_playing(*(Sint8 *)(w + 0x69), 0x109);
    if (w[0x6B] == 0) {
        if (*(Uint16 *)(p + 4) < *(Uint16 *)(p + 2)) {
            w[0x6B] = w[0x6B] + 1;
        }
    } else if (w[0x6B] == 1) {
        if (*(Float *)(w + 0x18) < 0.1f) {
            *(Float *)(w + 0x18) = *(Float *)(w + 0x18) + 0.005f;
        }
        if (w[0] != 0) {
            return 1;
        }
    }
    *(Float *)(w + 4) = *(Float *)(w + 4) + *(Float *)(w + 0x10);
    *(Float *)(w + 8) = *(Float *)(w + 8) + *(Float *)(w + 0x14);
    *(Float *)(w + 0xC) = *(Float *)(w + 0xC) + *(Float *)(w + 0x18);
    *(Uint16 *)(p + 2) = *(Uint16 *)(p + 2) + 1;
    return 0;
}

/* 8C0A9E7C: makes a beam shot from the spec (shot_model_make, 6 extra bytes): its update is beam_shot_update;
   its extra block starts at zero; kind 0 sets its speed to -0.15 and its angle to -2048 and kind 1 to 0.15 and
   2048; both set the block's 300 and call FUN_8c0a9354. Returns the shot (0 when there is no room) */
Uint8 *beam_shot_make(Uint8 *spec)
{
    Uint8 *w = shot_model_make(spec, 6);

    if (w != 0) {
        Uint8 *p;

        *(void (**)(void *))(w + 0x17C) = (void (*)(void *))beam_shot_update;
        p = *(Uint8 **)(w + 0x180);
        *(Uint16 *)(p + 2) = 0;
        p[0] = 0;
        if (spec[0x39] == 0) {
            *(Float *)(w + 0x10) = -0.15f;
            *(Sint32 *)(w + 0x24) = -2048;
            *(Uint16 *)(p + 4) = 300;
            FUN_8c0a9354(45.0f, 300, 0, 0);
        } else if (spec[0x39] == 1) {
            *(Float *)(w + 0x10) = 0.15f;
            *(Sint32 *)(w + 0x24) = 2048;
            *(Uint16 *)(p + 4) = 300;
            FUN_8c0a9354(57.5f, 0x1CC, 0x80, 1);
        }
    }
    return w;
}
