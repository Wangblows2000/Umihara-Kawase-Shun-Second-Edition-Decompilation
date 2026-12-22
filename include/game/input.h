/* Pad buttons and the button state of the game. */
#ifndef GAME_INPUT_H
#define GAME_INPUT_H

#include "psyq/types.h"

/* Bits of PadRead. The VSync handler moves triangle to cross and circle to
   square, so the game sees PAD_CANCEL and PAD_CONFIRM for either button. */
#define PAD_L2 0x0001
#define PAD_R2 0x0002
#define PAD_L1 0x0004
#define PAD_R1 0x0008
#define PAD_TRIANGLE 0x0010
#define PAD_CIRCLE 0x0020
#define PAD_CANCEL 0x0040  /* cross or triangle */
#define PAD_CONFIRM 0x0080 /* square or circle */
#define PAD_SELECT 0x0100
#define PAD_START 0x0800
#define PAD_UP 0x1000
#define PAD_RIGHT 0x2000
#define PAD_DOWN 0x4000
#define PAD_LEFT 0x8000
#define PAD_DIRECTIONS 0xF000

extern u_int gPadRaw;     /* buttons held, read in the VSync handler, triangle and circle merged */
extern u_int gPadHeld;    /* buttons held in this frame; in the stage loop also from a replay */
extern u_int gPadPressed; /* buttons newly pressed in this frame; the menus add an auto-repeat */
extern u_int gPadHeldCopy; /* copy of gPadRaw made by the menus, never read */

#endif /* GAME_INPUT_H */
