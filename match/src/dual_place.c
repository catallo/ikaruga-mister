/* dual_place.c: two parts' places blended from a start to a goal by the progress (dual_place.h). dual_place_one
   blends part i's float place (aim_lerp) and its integer place (aim_lerp of the integer starts and goals, kept as
   integers) while the part is not held; dual_place_all does both parts, and from progress 0x8000 on it sets each
   free part's places to its goal, returning 1. */
#include "sdk.h"
#include "aim.h"
#include "dual_place.h"

/* 8C0A5564: part i's places: its float place is blended from its start to its goal by the progress, and its
   integer place from the integer starts to the integer goals (truncated); a held part is left as it is */
void dual_place_one(Uint8 i, DualPlace *p)
{
    Float a[3];
    Float b[3];
    Float out[3];

    if (p->hold[i] < 0) {
        return;
    }
    aim_lerp(p->place[i], p->start[i], p->goal[i], p->progress);
    a[0] = (Float)p->start_i[i][0];
    a[1] = (Float)p->start_i[i][1];
    a[2] = (Float)p->start_i[i][2];
    b[0] = (Float)p->goal_i[i][0];
    b[1] = (Float)p->goal_i[i][1];
    b[2] = (Float)p->goal_i[i][2];
    aim_lerp(out, a, b, p->progress);
    p->place_i[i][0] = (Sint32)out[0];
    p->place_i[i][1] = (Sint32)out[1];
    p->place_i[i][2] = (Sint32)out[2];
}

/* 8C0A565C: both parts' places. Before progress 0x8000 both are blended (dual_place_one) and 0 is returned; from
   0x8000 on each part that is not held takes its goal as its places, and 1 is returned */
Sint32 dual_place_all(DualPlace *p)
{
    if (p->progress < 0x8000) {
        dual_place_one(0, p);
        dual_place_one(1, p);
        return 0;
    }
    if (p->hold[0] >= 0) {
        p->place[0][0] = p->goal[0][0];
        p->place[0][1] = p->goal[0][1];
        p->place[0][2] = p->goal[0][2];
        p->place_i[0][0] = p->goal_i[0][0];
        p->place_i[0][1] = p->goal_i[0][1];
        p->place_i[0][2] = p->goal_i[0][2];
    }
    if (p->hold[1] >= 0) {
        p->place[1][0] = p->goal[1][0];
        p->place[1][1] = p->goal[1][1];
        p->place[1][2] = p->goal[1][2];
        p->place_i[1][0] = p->goal_i[1][0];
        p->place_i[1][1] = p->goal_i[1][1];
        p->place_i[1][2] = p->goal_i[1][2];
    }
    return 1;
}
