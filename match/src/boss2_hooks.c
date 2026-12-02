/* boss2_hooks.c: the second boss's model-node and hit routines (set in boss2_make.c and boss2_main.c). Five node
   before routines save a node's matrix into the boss's work (njGetMatrix, tail-jumped), two more do the same for the
   hit routines, and nodes 1 and 2 set the scale (njScale, tail-jumped). Each is a complete routine of its own: the
   game enters each at its own address. */
#include "sdk.h"
#include "boss2_hooks.h"

/* 8C0A1EE0: node 0's before: its matrix saved at the work's +0x3A8 */
void boss2_node0_before(Uint8 *w)
{
    njGetMatrix((NJS_MATRIX *)(w + 0x3A8));
}

/* 8C0A1EC0: node 1's before: njScale (0, 1, 1, 0) */
void boss2_node1_before(Uint8 *w)
{
    njScale(0, 1.0f, 1.0f, 0.0f);
}

/* 8C0A1ED0: node 2's before: the same scale as node 1 */
void boss2_node2_before(Uint8 *w)
{
    njScale(0, 1.0f, 1.0f, 0.0f);
}

/* 8C0A19E0: node 5's before: its matrix saved at +0x4E8 */
void boss2_node5_before(Uint8 *w)
{
    njGetMatrix((NJS_MATRIX *)(w + 0x4E8));
}

/* 8C0A1CAC: node 6's before: its matrix saved at +0x468 */
void boss2_node6_before(Uint8 *w)
{
    njGetMatrix((NJS_MATRIX *)(w + 0x468));
}

/* 8C0A1DD4: node 7's before: its matrix saved at +0x4A8 */
void boss2_node7_before(Uint8 *w)
{
    njGetMatrix((NJS_MATRIX *)(w + 0x4A8));
}

/* 8C0A1B0C: node 8's before: its matrix saved at +0x528 */
void boss2_node8_before(Uint8 *w)
{
    njGetMatrix((NJS_MATRIX *)(w + 0x528));
}

/* 8C0A1E98: the hit routine of the first part (Boss2Obj's hit_a): the matrix saved at +0x3E8 */
void boss2_hit_a(Uint8 *w)
{
    njGetMatrix((NJS_MATRIX *)(w + 0x3E8));
}

/* 8C0A1EAC: the hit routine of the second part (hit_b): the matrix saved at +0x428 */
void boss2_hit_b(Uint8 *w)
{
    njGetMatrix((NJS_MATRIX *)(w + 0x428));
}
