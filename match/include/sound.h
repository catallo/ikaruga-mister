/* sound.h: the game's sounds (match/src/sound.c), over Sega's sd2 library. A sound is a number: the bank file
   it is in (0 SFX_DEFAULT.BIN, 1 the scene's SFX_*.BIN) << 8 | its number in that file's MIDI or one-shot table
   (sound_names.tsv has the game's names: MIDI_* are played on the 8 MIDI ports, OS_* on the 20 one-shot ports).
   A sound's table entry says which ports it may use; snd_frame, once a frame, does what was asked of each port. */
#ifndef SOUND_H
#define SOUND_H

#include "sdk.h"
#include <sg_sd.h>

/* x, a Uint8, read so that our CodeWarrior (2.4) extends it once where it compares it, as the game's compiler
   does; written plainly, ours extends it twice. The device is game.h's, which explains it. It takes x's
   address, which changes how ours indexes an array: so the bytes of SndState that the game reads unsigned are
   declared signed below and cast, (Uint8)s[i].state, at each comparison, to the same end. When the game's
   compiler is found, U8(x) is (x), those fields are Uint8 and Uint16, and the casts go. */
#ifndef U8
#define U8(x) ((Uint8)*(Sint8 *)&(x))
#endif

#define SND_MIDI_PORTS 8
#define SND_SHOT_PORTS 20

typedef struct SndFile {            /* 8 bytes: one file of a bank file */
    Uint8 type;                     /* 0: a multi-unit (sdMltDownload); 1-5: a bank of MIDI sequences, MIDI
                                       programs, one-shots, effect outputs, effect programs (sdBankDownload) */
    Sint8 bank;                     /* the bank's number */
    Uint8 pad[2];
    char *name;                     /* the file's name, in directory 1 (SD); in the file, an offset from its start */
} SndFile;

typedef struct SndDef {             /* 7 bytes: a sound */
    Uint8 unk_0;
    Sint8 bank;                     /* the sd library's bank and number in it */
    Sint8 num;
    Sint8 first, last;              /* the ports it may be played on */
    Sint8 priority;                 /* a port is taken from a sound of lower priority */
    Sint8 vol;
} SndDef;

typedef struct SndBank {            /* a bank file (SFX_*.BIN), as loaded: the three pointers are offsets in the file */
    Uint32 nfiles;
    SndFile *files;
    SndDef *midi;                   /* the sounds for the MIDI ports */
    SndDef *shot;                   /* the sounds for the one-shot ports */
} SndBank;

typedef struct SndState {           /* 14 bytes: what a port is doing. The first four and id are unsigned in
                                       the game: see U8 above */
    Sint8 state;                    /* 0 free, 1 playing, 2 to be started by snd_frame, 3 paused */
    Sint8 started;                  /* the sd library has shown it playing */
    Sint8 pause;                    /* asked to pause */
    Sint8 fading;                   /* one-shot: being faded out (snd_shot_fade), so a pause leaves it alone */
    Uint16 time;                    /* frames since it started */
    Sint16 id;                      /* the sound */
    Sint8 bank;                     /* from the sound's SndDef */
    Sint8 num;
    Sint8 priority;
    Sint8 vol;
    Sint8 vol_now;                  /* the volume with its position counted in */
    Sint8 pan;
} SndState;

typedef struct SndMidi {            /* 0x20 bytes */
    SDMIDI handle;
    SDS_MIDI_STAT stat;
} SndMidi;

typedef struct SndShot {            /* 0x20 bytes */
    SDSHOT handle;
    SDS_SHOT_STAT stat;
} SndShot;

typedef struct SndWait {            /* work of the task that plays a MIDI sound when one of its ports is free */
    Uint8 first, last;
    Uint16 id;
} SndWait;

typedef struct SndFade {            /* work of the task that stops a one-shot port when its fade is over */
    Uint8 state;                    /* set to 0, not used */
    Sint8 port;
    Sint32 frames;
} SndFade;

extern SndBank *snd_banks[4];
extern SndMidi snd_midi[SND_MIDI_PORTS];
extern SndState snd_midi_state[SND_MIDI_PORTS];
extern SndShot snd_shot[SND_SHOT_PORTS];
extern SndState snd_shot_state[SND_SHOT_PORTS];
extern SDMEMBLK snd_memblk;
extern Sint8 snd_stereo;            /* not 0: sounds are panned by where they are */
extern Uint8 snd_mute;              /* not 0: no sound starts */

void snd_set_mono(void);
void snd_init(void);
void snd_close(void);
void snd_bank_free(Uint8 n);
Sint32 sfx_bank_load_q(char *name, Uint8 n);
Sint8 snd_midi_start(NJS_POINT3 *pos, Uint16 id);
Sint8 snd_midi_play(NJS_POINT3 *pos, Uint16 id);
void snd_midi_wait_update(SndWait *w);
void snd_midi_wait_set(SndWait *w, Uint16 id);
void snd_midi_speed(Sint8 port, Sint16 speed, Sint32 fade_time);
void snd_midi_stop(Sint8 port);
void snd_midi_vol(Sint8 port, Sint8 vol, Sint32 fade_time);
void snd_midi_move(Sint8 port, NJS_POINT3 *pos);
Sint32 snd_midi_pause(void);
Sint32 snd_midi_resume(void);
Sint8 snd_midi_play_wait(Uint8 wait, Uint16 id);
void snd_midi_stop_all(void);
Sint8 snd_pos_vol(NJS_POINT3 *pos, Sint8 vol);
Sint8 snd_pos_pan(NJS_POINT3 *pos);
Sint8 snd_shot_start(NJS_POINT3 *pos, Uint16 id);
Sint8 snd_shot_play(NJS_POINT3 *pos, Uint16 id);
void snd_shot_stop_all(void);
void snd_shot_move(Sint8 port, NJS_POINT3 *pos);
Sint32 snd_shot_pause(void);
Sint32 snd_shot_resume(void);
void snd_shot_stop(Sint8 port);
void snd_shot_fade_update(SndFade *w);
void snd_shot_fade(Sint8 port, Sint32 frames);
void snd_stop_all(void);
void snd_frame(void);
Sint8 snd_midi_playing(Sint8 port, Uint16 id);
Sint8 snd_shot_playing(Sint8 port, Uint16 id);

#endif
