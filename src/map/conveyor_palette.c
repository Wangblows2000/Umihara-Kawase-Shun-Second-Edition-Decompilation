#include "common.h"
#include "psyq/libgpu.h"
#include "game/map.h"

short gConveyorPalettePhase;

void ConveyorPaletteInit(void) {
    RECT r;
    short i, j;

    r.x = 0xC8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    StoreImage(&r, gConveyorPaletteA);
    r.x = 0xE8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    StoreImage(&r, gConveyorPaletteB);
    DrawSync(0);
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            gConveyorPaletteA[i][j] = gConveyorPaletteA[0][(i + j) & 7];
            gConveyorPaletteB[i][j] = gConveyorPaletteB[0][(i + j) & 7];
        }
    }
    gConveyorPalettePhase = 0;
}

void ConveyorPaletteUpdate(void) {
    RECT r;

    r.x = 0xC8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    gConveyorPalettePhase = (gConveyorPalettePhase + 0xA0) & 0x7FF;
    LoadImage(&r, gConveyorPaletteA[7 - (gConveyorPalettePhase >> 8)]);
    r.x = 0xD8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    LoadImage(&r, gConveyorPaletteA[gConveyorPalettePhase >> 8]);
    r.x = 0xE8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    LoadImage(&r, gConveyorPaletteB[7 - (gConveyorPalettePhase >> 8)]);
    r.x = 0xF8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    LoadImage(&r, gConveyorPaletteB[gConveyorPalettePhase >> 8]);
}
