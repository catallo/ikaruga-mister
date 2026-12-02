/* task.h: the task system (NOTES.md, "The game's top level"). Every thing in a scene is a task: this header,
   then its work. task_create returns the work; the header is at work - sizeof(Task). */
#ifndef TASK_H
#define TASK_H

typedef struct Task {
    unsigned char level;        /* 0x80 when made; task_list_end and task_list_free take those up to a level */
    unsigned char dying;        /* counts down each update; at 0 the task is removed (task_end sets 1) */
    unsigned char pad[2];
    void (*update)(void *work);
    void (*draw)(void *work);
    void (*end)(void *work);    /* called as the task is removed */
    struct Task *prev, *next;
} Task;

typedef struct TaskList {
    Task *head, *tail;
} TaskList;

extern TaskList task_lists[7];

void task_lists_init(void);
void *task_create(void (*update)(void *), void (*draw)(void *), long size, long list);
void task_update_list(long list);
void task_draw_list(long list);
Task *task_remove(long list, Task *t);
void task_end(void *work);
void task_list_end(long list, long level);
void task_list_free(long list, long level);
void task_list_end_update(long list, void (*update)(void *));

#endif
