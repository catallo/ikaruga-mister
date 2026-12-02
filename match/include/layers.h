/* layers.h: the stage's layers (match/src/layers.c): three strip sets of a model that scroll (a task on list 0),
   one strip set that scrolls back (list 0), the row of tiles on the ground (list 0) and the horizon's ring of models
   (its draw) */
#ifndef LAYERS_H
#define LAYERS_H

#include "sdk.h"
#include "model.h"

/* the three-strip layer's work: 0xC bytes after the task header (strips3_start): three strip sets of the bank's
   model, scrolled each frame until the stage position passes 2500 */
typedef struct Strips3 {
    CnkStrips *strips[3];
} Strips3;

/* the one-strip layer's work: 8 bytes after the task header (strip_start) */
typedef struct Strip {
    Uint8 unk_00[4];
    CnkStrips *strips;              /* +0x04: the model's strips (cnk_strips_open), scrolled back until 2950 */
} Strip;

/* the horizon's work: 0x10 bytes after the task header (the draw's parameter) */
typedef struct Horizon {
    Uint8 unk_00[4];
    Sint32 angle;                   /* +0x04: the angle its sine moves the ring by */
    Uint8 unk_08[4];
    Float h;                        /* +0x0C: the height (its ring's place) */
} Horizon;

void strips3_draw(void *work);
void strips3_update(void *work);
void strips3_end(void *work);
void strips3_start(void);
void strips3_start_thunk(void);
void strip_draw(void *work);
void strip_update(void *work);
void strip_end(void *work);
void strip_start(void);
void tiles_draw(void *work);
void tiles_update(void *work);
void tiles_start(void);
void layers_start(void);
void horizon_draw(void *work);

#endif
