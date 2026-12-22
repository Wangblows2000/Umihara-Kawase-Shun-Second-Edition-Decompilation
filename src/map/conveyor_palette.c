/* Palette animation of the conveyor belts: two ranges of 8 colors rotate, one
   copy for each direction. */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/map.h"

/* Defined here: reached through $gp */
short gConveyorPalettePhase;

/* Reads the two color ranges from VRAM and prepares their 8 rotations. */
void ConveyorPaletteInit(void) {
    RECT rect;
    short i, j;

    setRECT(&rect, BELT_CLUT_A_X, BELT_CLUT_Y, 8, 1);
    StoreImage(&rect, gConveyorPaletteA);
    setRECT(&rect, BELT_CLUT_B_X, BELT_CLUT_Y, 8, 1);
    StoreImage(&rect, gConveyorPaletteB);
    DrawSync(0);
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            gConveyorPaletteA[i][j] = gConveyorPaletteA[0][(i + j) & 7];
            gConveyorPaletteB[i][j] = gConveyorPaletteB[0][(i + j) & 7];
        }
    }
    gConveyorPalettePhase = 0;
}

/* Advances the rotation by the speed of the belts and uploads both ranges for
   both directions. */
void ConveyorPaletteUpdate(void) {
    RECT rect;

    setRECT(&rect, BELT_CLUT_A_X, BELT_CLUT_Y, 8, 1);
    gConveyorPalettePhase = (gConveyorPalettePhase + BELT_SPEED) & 0x7FF;
    LoadImage(&rect, gConveyorPaletteA[7 - (gConveyorPalettePhase >> 8)]);
    setRECT(&rect, BELT_CLUT_A_X + 0x10, BELT_CLUT_Y, 8, 1);
    LoadImage(&rect, gConveyorPaletteA[gConveyorPalettePhase >> 8]);
    setRECT(&rect, BELT_CLUT_B_X, BELT_CLUT_Y, 8, 1);
    LoadImage(&rect, gConveyorPaletteB[7 - (gConveyorPalettePhase >> 8)]);
    setRECT(&rect, BELT_CLUT_B_X + 0x10, BELT_CLUT_Y, 8, 1);
    LoadImage(&rect, gConveyorPaletteB[gConveyorPalettePhase >> 8]);
}
