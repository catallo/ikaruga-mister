/* sound.c: the game's sounds: the bank files, the 8 MIDI ports (music and the longer effects) and the 20
   one-shot ports, over Sega's sd2 library. A caller asks for a sound; snd_frame starts and follows it. */
#include "sdk.h"
#include <sg_sd.h>
#include "task.h"
#include "sound.h"
#include "disc.h"

/* Sega's, not yet in names_sdk.tsv (sg_sd2's own order of routines gives them away) */
extern SDE_ERR FUN_8c05d478(SDMEMBLK handle, SDE_DATA_TYPE bank_type, Sint8 bank_num);     /* sdBankDownload */
extern SDE_ERR FUN_8c060fb4(SDMIDI handle, Sint8 pan, Sint32 fade_time);                   /* sdMidiSetPan */
extern SDE_ERR FUN_8c061068(SDMIDI handle, SDE_PORT_RELEASE_MODE release_mode);            /* sdMidiSetReleaseMode */
extern SDE_ERR FUN_8c0610cc(SDMIDI handle, Sint8 vol, Sint32 fade_time);                   /* sdMidiSetVol */
extern SDE_ERR FUN_8c061180(SDMEMBLK handle);                                              /* sdMltDownload */
extern SDE_ERR FUN_8c063a58(SDSHOT handle, Sint8 pan, Sint32 fade_time);                   /* sdShotSetPan */
extern SDE_ERR FUN_8c063b0c(SDSHOT handle, SDE_PORT_RELEASE_MODE release_mode);            /* sdShotSetReleaseMode */
extern SDE_ERR FUN_8c063b70(SDSHOT handle, Sint8 vol, Sint32 fade_time);                   /* sdShotSetVol */

/* the cabinet's settings, as the system gives them: +4 is not 0 when the attract has sound */
extern struct { Sint32 unk_0; Sint32 attract_sound; } *DAT_8c174d78;

/* 8C07D690: mono output: the settings ask for it (8C07D618 is its stereo twin) */
void snd_set_mono(void)
{
    Sint8 i;

    if (snd_stereo != 0) {
        snd_stereo = 0;
        sdSndSetPanMode(SDE_PAN_MODE_MONO);
        sdSndSetMasterVol(13);
        for (i = 0; i < SND_MIDI_PORTS; i++)
            sdMidiSetFxInLev(snd_midi[i].handle, -10);
        for (i = 0; i < SND_SHOT_PORTS; i++)
            sdShotSetFxInLev(snd_shot[i].handle, -10);
    }
}

/* 8C07D710: once, from game_init: the sound memory's slots, the default bank file, the ports */
void snd_init(void)
{
    Uint32 i;

    snd_banks[0] = 0;
    snd_banks[1] = 0;
    snd_banks[2] = 0;
    snd_banks[3] = 0;
    for (i = 0; i < SND_MIDI_PORTS; i++) {
        snd_midi[i].handle = 0;
        snd_midi_state[i].state = 0;
        snd_midi_state[i].pause = 0;
        snd_midi_state[i].fading = 0;
    }
    for (i = 0; i < SND_SHOT_PORTS; i++) {
        snd_shot[i].handle = 0;
        snd_shot_state[i].state = 0;
        snd_shot_state[i].pause = 0;
        snd_shot_state[i].fading = 0;
    }
    sdMemBlkCreate(&snd_memblk);
    sdSysSetSlotNum(44, 20, 0);
    sfx_bank_load_q("SFX_DEFAULT.BIN", 0);
    sdSndSetFxPrg(0, 0);
    sdSysHostCmdBufFlush(SDE_HOST_CMD_FLUSH_MODE_FORCE_ALL);
    for (i = 0; i < SND_MIDI_PORTS; i++) {
        sdMidiOpen(&snd_midi[i].handle);
        FUN_8c061068(snd_midi[i].handle, SDE_PORT_RELEASE_MODE_ENABLE);
    }
    for (i = 0; i < SND_SHOT_PORTS; i++) {
        sdShotOpen(&snd_shot[i].handle);
        sdShotGetStat(snd_shot[i].handle, &snd_shot[i].stat);
        FUN_8c063b0c(snd_shot[i].handle, SDE_PORT_RELEASE_MODE_ENABLE);
    }
    snd_stereo = -1;
    if (DAT_8c174d78->attract_sound != 0) snd_mute = 0;
    else snd_mute = 1;
}

/* 8C07D86C: stops everything and gives the ports back */
void snd_close(void)
{
    Uint32 i;

    sdSndStopAll();
    for (i = 0; i < SND_MIDI_PORTS; i++)
        sdMidiClose(snd_midi[i].handle);
    for (i = 0; i < SND_SHOT_PORTS; i++)
        sdShotClose(snd_shot[i].handle);
}

/* 8C07D8C4: frees a bank file's tables (what it sent to the sound memory stays until the next is sent) */
void snd_bank_free(Uint8 n)
{
    if (snd_banks[n] != 0) {
        syFree(snd_banks[n]);
        snd_banks[n] = 0;
    }
}

/* 8C07D8F0: loads bank file n from the SD directory: its tables of sounds, and each file it names is read and
   sent to the sound memory */
Sint32 sfx_bank_load_q(char *name, Uint8 n)
{
    SndBank *b;
    Uint8 i, t;
    SDE_DATA_TYPE type;
    Sint8 bank;
    void *data;
    Sint32 size;

    snd_bank_free(n);
    disc_dir_set(1);
    b = disc_read(name, 0);
    snd_banks[n] = b;
    b->files = (SndFile *)((Uint32)b->files + (Uint32)b);
    for (i = 0; i < b->nfiles; i++)
        b->files[i].name = (char *)((Uint32)b->files[i].name + (Uint32)b);
    b->midi = (SndDef *)((Uint32)b->midi + (Uint32)b);
    b->shot = (SndDef *)((Uint32)b->shot + (Uint32)b);
    for (i = 0; i < b->nfiles; i++) {
        if (b->files[i].type == 0) {
            data = disc_read(b->files[i].name, &size);
            sdMemBlkSetPrm(snd_memblk, data, size, SDD_MEMBLK_SYNC_FUNC, 0);
            FUN_8c061180(snd_memblk);
            if (data != 0) syFree(data);
        } else {
            /* the game's is "switch (b->files[i].type)" with cases 1 to 5, through a jump table. Written as
               ifs because tools/difftest.py cannot yet run a routine of ours that has a jump table (the
               table's words are linked to the game's routine, not to where ours is laid) */
            t = b->files[i].type;
            if (t == 1) type = SDE_DATA_TYPE_MIDI_SEQ_BANK;
            else if (t == 2) type = SDE_DATA_TYPE_MIDI_PRG_BANK;
            else if (t == 3) type = SDE_DATA_TYPE_SHOT_BANK;
            else if (t == 4) type = SDE_DATA_TYPE_FX_OUT_BANK;
            else if (t == 5) type = SDE_DATA_TYPE_FX_PRG_BANK;
            bank = b->files[i].bank;
            data = disc_read(b->files[i].name, &size);
            sdMemBlkSetPrm(snd_memblk, data, size, SDD_MEMBLK_SYNC_FUNC, 0);
            FUN_8c05d478(snd_memblk, type, bank);
            if (data != 0) syFree(data);
        }
    }
    return 1;
}

/* 8C07DAB4: the port among first..last for a new sound, or -1: a free one; else the one whose sound has the
   lowest priority below the new one's (below 16 if the new one's is 0), of equals the longest playing; else the
   longest playing of the new one's own priority; else one that holds the same sound */
static Sint8 snd_port_find(SndState *s, Sint8 first, Uint8 last, Uint16 id, Uint8 priority, Sint8 vol)
{
    Sint8 i, best, low, p;
    Uint16 max, t;

    for (i = first; i <= last; i++)
        if ((Uint8)s[i].state == 0) return i;
    best = -1;
    low = priority != 0 ? priority : 16;
    for (i = first; i <= last; i++) {
        p = s[i].priority;
        if (p != 0) {
            if (p < low) {
                low = p;
                best = i;
            } else if (best != -1 && p == low && s[i].time > s[best].time) {
                best = i;
            }
        }
    }
    if (best != -1) return best;
    max = 0;
    for (i = first; i <= last; i++) {
        if (s[i].priority == priority) {
            t = s[i].time;
            if (t > max) {
                best = i;
                max = t;
            }
        }
    }
    if (max != 0) return best;
    for (i = first; i <= last; i++)
        if ((Uint16)s[i].id == id) return i;
    return -1;
}

/* 8C07DC00: asks for a MIDI sound, panned by pos if given; the port it will play on, or -1 */
Sint8 snd_midi_start(NJS_POINT3 *pos, Uint16 id)
{
    SndDef *d;
    Sint8 bank, num, priority, vol, port;

    d = snd_banks[id >> 8 & 0xFF]->midi;
    bank = d[id & 0xFF].bank;
    num = d[id & 0xFF].num;
    priority = d[id & 0xFF].priority;
    vol = d[id & 0xFF].vol;
    port = snd_port_find(snd_midi_state, d[id & 0xFF].first, d[id & 0xFF].last, id, priority, vol);
    if (port == -1) return -1;
    if ((Uint8)snd_midi_state[port].pause != 0) {
        sdMidiSeqContinue(snd_midi[port].handle);
        snd_midi_state[port].pause = 0;
    }
    snd_midi_state[port].state = 2;
    snd_midi_state[port].started = 0;
    snd_midi_state[port].time = 0;
    snd_midi_state[port].id = id;
    snd_midi_state[port].bank = bank;
    snd_midi_state[port].num = num;
    snd_midi_state[port].priority = priority;
    snd_midi_state[port].vol = vol;
    if (pos != 0) {
        snd_midi_state[port].pan = snd_pos_pan(pos);
        snd_midi_state[port].vol_now = snd_pos_vol(pos, vol);
    } else {
        snd_midi_state[port].pan = 0;
        snd_midi_state[port].vol_now = vol;
    }
    return port;
}

/* 8C07DD44: plays a MIDI sound (pos may be 0); the port or -1 */
Sint8 snd_midi_play(NJS_POINT3 *pos, Uint16 id)
{
    if (U8(snd_mute) != 0) return -1;
    return snd_midi_start(pos, id);
}

/* 8C07DD68: the waiting task: plays its sound once one of its ports is free */
void snd_midi_wait_update(SndWait *w)
{
    Sint8 i;

    for (i = w->first; i <= w->last; i++) {
        if ((Uint8)snd_midi_state[i].state == 0) {
            snd_midi_play(0, w->id);
            task_end(w);
            break;
        }
    }
}

/* 8C07DDC0 */
void snd_midi_wait_set(SndWait *w, Uint16 id)
{
    w->id = id;
    w->first = snd_banks[id >> 8 & 0xFF]->midi[id & 0xFF].first;
    w->last = snd_banks[id >> 8 & 0xFF]->midi[id & 0xFF].last;
}

/* 8C07DE00: the tempo of a MIDI port's sequence */
void snd_midi_speed(Sint8 port, Sint16 speed, Sint32 fade_time)
{
    sdMidiSeqSetSpeed(snd_midi[port].handle, speed, fade_time);
}

/* 8C07DE1C */
void snd_midi_stop(Sint8 port)
{
    if (U8(snd_mute) != 0 || port < 0 || port >= SND_MIDI_PORTS) return;
    if ((Uint8)snd_midi_state[port].state != 0) {
        sdMidiSeqStop(snd_midi[port].handle);
        snd_midi_state[port].state = 0;
    }
}

/* 8C07DE7C: a MIDI port's volume, reached over a time (-127: fades the music out) */
void snd_midi_vol(Sint8 port, Sint8 vol, Sint32 fade_time)
{
    FUN_8c0610cc(snd_midi[port].handle, vol, fade_time);
}

/* 8C07DE98: a MIDI port's sound follows a position */
void snd_midi_move(Sint8 port, NJS_POINT3 *pos)
{
    Sint8 pan;

    if (port < 0 || port >= SND_MIDI_PORTS) return;
    pan = snd_pos_pan(pos);
    if (snd_midi_state[port].pan != pan) {
        snd_midi_state[port].pan = pan;
        FUN_8c060fb4(snd_midi[port].handle, snd_midi_state[port].pan, 0);
    }
}

/* 8C07DEF8: the game pauses */
Sint32 snd_midi_pause(void)
{
    Sint32 i;

    for (i = 0; i < SND_MIDI_PORTS; i++)
        if ((Uint8)snd_midi_state[i].state == 1 || (Uint8)snd_midi_state[i].state == 2) snd_midi_state[i].pause = 1;
    return 0;
}

/* 8C07DF2C: and goes on */
Sint32 snd_midi_resume(void)
{
    Sint32 i;

    for (i = 0; i < SND_MIDI_PORTS; i++)
        if ((Uint8)snd_midi_state[i].pause != 0) snd_midi_state[i].pause = 0;
    return 0;
}

/* 8C07DF58: plays a MIDI sound now (wait 0: the port or -1), or as soon as one of its ports is free (wait 1) */
Sint8 snd_midi_play_wait(Uint8 wait, Uint16 id)
{
    SndWait *w;

    if (U8(snd_mute) != 0) return -1;
    switch (wait) {
    case 0:
        return snd_midi_play(0, id);
    case 1:
        w = task_create((void (*)(void *))snd_midi_wait_update, 0, sizeof(SndWait), 0);
        if (w != 0) snd_midi_wait_set(w, id);
        break;
    case 2:
        break;
    }
    return -1;
}

/* 8C07DFBC */
void snd_midi_stop_all(void)
{
    Sint32 i;

    for (i = 0; i < SND_MIDI_PORTS; i++) {
        if ((Uint8)snd_midi_state[i].state == 3) sdMidiSeqContinue(snd_midi[i].handle);
        snd_midi_state[i].state = 0;
        snd_midi_state[i].pause = 0;
    }
    sdMidiSeqStopAll();
}

/* 8C07E020: the volume of a sound at a position: louder away from the middle */
Sint8 snd_pos_vol(NJS_POINT3 *pos, Sint8 vol)
{
    Float x;
    Sint32 v;

    if (snd_stereo == 0) return vol;
    x = pos->x;
    if (x < 0.0f) x = -x;
    v = vol + (Sint32)(x * 0.4f);
    if (v > 127) return 127;
    if (v < -127) return -127;
    return v;
}

/* 8C07E068: the pan of a sound at a position */
Sint8 snd_pos_pan(NJS_POINT3 *pos)
{
    Sint32 v;

    if (snd_stereo == 0) return 0;
    v = (Sint32)(pos->x * 2.0f);
    if (v > 127) return 127;
    if (v < -127) return -127;
    return v;
}

/* 8C07E0A0: asks for a one-shot sound, panned by pos if given; the port it will play on, or -1 */
Sint8 snd_shot_start(NJS_POINT3 *pos, Uint16 id)
{
    SndDef *d;
    Sint8 bank, num, priority, vol, port;

    d = snd_banks[id >> 8 & 0xFF]->shot;
    bank = d[id & 0xFF].bank;
    num = d[id & 0xFF].num;
    priority = d[id & 0xFF].priority;
    vol = d[id & 0xFF].vol;
    port = snd_port_find(snd_shot_state, d[id & 0xFF].first, d[id & 0xFF].last, id, priority, vol);
    if (port == -1) return -1;
    snd_shot_state[port].state = 2;
    snd_shot_state[port].started = 0;
    snd_shot_state[port].time = 0;
    snd_shot_state[port].id = id;
    snd_shot_state[port].bank = bank;
    snd_shot_state[port].num = num;
    snd_shot_state[port].priority = priority;
    snd_shot_state[port].vol = vol;
    snd_shot_state[port].pause = 0;
    if (pos != 0) {
        snd_shot_state[port].pan = snd_pos_pan(pos);
        snd_shot_state[port].vol_now = snd_pos_vol(pos, vol);
    } else {
        snd_shot_state[port].pan = 0;
        snd_shot_state[port].vol_now = vol;
    }
    return port;
}

/* 8C07E1B0: plays a one-shot sound (pos may be 0); the port or -1 */
Sint8 snd_shot_play(NJS_POINT3 *pos, Uint16 id)
{
    if (U8(snd_mute) != 0) return -1;
    return snd_shot_start(pos, id);
}

/* 8C07E1D4 */
void snd_shot_stop_all(void)
{
    Sint8 i;

    for (i = 0; i < SND_SHOT_PORTS; i++) {
        snd_shot_state[i].state = 0;
        snd_shot_state[i].pause = 0;
    }
    sdShotStopAll();
}

/* 8C07E220: a one-shot port's sound follows a position */
void snd_shot_move(Sint8 port, NJS_POINT3 *pos)
{
    Sint8 pan;

    if (U8(snd_mute) != 0 || port < 0 || port >= SND_SHOT_PORTS) return;
    pan = snd_pos_pan(pos);
    if (snd_shot_state[port].pan != pan) {
        snd_shot_state[port].pan = pan;
        FUN_8c063a58(snd_shot[port].handle, snd_shot_state[port].pan, 0);
        snd_shot_state[port].vol_now = snd_pos_vol(pos, snd_shot_state[port].vol);
        FUN_8c063b70(snd_shot[port].handle, snd_shot_state[port].vol_now, 0);
    }
}

/* 8C07E2C8: the game pauses */
Sint32 snd_shot_pause(void)
{
    Sint32 i;

    for (i = 0; i < SND_SHOT_PORTS; i++)
        if ((Uint8)snd_shot_state[i].state == 1 || (Uint8)snd_shot_state[i].state == 2) snd_shot_state[i].pause = 1;
    return 0;
}

/* 8C07E2FC: and goes on */
Sint32 snd_shot_resume(void)
{
    Sint32 i;

    for (i = 0; i < SND_SHOT_PORTS; i++)
        if ((Uint8)snd_shot_state[i].pause != 0) snd_shot_state[i].pause = 0;
    return 0;
}

/* 8C07E328 */
void snd_shot_stop(Sint8 port)
{
    if (U8(snd_mute) != 0 || port < 0 || port >= SND_SHOT_PORTS) return;
    if ((Uint8)snd_shot_state[port].state != 0) {
        sdShotStop(snd_shot[port].handle);
        snd_shot_state[port].state = 0;
    }
}

/* 8C07E388: the task of a fade: when its frames are over, stops the port */
void snd_shot_fade_update(SndFade *w)
{
    if (--w->frames == 0) {
        snd_shot_stop(w->port);
        task_end(w);
    }
}

/* 8C07E3B4: fades a one-shot port's sound out over a number of frames, then stops it */
void snd_shot_fade(Sint8 port, Sint32 frames)
{
    SndFade *w;

    if (U8(snd_mute) != 0 || port < 0 || port >= SND_SHOT_PORTS) return;
    w = task_create((void (*)(void *))snd_shot_fade_update, 0, sizeof(SndFade), 5);
    if (w != 0) {
        ((Task *)w - 1)->level = 200;
        w->state = 0;
        w->port = port;
        w->frames = frames;
        FUN_8c063b70(snd_shot[port].handle, -127, frames << 4);
        snd_shot_state[port].fading = 1;
    }
}

/* 8C07E450: silence, at the end of a scene */
void snd_stop_all(void)
{
    snd_midi_stop_all();
    snd_shot_stop_all();
    snd_midi_speed(0, 0, 0);
}

/* 8C07E47C: each frame, every port: starts what was asked for, sees what has begun and what has ended, pauses
   and goes on */
void snd_frame(void)
{
    Uint32 i;

    for (i = 0; i < SND_MIDI_PORTS; i++) {
        switch ((Uint8)snd_midi_state[i].state) {
        case 0:
            break;
        case 1:
            sdMidiGetStat(snd_midi[i].handle, &snd_midi[i].stat);
            if ((Uint8)snd_midi_state[i].started != 0) {
                if ((Uint8)snd_midi_state[i].pause == 0) {
                    if ((snd_midi[i].stat.m_Flg & SDD_PORT_FLG_PLAY) == 0) snd_midi_state[i].state = 0;
                } else {
                    sdMidiSeqPause(snd_midi[i].handle);
                    snd_midi_state[i].state = 3;
                }
            } else if (snd_midi[i].stat.m_Flg & SDD_PORT_FLG_PLAY) {
                snd_midi_state[i].started = 1;
            }
            snd_midi_state[i].time++;
            break;
        case 2:
            sdMidiSeqStop(snd_midi[i].handle);
            sdMidiSeqPlay(snd_midi[i].handle, snd_midi_state[i].bank, snd_midi_state[i].num,
                          snd_midi_state[i].priority);
            FUN_8c0610cc(snd_midi[i].handle, snd_midi_state[i].vol_now, 0);
            FUN_8c060fb4(snd_midi[i].handle, snd_midi_state[i].pan, 0);
            snd_midi_state[i].state = 1;
            break;
        case 3:
            if ((Uint8)snd_midi_state[i].pause == 0) {
                sdMidiSeqContinue(snd_midi[i].handle);
                snd_midi_state[i].state = 1;
            }
            break;
        }
    }
    for (i = 0; i < SND_SHOT_PORTS; i++) {
        switch ((Uint8)snd_shot_state[i].state) {
        case 0:
            break;
        case 1:
            sdShotGetStat(snd_shot[i].handle, &snd_shot[i].stat);
            if ((Uint8)snd_shot_state[i].started != 0) {
                if ((Uint8)snd_shot_state[i].pause == 0) {
                    if ((snd_shot[i].stat.m_Flg & SDD_PORT_FLG_PLAY) == 0) snd_shot_state[i].state = 0;
                } else if ((Uint8)snd_shot_state[i].fading == 0) {
                    FUN_8c063b70(snd_shot[i].handle, -127, 0);
                    snd_shot_state[i].state = 3;
                }
            } else if (snd_shot[i].stat.m_Flg & SDD_PORT_FLG_PLAY) {
                snd_shot_state[i].started = 1;
            }
            snd_shot_state[i].time++;
            break;
        case 2:
            sdShotPlay(snd_shot[i].handle, snd_shot_state[i].bank, snd_shot_state[i].num,
                       snd_shot_state[i].priority);
            FUN_8c063b70(snd_shot[i].handle, snd_shot_state[i].vol_now, 0);
            FUN_8c063a58(snd_shot[i].handle, snd_shot_state[i].pan, 0);
            snd_shot_state[i].state = 1;
            snd_shot_state[i].fading = 0;
            break;
        case 3:
            if ((Uint8)snd_shot_state[i].pause == 0) {
                FUN_8c063b70(snd_shot[i].handle, snd_shot_state[i].vol_now, 0);
                snd_shot_state[i].state = 1;
            }
            break;
        }
    }
}

/* 8C07E710: the port, if it still holds that MIDI sound; else -1 */
Sint8 snd_midi_playing(Sint8 port, Uint16 id)
{
    if (port < 0 || port >= SND_MIDI_PORTS) return -1;
    if ((Uint8)snd_midi_state[port].state == 0) return -1;
    if ((Uint16)snd_midi_state[port].id != id) port = -1;
    return port;
}

/* 8C07E754: the same for a one-shot port (a port out of range returns nothing: the game's own slip) */
Sint8 snd_shot_playing(Sint8 port, Uint16 id)
{
    if (port < 0 || port >= SND_SHOT_PORTS) return;
    if ((Uint8)snd_shot_state[port].state == 0) return -1;
    if ((Uint16)snd_shot_state[port].id != id) port = -1;
    return port;
}
