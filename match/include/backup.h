/* backup.h: the game's backed-up data (match/src/backup.c): its settings, the rankings and the play records,
   with their defaults, and the settings put to use. In the game this is the end of disc.c's source file (its
   "BACKUP.C Ver 1G" ends that file's string pool) */
#ifndef BACKUP_H
#define BACKUP_H

#include "sdk.h"

#define BACKUP_ID "BACKUP.C Ver 1G"

typedef struct RankEntry {      /* 0x10 bytes: a line of a ranking */
    Sint32 score;               /* 100000 down by 1000 a line, by default */
    Sint16 unk_04;              /* 20 - line, by default (the stage or chapter reached?) */
    Sint16 unk_06;              /* the same */
    Uint8 unk_08;               /* 0 in rankings 0 and 6 of each group, 0xFF in the others, by default */
    char name[3];               /* "TRE" (Treasure) by default */
    Uint8 unk_0c;               /* 1 by default */
    Uint8 unk_0d;               /* 12 */
    Uint8 unk_0e;               /* 20 */
    Uint8 pad_0f;
} RankEntry;

typedef struct Backup {         /* 0x3C84 bytes at 8C1E4044 */
    char id[0x10];              /* BACKUP_ID: not there, the defaults are put in */
    Uint8 unk_10;               /* 0 */
    Uint8 stereo;               /* 1: sounds in stereo (snd_set_stereo), 0 mono */
    Uint8 unk_12;               /* 3: copied to 8C174E1C */
    Uint8 unk_13;               /* 3: copied to 8C174E18; 3 means 8C174E14's value instead */
    Uint8 unk_14;               /* 2: copied to 8C174E10 */
    Uint8 unk_15;               /* 0 */
    Uint8 unk_16;               /* 0 */
    Uint8 unk_17;               /* 1 */
    Uint8 unk_18;               /* 8 */
    Uint8 unk_19;               /* 1 (mode_start looks at it) */
    Uint8 unk_1a;               /* 0xFF */
    Uint8 pad_1b;
    RankEntry rank[4][12][20];  /* 4 groups of 12 rankings of 20 lines */
    Uint32 games;               /* games played (stops at 0xFFFFFFFF) */
    Uint32 time_total;          /* seconds of all play (stops at 0xFFFFFFFF), from 8C174DF8 */
    Uint32 time_longest;        /* seconds of the longest game */
    Uint32 time_games;          /* seconds of all games (stops at 0xFFFFFFFF), from a player's 8C174DEC */
    Uint32 time_shortest;       /* seconds of the shortest game (0xFFFFFFFF when none) */
    Uint32 minutes[21];         /* games by their length in minutes (the last: 20 or more) */
} Backup;

extern Backup backup;

Sint32 backup_check(void);
void backup_default_settings(void);
void backup_default_ranks(void);
void backup_default_records(void);
void backup_default(void);
void backup_stub(void);
Sint32 backup_apply(void);
void backup_add_time(void);
void backup_add_game(Uint8 player);

#endif
