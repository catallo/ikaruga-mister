/* swing.c: a swing, a place that goes up and down a set height and turns at each end (swing.h) */
#include "sdk.h"
#include "swing.h"

/* 8C0B1058: the swing's step: its y goes down 6.75 a frame while its dir is 0 (up while it is 1). Past -11.5 (or
   above 11.5) it is put at -4.75 (or 4.75), its turned byte is cleared and its dir flips */
void swing_step(Swing *s)
{
    if (s->dir == 0) {
        s->y = s->y - 6.75f;
        if (s->y < -11.5f) {
            s->y = -4.75f;
            s->turned = 0;
            s->dir = s->dir ^ 1;
        }
    } else {
        s->y = s->y + 6.75f;
        if (s->y > 11.5f) {
            s->y = 4.75f;
            s->turned = 0;
            s->dir = s->dir ^ 1;
        }
    }
}
