/* sd_e_midi.h: the sound library's MIDI sequence routines (match/src/sd_e_midi.c, tests in match/tests/sd_e_midi.py):
   the queries of a port's sequence (its current address, speed and total beat time, read from the sound memory) and
   the port's sequence controls. A port is a handle (SDMIDI), its first byte the port number; its records (0x40 bytes
   each) are the table at the state's +0x94. The state is sd2_sys.h's (sd_state). */
#ifndef SD_E_MIDI_H
#define SD_E_MIDI_H

#include "sd2_sys.h"
#include "sd2_snd.h"

/* a host command of a word, then a port (the handle's first byte) and a byte: the pause (8C12E480, word 3, the byte
   1 unless the handle's +0x68 is 1), the stop (8C12E4A8, word 2, the same byte) and the effect level (8C12E4D0, word 10,
   the level less 0x80) */
typedef struct {
    Uint32 id;                          /* +0: the command */
    Sint8 port;                         /* +4 */
    Sint8 b;                            /* +5 */
} SD2_CMD_PORT;

/* the play command (8C12E494): the command word 1, the port's first byte, the bank, the list and the priority << 3 */
typedef struct {
    Uint32 id;                          /* +0: 1 */
    Sint8 port;                         /* +4 */
    Sint8 bank;                         /* +5 */
    Sint8 list;                         /* +6 */
    Sint8 prio;                         /* +7 */
} SD2_CMD_PLAY;

/* the routines of sd_e_midi.c, in address order */
SDE_ERR sdMidiSeqGetCurAdr(const SDMIDI handle, Sint32 *cur_adr);
SDE_ERR sdMidiSeqGetSpeed(const SDMIDI handle, Sint16 *speed);
SDE_ERR sdMidiSeqGetTotalBeatTime(const SDMIDI handle, Uint32 *total_beat_time);
SDE_ERR sdMidiSeqPause(SDMIDI handle);
SDE_ERR sdMidiSeqStopAll(void);
SDE_ERR sdMidiSeqPlay(SDMIDI handle, const Sint8 bank_num, const Sint8 data_num, const Sint8 priority);

#endif
