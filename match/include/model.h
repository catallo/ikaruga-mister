/* model.h: the models of the loaded banks and how they are drawn (match/src/model.c) */
#ifndef MODEL_H
#define MODEL_H

#include "sdk.h"

/* the flags every drawing routine of model.c and sprite.c takes first:
   bit 31: models: no clip test, and njControl3D without its 0x100
   bit 30: with the scene's fog (or fade: draw_fog)
   bits 29-28: drawn in a colour of the program's, which others set (mostly its alpha, to fade a thing):
            sprites: bit 29 draw_color_a, bit 28 alone draw_color_b;
            models: njControl3D's 0x10 and the constant material draw_material_a, or with bit 28
            draw_material_b; bit 29 also njControl3D's 0x800 and NJD_FST_UA (use alpha) on every strip
   bit 27: models: left out if njCnkModelClip says the model is off the screen (when bit 31 is clear)
   bit 26: sprites: point sampling, else bilinear
   bits 25-24: sprites: the blending (0 alpha, 1 added, 2 inverse destination colour, 3 left as it is)
   bit 23: sprites: bits 21-16 are added to the texture's number
   bit 16: models: the model's second texture list
   bit 15: models: njControl3D's 0x40
   bit 14: models: the point light is kept (else light_point_off for the mode of bit 1)
   bit 8: sprite_draw_3d: facing the camera
   bits 3-0: models: which of Ninja's drawing routines (0 easy, 1 easy multi, 2 simple, 3 simple multi);
            sprites on the screen: which routine makes the corners (sprite.h) */
#define DRAW_NOCLIP     0x80000000
#define DRAW_FOG        0x40000000
#define DRAW_COLOR_A    0x20000000
#define DRAW_COLOR_B    0x10000000
#define DRAW_COLOR      0x30000000
#define DRAW_CLIP_MODEL 0x08000000

typedef struct ModelEntry {         /* 0x14 bytes: a model of a bank */
    NJS_TEXLIST *tex[2];            /* its textures, and a second set (flag bit 16) */
    NJS_CNK_OBJECT *object;
    Uint32 unk_0c;
    NJS_MOTION **motions;
} ModelEntry;

typedef struct SpriteData {
    Uint32 unk_00;
    NJS_TEXTURE_VTX *quads;         /* four corners a sprite: offsets from its position, and u, v */
} SpriteData;

typedef struct SpriteSet {          /* 8 bytes: the sprites cut from one texture file of a bank */
    Uint32 texnum;                  /* its first texture's number in the bank's list */
    SpriteData *data;
} SpriteSet;

typedef struct Bank {               /* 0x40 bytes: a loaded directory of models and textures ("bank") */
    char name[0x20];
    Sint8 state;                    /* -1 when empty (disc.c's dataset_clear) */
    Uint32 unk_24;
    ModelEntry *models;
    Uint32 nmodels;
    SpriteSet *sprites;
    NJS_TEXLIST texlist;            /* the textures of all its sprite sets */
    Uint32 nsprites;
} Bank;

typedef struct CnkStrips {          /* cnk_strips_open: a model's first strip chunk with UVs */
    Uint32 n;                       /* strips */
    Sint16 *strips;                 /* each: its length (negative: wound the other way), then index, u, v a corner */
} CnkStrips;

typedef struct ModelNode {          /* 0x14 bytes: one object of a model's tree, for drawing it part by part */
    void (*draw)(NJS_CNK_MODEL *model);     /* not 0: draws this part instead of Ninja's routine */
    void (*before)(void *arg);              /* not 0: called with the matrix set, before the part is drawn */
    struct ModelNode *child, *sibling;
    NJS_CNK_OBJECT *object;
} ModelNode;

extern Bank banks[16];           /* the banks (the loader, 8C07F340, fills them; disc.c empties them) */
extern NJS_ARGB draw_material_a;        /* the material of models drawn with flag bit 29 and not 28 */
extern NJS_ARGB draw_material_b;        /* ... with bit 28 */
extern Uint8 model_node_count;
extern Uint8 model_node_index;
extern void (*model_draw_object[4])(NJS_CNK_OBJECT *);
extern Sint32 (*model_draw_model[4])(NJS_CNK_MODEL *);
extern void (*model_draw_motion_fn[4])(const NJS_CNK_OBJECT *, const NJS_MOTION *, Float);

CnkStrips *cnk_strips_open(NJS_CNK_OBJECT *obj);
void cnk_strips_scroll(CnkStrips *s, Sint16 du, Sint16 dv);
void cnk_strips_close(CnkStrips *s);
void draw_fog(Uint32 flags);
Sint32 model_begin(Uint32 flags, NJS_TEXLIST *tex, NJS_CNK_OBJECT *obj);
Sint32 model_draw(Uint32 flags, Uint32 id);
void model_nodes_count(NJS_CNK_OBJECT *obj);
void model_nodes_build(ModelNode *nodes, NJS_CNK_OBJECT *obj);
ModelNode *model_nodes_open(Uint32 id);
void model_nodes_close(ModelNode *nodes);
void model_nodes_walk(ModelNode *n, Sint32 (*draw)(NJS_CNK_MODEL *), void *arg);
Sint32 model_draw_nodes(Uint32 flags, Uint32 id, ModelNode *nodes, void *arg);
void model_nodes_walk_motion(ModelNode *n, Sint32 (*draw)(NJS_CNK_MODEL *), void *arg);
Sint32 model_draw_nodes_motion(Float frame, Uint32 flags, Uint32 id, ModelNode *nodes, void *arg, Sint32 motion);
Sint32 model_draw_motion(Float frame, Uint32 flags, Uint32 id, Sint32 motion);

#endif
