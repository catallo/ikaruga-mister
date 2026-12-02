/* loader.h: loading a bank (match/src/loader.c): its models, their textures and motions, and its sprite sets,
   from a table of files, at once or in the background by a task. In the game this is the same source file as
   disc.c (one string pool, 8C0DDCEC) */
#ifndef LOADER_H
#define LOADER_H

#include "sdk.h"
#include "model.h"              /* Bank, banks, ModelEntry, SpriteSet, SpriteData */

/* the kinds of a table's entries (bits 3-0 of LoadEntry.kind) */
#define LOAD_MODEL      0       /* a model file (chunks NJCM, NJTL, NMDM ...), then its textures */
#define LOAD_MODEL2     1       /* the same, and the second half of its textures is its second list (tex[1]) */
#define LOAD_SPRITES    2       /* a sprite set's file, and one texture */
#define LOAD_SPRITESN   3       /* a sprite set's file, and bits 23-16 textures (global index from bits 31-24) */
#define LOAD_DIR        4       /* the directory files are read from from now on (name is its number) */
#define LOAD_END        5       /* the end of the table */

typedef struct LoadEntry {      /* 0x10 bytes: one line of a bank's table */
    Sint32 unk_00;              /* -1 in the tables seen */
    Uint32 kind;                /* bits 3-0 LOAD_*; LOAD_SPRITESN: bits 23-16 textures, 31-24 the first's index */
    void *name;                 /* the file's name (LOAD_SPRITES*: 0 for a set without a file; LOAD_DIR: the
                                   directory's number) */
    void *name2;                /* models: their textures' PVM file (0: each texture's own file, as NJTL names
                                   them); sprites: the texture's file */
} LoadEntry;

typedef struct BankLoad {       /* 0x40 bytes: a bank being loaded (a task's work, or allocated) */
    Uint8 async;                /* 1: read in the background, a step a frame (a task); 0: at once */
    Uint8 step;                 /* 0 start, 1 the entries, 2 the sprite sets' textures */
    Uint8 sub;                  /* how far the current entry is */
    Uint8 pad_03;
    Sint32 bank;
    LoadEntry *entry;           /* the entry being done */
    ModelEntry *model;          /* the next model's place */
    SpriteSet *sprite;          /* the next sprite set's place */
    NJS_TEXNAME *texname;       /* the next texture's place in the bank's list */
    Uint32 gindex;              /* the next sprite texture's global index: bank << 8 | set */
    Uint32 texnum;              /* textures named so far */
    char msg[0x20];             /* what went wrong */
} BankLoad;

/* model.h's Bank, with the fields the loader uses where that has padding (0x21, 0x22, 0x24). They belong in
   Bank; until then loader.c declares banks with this type (indexed through a cast, the code is not the game's) */
typedef struct BankL {
    char name[0x20];            /* the name it was loaded under (bank_load does nothing if it is the same) */
    Sint8 state;                /* -1 empty, 0 loaded, 1 waiting for the loader, 2 loading */
    Uint8 done;                 /* entries of its table done */
    Uint8 entries;              /* entries in its table */
    void *owner;                /* in the background: the loading task's work; else a routine called after each
                                   entry, or 0 */
    ModelEntry *models;         /* ModelEntry.unk_0c: how many motions */
    Uint32 nmodels;
    SpriteSet *sprites;
    NJS_TEXLIST texlist;
    Uint32 nsprites;
} BankL;

extern Uint8 bank_busy;         /* 1 while a bank is being loaded: the next waits */
extern Uint8 tex_req_busy;      /* 1 while nuLoadTextureReq has textures in hand */

Sint32 bank_load_model(BankLoad *w);
Sint32 bank_load_sprite(BankLoad *w);
Sint32 bank_load_step(BankLoad *w);
void bank_load_task(void *work);
void bank_load_cancel(void);
Sint32 bank_load(const char *name, Sint32 bank, LoadEntry *table, Sint32 async, void (*callback)(void));
Sint32 bank_load_now(const char *name, Sint32 bank, LoadEntry *table);
Sint32 bank_load_now_cb(const char *name, Sint32 bank, LoadEntry *table, void (*callback)(void));
Sint32 bank_load_bg(const char *name, Sint32 bank, LoadEntry *table);
Sint32 bank_load_ex(Uint8 async, const char *name, Sint32 bank, LoadEntry *table);
Sint8 bank_state(Sint32 n);
void bank_free(Sint32 n);

#endif
