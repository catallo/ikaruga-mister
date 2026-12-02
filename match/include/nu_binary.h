/* nu_binary.h: Njutil's binary files (match/src/nu_binary.c): a file read whole into memory, and the parts of it
   read one at a time with the words they point to fixed up. Sega's NuBinary.h, with the types of match/include/sdk.h */
#ifndef NU_BINARY_H
#define NU_BINARY_H

#include "sdk.h"

Sint8 *nuOpenBinary(const char *fname);
void nuCloseBinary(Sint8 *wbuff);
void *nuReadBinary(Sint8 *wbuff, Uint32 *fpos, Uint32 *ptype);
Uint32 nuSwapCNK(Uint32 cnk);

#endif
