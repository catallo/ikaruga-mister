/* demo.c: the attract's demonstration play: its start (the settings, the seed and the stream) and the next pad byte
   of a player from the stream (run-length coded, see demo.h). */
#include "sdk.h"
#include "script.h"
#include "demo.h"
#include "player.h"

extern Uint32 DAT_8c174e04;                     /* 8C174E04: the flags of the demonstration (bit 2 is read elsewhere) */
extern Uint8 DAT_8c174e18;                      /* 8C174E18: the setting copied from the demonstration's word 0 */
extern Uint8 DAT_8c174e1c;                      /* 8C174E1C: the player-stock setting */
void rand_seed_set(Uint32 seed);                /* 8C079524 */

/* 8C08674C: the demonstration begins: its settings and seed, the flags, and its stream (5 words in, a byte pointer
   and a count of bytes; no run is held yet) */
void demo_start(DemoHead *d)
{
    Uint32 *w = (Uint32 *)d;

    DAT_8c174e18 = (Uint8)w[0];
    DAT_8c174e1c = (Uint8)w[1];
    ((Uint8 *)&stage_state_q)[2] = DAT_8c174e1c - 1;
    rand_seed_set(w[2]);
    DAT_8c174e04 = w[3];
    stage_state_q.unk_58 = (Sint32)w[4];
    stage_state_q.unk_54 = (Sint32)(w + 5);
    stage_state_q.unk_52 = 0;
}

/* 8C0867A4: the next pad byte of player pl from the stream, its edges after it in player_dir_q: when the run is
   held, the byte again; else a new run (a byte with bit 7 set is one frame, the other bits; else the next byte
   is the run's length), and nothing once the stream is used up (0) */
void demo_input(Uint32 pl)
{
    Sint32 i = (pl & 0xFF) * 2;
    Uint8 old = player_dir_q[i];
    Uint8 v;
    Uint8 *s;

    if (stage_state_q.unk_58 == 0) {
        v = 0;
    } else if (stage_state_q.unk_52 == 0) {
        s = (Uint8 *)stage_state_q.unk_54;
        stage_state_q.unk_51 = *s;
        if ((stage_state_q.unk_51 & 0x80) == 0) {
            stage_state_q.unk_52 = s[1];
            stage_state_q.unk_54 = (Sint32)(s + 2);
            stage_state_q.unk_58 -= 2;
            v = stage_state_q.unk_51;
        } else {
            stage_state_q.unk_51 &= 0x7F;
            stage_state_q.unk_54 = (Sint32)(s + 1);
            stage_state_q.unk_58 -= 1;
            v = stage_state_q.unk_51;
        }
    } else {
        stage_state_q.unk_52 -= 1;
        v = stage_state_q.unk_51;
    }
    player_dir_q[i] = v;
    player_dir_q[i + 1] = ~old & v;
}
