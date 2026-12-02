/* boss1_node.c: the first boss's model hooks (match/src/boss1.c's boss1_create sets them in its nodes): routines
   the model's walk calls with the boss's work at some of its nodes, to keep the matrix there (an arm's or the
   core's, then moved up and scaled 2.25 for the spin sprites) or to scale the node to nothing while a part is
   gone; and the draw of the arm's part. */
#include "sdk.h"
#include "model.h"
#include "obj_draw.h"
#include "game.h"
#include "boss1.h"

/* 8C099750: the arm's node: keeps its matrix (+0x1C8), and the matrix scaled 2.25 and moved (1, 0, -1) in +0x288 */
void boss1_node_save_arm(Boss1 *b)
{
    njGetMatrix(&b->m_1c8);
    njPushMatrixEx();
    njScale(0, 2.25f, 2.25f, 2.25f);
    njTranslate(0, 1.0f, 0.0f, -1.0f);
    njGetMatrix(&b->m_288);
    njPopMatrixEx();
}

/* 8C0997BC: the core's node, while the core is on (+0xFF): its matrix (+0x208), and that scaled 2.25 and moved
   (0, 0, -2.5) in +0x248 */
void boss1_node_save_core(Boss1 *b)
{
    if (U8(b->unk_ff) != 0) {
        njGetMatrix(&b->m_core);
        njPushMatrixEx();
        njScale(0, 2.25f, 2.25f, 2.25f);
        njTranslate(0, 0.0f, 0.0f, -2.5f);
        njGetMatrix(&b->m_248);
        njPopMatrixEx();
    }
}

/* 8C099834: the arm's node: scaled to nothing once the arm is hit (+0xAD set) */
void boss1_node_hide_arm(Boss1 *b)
{
    if (U8(b->unk_ad) != 0) {
        njScale(0, 0.0f, 0.0f, 0.0f);
    }
}

/* 8C099858: the core's node: scaled to nothing when the matrix at +0x208 is drawn (+0xFE) and the core is on (+0xFF) */
void boss1_node_hide_core(Boss1 *b)
{
    if (U8(b->unk_fe) != 0 && U8(b->unk_ff) != 0) {
        njScale(0, 0.0f, 0.0f, 0.0f);
    }
}

/* 8C099888: the arm's part, while it is on (+0xAD): its model (bank 3, model 4) drawn at the matrix at +0x1C8 with
   the arm's hit object's flags (+0xBC) */
void boss1_draw_arm(Boss1 *b)
{
    if (U8(b->unk_ad) != 0) {
        njPushMatrixEx();
        njSetMatrix(0, &b->m_1c8);
        obj_model_draw(1, 0x30004, (DrawObj *)&b->hit_arm);
        njPopMatrixEx();
    }
}
