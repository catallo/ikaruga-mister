/* team_setting.c: the team byte of an object set by the stage setting (team_setting.h). */
#include "sdk.h"
#include "team_setting.h"

extern Uint8 DAT_8c174e18;                  /* 8C174E18: the stage setting (0, 1 or 2; 3 by the backup's default) */

/* 8C0CA368: sets the team byte at +4 of work by the setting: 0 gives 2, 1 gives 1, 2 gives 0; any other setting leaves it */
void team_setting(Uint8 *work)
{
    if (DAT_8c174e18 == 0) {
        work[4] = 2;
    } else if (DAT_8c174e18 == 1) {
        work[4] = 1;
    } else if (DAT_8c174e18 == 2) {
        work[4] = 0;
    }
}
