/* sd_e_module.h: the sound library's module ports (match/src/sd_e_module.c, tests in match/tests/sd_e_module.py): the
   check of a module's handle (open when its +0x6C is 1) and its close. */
#ifndef SD_E_MODULE_H
#define SD_E_MODULE_H

#include "sd2_sys.h"

/* the routines of sd_e_module.c, in address order */
SDE_ERR sdModuleCheckPort(void *handle);
SDE_ERR sdModuleOpen(void **handle, Uint32 kind);
SDE_ERR sdModuleClose(void *handle);

#endif
