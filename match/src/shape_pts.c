/* shape_pts.c: the points of a shape (its work at +0x604 in the shape task, shape.c): its matrix is saved at +0x4C4, its
   points are set from the tables in the game's data at its place (point_to_field, z zero), and it is drawn with its
   motion at its frame. */
#include "sdk.h"
#include "ikmath.h"

#define SCENE_MODELS (*(Uint8 **)0x8C1E3D2C)    /* 8C1E3D2C: the scene's model set (its +0x8C and +0x94 words) */

extern NJS_POINT3 DAT_8c114298[16];    /* 8C114298: the first shape's sixteen points */
extern NJS_POINT3 DAT_8c114358[12];    /* 8C114358: the second shape's twelve points */
extern NJS_CSHAPELIST *PTR_8c11428c[];  /* 8C11428C: shape lists, by the shape's number */
extern NJS_MOTION *PTR_8c114274[];      /* 8C114274: motions, by the shape's number */
extern NJS_MOTION *PTR_8c114280[];      /* 8C114280: shape motions, by the shape's number */
void FUN_8c07a9fc(Uint32 a, Uint32 b, Sint32 c);       /* 8C07A9FC: the draw's set-up (not yet named) */

/* 8C0C517C: saves the matrix at shape + 0x4C4 */
void shape_matrix_save(Uint8 *shape)
{
    njGetMatrix((NJS_MATRIX *)(shape + 0x4C4));
}

/* 8C0C5190: a shape's first sixteen points: its matrix saved, then each point of the table placed on the screen
   (point_to_field, at 12 bytes a point from +0x6C) with its z zeroed; the matrix's x and y only. */
void shape_points_a(Uint8 *shape)
{
    Sint32 i;

    shape_matrix_save(shape);
    for (i = 0; i < 16; i++) {
        point_to_field(&DAT_8c114298[i], (NJS_POINT2 *)(shape + 0x6C + i * 12));
        *(Uint32 *)(shape + 0x74 + i * 12) = 0;
    }
}

/* 8C0C51F0: a shape's second set of twelve points, the same way, from +0x1B4 (z zeroed at +0x1BC) */
void shape_points_b(Uint8 *shape)
{
    Sint32 i;

    for (i = 0; i < 12; i++) {
        point_to_field(&DAT_8c114358[i], (NJS_POINT2 *)(shape + 0x1B4 + i * 12));
        *(Uint32 *)(shape + 0x1BC + i * 12) = 0;
    }
}

/* 8C0C52AC: draws a shape: the scene's model set, its shape list and its motion, at the frame at +0x1AC */
void shape_draw(Uint8 *shape)
{
    Uint8 n = shape[0x1AA];
    Uint32 *set = (Uint32 *)SCENE_MODELS;
    Float frame = *(Float *)(shape + 0x1AC);
    NJS_CNK_OBJECT *obj = (NJS_CNK_OBJECT *)set[0x94 / 4];

    FUN_8c07a9fc(0x40000001, set[0x8C / 4], (Sint32)obj);
    njSetShapeList(PTR_8c11428c[n]);
    njCnkEasyDrawShapeMotion(obj, PTR_8c114274[n], PTR_8c114280[n], frame);
}
