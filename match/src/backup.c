/* backup.c: the game's backed-up data: its check and defaults (settings, rankings, play records), the settings
   put to use, and the play records kept. The game has this at the end of disc.c's source file */
#include "sdk.h"
#include <string.h>
#include "game.h"
#include "sound.h"
#include "backup.h"

extern Uint8 DAT_8c174e10;
extern Uint8 DAT_8c174e18;
extern Uint8 DAT_8c174e1c;
void snd_set_stereo(void);          /* sndstereo.c (no header yet) */

/* 8C07F7DC: is the backup the game's? 0 yes, -1 no */
Sint32 backup_check(void)
{
    if (strcmp(BACKUP_ID, backup.id) == 0) return 0;
    return -1;
}

/* 8C07F814: the settings' defaults */
void backup_default_settings(void)
{
    backup.unk_10 = 0;
    backup.stereo = 1;
    backup.unk_15 = 0;
    backup.unk_12 = 3;
    backup.unk_13 = 3;
    backup.unk_14 = 2;
    backup.unk_16 = 0;
    backup.unk_17 = 1;
    backup.unk_18 = 8;
    backup.unk_1a = 0xFF;
    backup.unk_19 = 1;
}

/* 8C07F85C: the rankings' defaults: 100000 down to 81000, all by "TRE" */
void backup_default_ranks(void)
{
    Sint32 i, j, k;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 20; j++) {
            for (k = 0; k < 12; k++) {
                backup.rank[i][k][j].score = 100000 - j * 1000;
                if (k == 0 || k == 6)
                    backup.rank[i][k][j].unk_08 = 0;
                else
                    backup.rank[i][k][j].unk_08 = 0xFF;
                backup.rank[i][k][j].name[0] = 'T';
                backup.rank[i][k][j].name[1] = 'R';
                backup.rank[i][k][j].name[2] = 'E';
                backup.rank[i][k][j].unk_04 = 20 - j;
                backup.rank[i][k][j].unk_06 = 20 - j;
                backup.rank[i][k][j].unk_0c = 1;
                backup.rank[i][k][j].unk_0d = 12;
                backup.rank[i][k][j].unk_0e = 20;
            }
        }
    }
}

/* 8C07FAE0: the play records emptied */
void backup_default_records(void)
{
    Sint32 i;

    backup.games = 0;
    backup.time_total = 0;
    backup.time_longest = 0;
    backup.time_games = 0;
    backup.time_shortest = 0xFFFFFFFF;
    for (i = 0; i < 21; i++)
        backup.minutes[i] = 0;
}

/* 8C07FB6C: game_init: the whole backup to its defaults */
void backup_default(void)
{
    strcpy(backup.id, BACKUP_ID);
    backup_default_settings();
    backup_default_ranks();
    backup_default_records();
}

/* 8C07FBA8: game_init calls it after backup_apply; it does nothing */
void backup_stub(void)
{
}

/* 8C07FBAC: game_init: the defaults if the backup is not the game's (then -1), and the settings put to use */
Sint32 backup_apply(void)
{
    Sint32 r;
    Uint8 v;

    r = 0;
    if (backup_check() < 0) {
        backup_default();
        r = -1;
    }
    v = backup.unk_13;
    if (v == 3)
        DAT_8c174e18 = DAT_8c174e14;
    else
        DAT_8c174e18 = v;
    DAT_8c174e1c = backup.unk_12;
    DAT_8c174e10 = backup.unk_14;
    if (backup.stereo)
        snd_set_stereo();
    else
        snd_set_mono();
    return r;
}

/* 8C07FC40: the time played (8C174DF8, frames) added to the records, once (8C174DFC set to -1) */
void backup_add_time(void)
{
    Uint32 s;

    if (DAT_8c174dfc >= 0) {
        s = (Uint32)DAT_8c174df8 / 60;
        if (backup.time_total < 0xFFFFFFFF - s)
            backup.time_total += s;
        else
            backup.time_total = 0xFFFFFFFF;
        DAT_8c174dfc = -1;
    }
}

/* 8C07FC98: a player's game added to the records (its length from 8C174DEC[player]), once (8C174DF4[player]
   set to -1) */
void backup_add_game(Uint8 player)
{
    Uint32 s, m;

    if (DAT_8c174df4[player] >= 0) {
        s = (Uint32)DAT_8c174dec[player] / 60;
        if (backup.games < 0xFFFFFFFF)
            backup.games++;
        if (backup.time_games < 0xFFFFFFFF - s)
            backup.time_games += s;
        else
            backup.time_games = 0xFFFFFFFF;
        if (s > backup.time_longest)
            backup.time_longest = s;
        if (backup.time_shortest > s)
            backup.time_shortest = s;
        m = s / 60;
        if (m > 20)
            m = 20;
        if (backup.minutes[m] < 0xFFFFFFFF)
            backup.minutes[m]++;
        DAT_8c174df4[player] = -1;
    }
}
