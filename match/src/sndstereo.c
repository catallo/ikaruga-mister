/* sndstereo.c: stereo output. The one routine of the sound code (sound.c) that lies before 8C07D690. */
#include "sdk.h"
#include "sound.h"

/* 8C07D618: stereo output, if it is not already: the pan mode, the master volume 15, every port's effect
   level 0 (snd_set_mono, after it, is its twin) */
void snd_set_stereo(void)
{
    Sint8 i;

    if (snd_stereo != 1) {
        snd_stereo = 1;
        sdSndSetPanMode(SDE_PAN_MODE_STEREO);
        sdSndSetMasterVol(15);
        for (i = 0; i < SND_MIDI_PORTS; i++)
            sdMidiSetFxInLev(snd_midi[i].handle, 0);
        for (i = 0; i < SND_SHOT_PORTS; i++)
            sdShotSetFxInLev(snd_shot[i].handle, 0);
    }
}
