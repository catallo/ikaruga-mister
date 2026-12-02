/* nla_flags.h: the NAOMI library's system flags (match/src/nla_flags.c): the country, the sound, the monitor, the
   display mode and the game ID, kept in the EEPROM's five bytes, and the boot ROM's release check */
#ifndef NLA_FLAGS_H
#define NLA_FLAGS_H

#include "sdk.h"

/* the library's data (8C13BD78 to 8C13BD80 and the DIP switch): the flags, as the game reads them */
extern Sint32 DAT_8c13bd78;         /* 1 when the boot ROM is the release one (set by the board check, 8C072854) */
extern Uint8 DAT_8c13bd7c;          /* nlaDIPSwitch: the DIP switches' bits (bit 0: the display mode) */
extern NLA_SYSTEM_FLAG DAT_8c13bd80;    /* NLA_SYSTEM_FLAG: nlaGetSystemFlag's record */

Sint32 nla_sysflag_check(NLA_SYSTEM_FLAG *flag);
Sint32 nla_sysflag_unpack(const Uint8 *src, NLA_SYSTEM_FLAG *flag, Sint32 country);
void nla_sysflag_pack(const NLA_SYSTEM_FLAG *flag, Uint8 *dst);

#endif
