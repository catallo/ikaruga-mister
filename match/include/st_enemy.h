/* st_enemy.h: an enemy of the ST_OBJ00 bank, made from a stage record (match/src/st_enemy.c): the same work as
   stage_enemy.h's Enemy, its update and draw, and its make. */
#ifndef ST_ENEMY_H
#define ST_ENEMY_H

#include "sdk.h"
#include "stage_enemy.h"

void st_enemy_update(void *work);                           /* 8C0D4608: killed when its event starts, else its kind */
void st_enemy_draw(void *work);                             /* 8C0D4528: its model at its place, with its motion */
Enemy *st_enemy_create(EnemyRec *rec, Uint32 extra);        /* 8C0D4908: the task, its event from the record */

#endif
