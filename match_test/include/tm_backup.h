/* tm_backup.h: the test program's backup memory (match_test/src/tm_backup.c) */
#ifndef TM_BACKUP_H
#define TM_BACKUP_H

int tm_backup_wait(void);                /* 8C04F62C */
int tm_backup_probe(void);               /* 8C04F648 */
void tm_backup_default_settings(void);   /* 8C04F67C */
void tm_backup_init_table(void);         /* 8C04F6E0 */
void tm_backup_clear_counts(void);       /* 8C04FA08 */
void tm_backup_init(void);               /* 8C04FA74 */

#endif
