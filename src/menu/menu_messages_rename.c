#include "common.h"
#include "game/input.h"
#include "game/menu.h"

/* rotating name-entry cursor: angle + 2 sprites (shadow + body) */

unsigned int gPadPressed;

short gMenuDialog;
short gMenuDialogClosed;

void DialogShowRenameFailed(void)
{
    gMenuDialog = 0x16;
    gMenuDialogClosed = 6;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(6);
}

void DialogShowRenameDone(void)
{
    gMenuDialog = 0x17;
    gMenuDialogClosed = 6;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(6);
}
