/* sd_e_midi_par.h: a MIDI port's volume and pan, with a fade (match/src/sd_e_midi_par.c, tests in
   match/tests/sd_e_midi_par.py). The port's record (the handle) keeps each as a level << 8: the new level at +8 (pan)
   or +4 (volume), the current level at +0x28 or +0x24 and the fade's step at +0x48 or +0x44. */
#ifndef SD_E_MIDI_PAR_H
#define SD_E_MIDI_PAR_H

#include "sd2_sys.h"

/* the routines of sd_e_midi_par.c, in address order */
SDE_ERR sdMidiSetPan(SDMIDI handle, const Sint8 pan, const Sint32 fade_time);
SDE_ERR sdMidiSetVol(SDMIDI handle, const Sint8 vol, const Sint32 fade_time);
SDE_ERR sdMidiSeqSetSpeed(SDMIDI handle, const Sint16 speed, const Sint32 fade_time);

#endif
