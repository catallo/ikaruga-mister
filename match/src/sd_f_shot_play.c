/* sd_f_shot_play.c: playing a one-shot sound (Sega's sg_sd2: sdShotPlay). */
#include "sd_f_shot.h"

/* the host command of a play (8C12E924): its word (0x11), the port's number, the bank, the data's number, and the
   priority shifted left by 3 */
typedef struct {
    Uint32 id;
    Uint8 port;
    Sint8 bank;
    Sint8 list;
    Uint8 pri;
} SD_F_CMD_PLAY;
extern SD_F_CMD_PLAY DAT_8c12e924;

/* sdSndMemBlockGetMap (8C063EE4, the bank's sound memory address and size) */
extern SDE_ERR sdSndMemBlockGetMap(const SDE_DATA_TYPE bank_type, const Sint8 bank_num, Sint32 *allocate_ptr,
                                   Sint32 *allocate_sz);

/* 8C063670: plays one-shot data number list_num of the one-shot bank bank_num on a port, at the priority (0 to 31,
   0 the highest). NO_INIT without the library's state, HANDLE_NULL for a null handle, PRM_OVER_RANGE for a negative
   number or a priority above 31, BANK_NO_MAPPING when the bank is not in sound memory. The host command goes out
   through the queue. The error goes to the trap */
SDE_ERR sdShotPlay(SDSHOT handle, Sint8 bank_num, Sint8 list_num, Sint8 priority)
{
    SDE_ERR err = 0;
    Sint32 map_ptr;
    Sint32 map_sz;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (bank_num < 0 || list_num < 0 || priority < 0 || priority > 31) {
        err = SDE_ERR_PRM_OVER_RANGE;
    } else {
        err = sdSndMemBlockGetMap(SDE_DATA_TYPE_SHOT_BANK, bank_num, &map_ptr, &map_sz);
        if (err == 0) {
            if (map_ptr == 0 || map_sz == 0) {
                err = SDE_ERR_BANK_NO_MAPPING;
            } else {
                DAT_8c12e924.id = 0x11;
                DAT_8c12e924.port = SD_F_SHOT_PORT(handle);
                DAT_8c12e924.bank = bank_num;
                DAT_8c12e924.list = list_num;
                DAT_8c12e924.pri = (Uint8)(priority << 3);
                err = FUN_8c05eb6c(&DAT_8c12e924);
            }
        }
    }
    if (err) sdSysErrTrap((void *)0x8C063670, err);
    return err;
}
