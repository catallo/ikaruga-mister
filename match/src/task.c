/* task.c: the task system */
#include "sdk.h"
#include "task.h"

/* 8C0792EC */
void task_lists_init(void)
{
    long i;

    for (i = 0; i < 7; i++)
        task_lists[i].head = task_lists[i].tail = 0;
}

/* 8C079314 */
void *task_create(void (*update)(void *), void (*draw)(void *), long size, long list)
{
    Task *t, *prev;

    t = syMalloc(size + sizeof(Task));
    if (t != 0) {
        t->level = 0x80;
        t->dying = 0;
        t->update = update;
        t->draw = draw;
        t->end = 0;
        prev = task_lists[list].tail;
        t->prev = prev;
        t->next = 0;
        if (prev) prev->next = t; else task_lists[list].head = t;
        task_lists[list].tail = t;
        return t + 1;
    }
    return 0;
}

/* 8C079384 */
void task_update_list(long list)
{
    Task *t = task_lists[list].head;

    while (t != 0) {
        if (t->dying != 0) {
            t->dying--;
            if (t->dying == 0) t = task_remove(list, t);
            else t = t->next;
        } else {
            if (t->update != 0) t->update(t + 1);
            t = t->next;
        }
    }
}

/* 8C0793E0 */
#ifndef __MWERKS__
extern int ika_in_draw __attribute__((weak));       /* the port's (host/lib.c): the draw routines are running */
#endif
void task_draw_list(long list)
{
    Task *t;

#ifndef __MWERKS__
    if (&ika_in_draw != 0) ika_in_draw++;
#endif
    for (t = task_lists[list].head; t != 0; t = t->next)
        if (t->dying == 0 && t->draw != 0) t->draw(t + 1);
#ifndef __MWERKS__
    if (&ika_in_draw != 0) ika_in_draw--;
#endif
}

/* 8C079414: returns the task after it */
Task *task_remove(long list, Task *t)
{
    Task *prev, *next;

    if (t->end != 0) t->end(t + 1);
    prev = t->prev;
    next = t->next;
    if (prev != 0) prev->next = next; else task_lists[list].head = next;
    if (next != 0) next->prev = t->prev; else task_lists[list].tail = prev;
    syFree(t);
    return next;
}

/* 8C079474 */
void task_end(void *work)
{
    Task *t = (Task *)work - 1;

    t->dying = 1;
}

/* 8C07947C */
void task_list_end(long list, long level)
{
    Task *t;

    for (t = task_lists[list].head; t != 0; t = t->next)
        if (t->level <= (unsigned char)level && t->dying == 0) t->dying = 1;
}

/* 8C0794B0 */
void task_list_free(long list, long level)
{
    Task *t = task_lists[list].head;

    while (t != 0) {
        if (t->level <= (unsigned char)level) t = task_remove(list, t);
        else t = t->next;
    }
}

/* 8C0794F4 */
void task_list_end_update(long list, void (*update)(void *))
{
    Task *t;

    for (t = task_lists[list].head; t != 0; t = t->next)
        if (t->update == update && t->dying == 0) t->dying = 1;
}
