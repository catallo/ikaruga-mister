/* tm_loop.h: the test program's main routine, the start of the libraries, the frame loop and the end
   (match_test/src/tm_loop.c), and its variables */
#ifndef TM_LOOP_H
#define TM_LOOP_H

#include "sdk.h"

void tm_loop(void);                                     /* 8C04D730 */

extern Sint32 tm_ready;                                 /* 8C0BA398: 1 at start; the frame loop runs while tm_quit is 0 or this is 0 */
extern Sint32 tm_quit;                                  /* 8C0BA39C: cleared before the loop; set by the page, the pad's reset or the tray */
extern void *tm_peripheral;                             /* 8C0BA3A0: the peripheral of port 0 (pdGetPeripheral) */
extern Sint8 *tm_texbuf;                                /* 8C0BA3A4: 0x80000 bytes for nuInitTextureBuffer */
extern NJS_TEXSYSTEM *tm_texsys;                        /* 8C0BA3A8: 0x2800 bytes, for njInitTextureEx */
extern NJS_TEXMANAGE *tm_texmng;                        /* 8C0BA3AC: 0x1800 bytes, for njInitTextureEx */
extern NJS_VERTEX_BUF *tm_vertexbuf;                    /* 8C0BA3B0: 0x40000 bytes (0x1000 vertices), for njInit3D */
extern NJS_MATRIX *tm_matrixbuf;                        /* 8C0BA3B4: 0x800 bytes (32 matrices), for njInitMatrix */
extern NJS_VERTEXBUFFER_INFO tm_vbinfo;                 /* 8C0BA3B8: the vertex buffer's information (pVertexBuffer is its first word) */

#endif
