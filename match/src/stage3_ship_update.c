/* stage3_ship_update.c: stage 3's ships (stage3_ship_make: the work Stage3Ships). Each part's sprite counter goes down a
   frame; the ships' angles about X and Z are set by player 1's direction byte (bits 0 and 1: X one way or the other; bits 2
   and 3: Z); then the parts' sprites are shown: bit 6 of the second byte shows both for 20 frames and ends the update, else
   bit 4 of the first byte shows part 0 for 2 frames and bit 5 of the second shows part 1 for 20. */
#include "sdk.h"
#include "player.h"
#include "stage3_fx.h"

/* 8C0D5390: the ships' update (work: Stage3Ships) */
void stage3_ship_update(void *work)
{
    Stage3Ships *w = work;
    Sint32 i;

    for (i = 0; i < 2; i++) {
        if (w->shown[i] != 0) {
            w->shown[i] = w->shown[i] - 1;
        }
    }
    w->angle_x = 0;
    w->angle_z = 0;
    if ((player_dir_q[0] & 1) != 0) {
        w->angle_x = -4551;
    } else if ((player_dir_q[0] & 2) != 0) {
        w->angle_x = 4551;
    }
    if ((player_dir_q[0] & 4) != 0) {
        w->angle_z = 4551;
    } else if ((player_dir_q[0] & 8) != 0) {
        w->angle_z = -4551;
    }
    if ((player_dir_q[1] & 0x40) != 0) {
        w->shown[1] = 20;
        w->shown[0] = 20;
        return;
    }
    if ((player_dir_q[0] & 0x10) != 0) {
        w->shown[0] = 2;
    }
    if ((player_dir_q[1] & 0x20) != 0) {
        w->shown[1] = 20;
    }
}
