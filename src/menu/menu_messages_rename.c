/* Messages after the renaming of a replay file. */
#include "common.h"
#include "game/input.h"
#include "game/menu.h"

/* Defined here: reached through $gp */
u_int gPadPressed;
short gMenuDialog;
short gMenuDialogClosed;

void DialogShowRenameFailed(void) {
    DialogShowMessage(MENU_DLG_RENAME_FAILED, 6);
}

void DialogShowRenameDone(void) {
    DialogShowMessage(MENU_DLG_RENAME_DONE, 6);
}
