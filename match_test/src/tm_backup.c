/* tm_backup.c: the test program's backup memory (tm_backup.h). The backup area is the program's RAM at 8C0BA990:
   the version string, the settings, a table of records and the book-keeping words, set up as the program starts. */
#include "sdk.h"
#include "tm_backup.h"

extern void FUN_8c048afa(void);                          /* 8C048AFA: waits for a hardware flag, then passes on */
extern int strcmp(const char *name, void *work);   /* Sega's library, 8C04A620 */
extern char *strcpy(char *dst, const char *src);         /* 8C04A634 */
extern Uint8 DAT_8c0ba990[];                             /* the backup area (the test program's RAM) */

/* 8C04F62C: waits for the hardware (FUN_8c048afa), then returns 0 */
int tm_backup_wait(void)
{
    FUN_8c048afa();
    return 0;
}

/* 8C04F648: gives the version string and the backup area to Sega's strcmp; returns 0 if it gave 0,
   else -1 */
int tm_backup_probe(void)
{
    if (strcmp("BACKUP.C Ver 1G", DAT_8c0ba990) == 0)
        return 0;
    return -1;
}

/* 8C04F67C: the settings bytes at 0x10 to 0x1A of the backup area, set to the program's values */
void tm_backup_default_settings(void)
{
    DAT_8c0ba990[0x10] = 0;
    DAT_8c0ba990[0x11] = 1;
    DAT_8c0ba990[0x15] = 0;
    DAT_8c0ba990[0x12] = 3;
    DAT_8c0ba990[0x13] = 3;
    DAT_8c0ba990[0x14] = 2;
    DAT_8c0ba990[0x16] = 0;
    DAT_8c0ba990[0x17] = 1;
    DAT_8c0ba990[0x18] = 8;
    DAT_8c0ba990[0x1a] = 0xff;
    DAT_8c0ba990[0x19] = 1;
}

/* 8C04F6E0: fills the table of 16-byte records at the start of the backup area: 4 groups (0 to 3) of 12 columns
   (0 to 11) of 20 rows (0 to 19); a record's address is group * 0xF00 + column * 0x140 + row * 0x10 from 8C0BA990,
   and its fields are at +0x1C (an int, 100000 - 1000 * row), +0x20 and +0x22 (shorts, 20 - row), +0x24 (0 in
   columns 0 and 6, 0xFF in the others), +0x25 to +0x27 ('T', 'R', 'E'), +0x28 (1), +0x29 (12), +0x2A (20) */
void tm_backup_init_table(void)
{
    int group, row, col;
    Uint8 *rec;

    for (group = 0; group < 4; group++) {
        for (row = 0; row < 20; row++) {
            for (col = 0; col < 12; col++) {
                rec = DAT_8c0ba990 + group * 0xf00 + col * 0x140 + row * 0x10;
                *(Sint32 *)(rec + 0x1c) = 100000 - row * 1000;
                if (col == 0 || col == 6)
                    rec[0x24] = 0;
                else
                    rec[0x24] = 0xff;
                rec[0x25] = 'T';
                rec[0x26] = 'R';
                rec[0x27] = 'E';
                *(Sint16 *)(rec + 0x20) = 20 - row;
                *(Sint16 *)(rec + 0x22) = 20 - row;
                rec[0x28] = 1;
                rec[0x29] = 12;
                rec[0x2a] = 20;
            }
        }
    }
}

/* 8C04FA08: the book-keeping words at 0x3C1C to 0x3C2C of the backup area: 0, 0, 0, 0 and -1; then the 21 words
   from 0x3C30 are cleared to 0 */
void tm_backup_clear_counts(void)
{
    int i;

    *(Sint32 *)(DAT_8c0ba990 + 0x3c1c) = 0;
    *(Sint32 *)(DAT_8c0ba990 + 0x3c20) = 0;
    *(Sint32 *)(DAT_8c0ba990 + 0x3c24) = 0;
    *(Sint32 *)(DAT_8c0ba990 + 0x3c28) = 0;
    *(Sint32 *)(DAT_8c0ba990 + 0x3c2c) = -1;
    for (i = 0; i < 21; i++)
        *(Sint32 *)(DAT_8c0ba990 + 0x3c30 + i * 4) = 0;
}

/* 8C04FA74: sets up the backup area as the program starts: the version string is copied in, then the settings,
   the record table and the book-keeping words are set */
void tm_backup_init(void)
{
    strcpy((char *)DAT_8c0ba990, "BACKUP.C Ver 1G");
    tm_backup_default_settings();
    tm_backup_init_table();
    tm_backup_clear_counts();
}
