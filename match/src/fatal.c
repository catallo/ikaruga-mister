/* fatal.c: the message that stops the game. A source file of its own in the game: its string pool ("%s",
   8C0DDEFC) is referred to from its start, where attract.c's ends before it */
#include "sdk.h"
#include "text.h"
#include "attract.h"

/* 8C080754: writes a message on the screen and stops there for good (the disc's errors) */
void fatal_msg(char *msg)
{
    njStartDraw();
    text_printf(1.0f, 4.0f, "%s", msg);
    njRender();
    for (;;)
        ;
}
