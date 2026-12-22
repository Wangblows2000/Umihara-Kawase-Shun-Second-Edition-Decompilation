#include "common.h"
#include "game/file.h"
#include "game/gimmick.h"
#include "game/main.h"
#include "game/map.h"
#include "game/sprite.h"
#include "game/stage.h"

unsigned char *gMapShapes; /* map layer A (tile bytes), row stride gMapWidth */
unsigned char *gMapAttrs; /* map layer B (collision?) */
short gMapWidth; /* map row stride (tiles) */

int *gGimmickPrims; /* primitive buffer */
short gGimmickPrimUsed; /* primitive buffer index (words) */
short gDrawBufferIndex; /* current OT */

short gMapHeight; /* map height */

void GimmickInit(void)
{
    short i;
    short j;
    char pad[8];

    for (i = 0; i < 4; i++) {
        gPegRows[i].flags = 0;
        for (j = 0; j < 8; j++) {
            gPegRows[i].width[j] = 0;
        }
    }
    for (i = 0; i < 16; i++) {
        gLoopLifts[i].flags = 0;
        for (j = 0; j < 8; j++) {
            gLoopLifts[i].height[j] = 0;
        }
    }
    for (i = 0; i < 16; i++) {
        gPistons[i].flags = 0;
        for (j = 0; j < 8; j++) {
            gPistons[i].height[j] = 0;
        }
    }
    for (i = 0; i < 8; i++) {
        gLoadLifts[i].flags = 0;
        for (j = 0; j < 8; j++) {
            gLoadLifts[i].height[j] = 0;
        }
    }
    for (i = 0; i < 8; i++) {
        gTallLoadLifts[i].flags = 0;
        for (j = 0; j < 8; j++) {
            gTallLoadLifts[i].height[j] = 0;
        }
    }
    for (i = 0; i < 0x100; i++) {
        gTileAttrFlags[i] = 0;
        gTileAttrMoveX[i] = 0;
        gTileAttrSpeedAccum[i] = 0;
        gTileAttrBeltSpeed[i] = 0;
    }
    gTileAttrFlags[0x10] = 3;
    gTileAttrFlags[0x11] = 3;
    gTileAttrFlags[0x12] = 4;
    gTileAttrFlags[0x13] = 4;
    gTileAttrBeltSpeed[0x14] = 0xA0;
    gTileAttrBeltSpeed[0x15] = -0xA0;
    gTileAttrFlags[0x27] = 4;
    gTileAttrFlags[0x2F] = 4;
}

int *gTrapFile;
int gActiveGimmickKinds;
short gWaterPhase;
short gWaterMode;
short gWaterBaseLevel;
short gWaterLevel;
short gPrevWaterLevel;
short gMapPixelHeight;
SpriteDef *gWaterSprite;

static inline short GimmickGetSprite(short *tbl, short k)
{
    if (k != 0 && tbl[k] == -1) {
        tbl[k] = SpriteSetLoad((char *)gTrapFile + gTrapFile[k]);
    }
    return tbl[k];
}

void GimmickLoadSprites(void)
{
    short tbl[256];
    short i;
    unsigned short h;

    for (i = 0; i < 256; i++) {
        tbl[i] = -1;
    }
    gTrapFile = FileLoad("\\U3TRAP.BIN;1", 0);
    gActiveGimmickKinds = 0;
    for (i = 0; i < 4; i++) {
        if (gPegRows[i].flags != 0) {
            gPegRows[i].spriteIndex = GimmickGetSprite(tbl, (i & 1) + 0x10);
            gActiveGimmickKinds |= 1;
        }
    }
    for (i = 0; i < 16; i++) {
        if (gLoopLifts[i].flags != 0) {
            gLoopLifts[i].spriteIndex = GimmickGetSprite(tbl, 8);
            gActiveGimmickKinds |= 2;
        }
    }
    for (i = 0; i < 16; i++) {
        if (gPistons[i].flags != 0) {
            gPistons[i].spriteIndex = GimmickGetSprite(tbl, (i & 1) + 0xC);
            gActiveGimmickKinds |= 0x10;
        }
    }
    for (i = 0; i < 8; i++) {
        if (gLoadLifts[i].flags != 0) {
            gLoadLifts[i].spriteIndex = GimmickGetSprite(tbl, 8);
            gActiveGimmickKinds |= 4;
        }
    }
    for (i = 0; i < 8; i++) {
        if (gTallLoadLifts[i].flags != 0) {
            gTallLoadLifts[i].spriteIndex = GimmickGetSprite(tbl, 9);
            gActiveGimmickKinds |= 8;
        }
    }
    gWaterPhase = 0;
    gWaterMode = (gStageDefs[gStageIndex].water & 0x8000) != 0;
    h = gStageDefs[gStageIndex].water & 0x7FFF;
    gWaterLevel = gPrevWaterLevel = gWaterBaseLevel = gMapPixelHeight - h;
    gWaterSprite = &gSpriteDefs[SpriteSetLoad((char *)gTrapFile + gTrapFile[gWaterMode + 2])];
    FileRelease(gTrapFile);
}

/* clears a vertical run of map cells equal to idx; returns the run length */
static inline short MapClearAttrColumn(short off, short y, short idx)
{
    short n;

    for (n = 0; y + n < gMapHeight; n++) {
        if (gMapShapes[off] != 0) {
            break;
        }
        if (gMapAttrs[off] != idx) {
            break;
        }
        gMapAttrs[off] = 0;
        off += ((unsigned short)gMapWidth);
    }
    return n;
}

void LoopLiftAdd(short x, int y, short idx)
{
    unsigned char *q;
    short a;
    short b;
    int c;
    short n;
    Lift *o;
    short xx;
    short yy;
    short ii;

    xx = x;
    yy = y;
    ii = idx;
    q = (unsigned char *)((short)(x + y * ((unsigned short)gMapWidth)) + (int)gMapAttrs);
    a = q[1];
    if (a == 0) {
        a = 0x100;
    }
    if (a < 0x30) {
        a = 0x30;
    }
    b = q[2] % a;
    c = q[3];
    q[3] = 0;
    q[2] = 0;
    q[1] = 0;
    n = MapClearAttrColumn(x + y * ((unsigned short)gMapWidth), y, idx);
    o = &gLoopLiftsById[ii];
    if (!(o->flags & 0x8000)) {
        o->flags = 0x8000;
        if (c == 0) {
            c = 0x40;
        }
        o->speedAccum = 0;
        o->travel = 0;
    }
    {
        short cc = c;
        short nn = n;
        short k;

        if (cc != 0 && cc < 0x81) {
            o->speed = (ii - 0x20 < 8) ? (cc * 2) : (cc * -2);
        }
        for (k = 0; k < 8; k++) {
            if (o->height[k] == 0) {
                break;
            }
        }
        if (k < 8) {
            o->height[k] = nn + 2;
            o->tileX[k] = xx;
            o->tileY[k] = yy - 1;
            o->spacing[k] = a;
            o->pos[k] = b;
            if (o->travel < o->height[k]) {
                o->travel = o->height[k];
            }
        }
    }
}

/* Clears the tiles at (x, y) and in the row below, and adds the spot to object
 * idx (starting the object if it was not in use).
 * `a = q[1]` reads the byte after it was cleared, so a is always 0 and
 * o->a[0] is never set here (LoopLiftAdd reads the same byte before clearing
 * it). The target proves that variable: it sets $t6 to 0 and never uses it.
 * The order of the clear and the read is inferred from that. */
void LoadLiftAdd(short x, int y, short idx)
{
    unsigned char *q;
    unsigned char *q2;
    short off0;
    short a;
    short b;
    short s;
    short ny;
    short c;
    short n;
    Lift *o;
    short yy;
    short ii;

    yy = y;
    ii = idx;
    off0 = x + y * ((unsigned short)gMapWidth);
    q = (unsigned char *)(off0 + (int)gMapAttrs);
    q2 = (unsigned char *)(off0 + (short)((unsigned short)gMapWidth) + (int)gMapAttrs);
    b = q[2];
    s = (signed char)q2[1] * 2;
    c = q2[2];
    q2[2] = 0;
    q2[1] = 0;
    q[2] = 0;
    q[1] = 0;
    a = q[1];
    n = MapClearAttrColumn(x + y * ((unsigned short)gMapWidth), y, idx);
    if (ii < 0x48) {
        o = &gLoadLiftsById[ii];
    } else {
        o = &gTallLoadLiftsById[ii];
    }
    if (!(o->flags & 0x8000)) {
        o->flags = 0x8000;
        o->speed = 0;
        o->speedAccum = 0;
        o->restSpeed = 0;
        o->maxSpeed = 0x100;
        o->travel = 0;
        o->spacing[0] = 0;
        o->pos[0] = 0;
    }
    {
        short k;

        if (c != 0) {
            o->maxSpeed = c;
        }
        if (s != 0) {
            o->speed = s;
            o->restSpeed = s;
        }
        if (a != 0) {
            o->spacing[0] = a;
        }
        if (b != 0) {
            o->pos[0] = b;
        }
        for (k = 0; k < 8; k++) {
            if (o->height[k] == 0) {
                break;
            }
        }
        if (k < 8) {
            o->height[k] = n + 2;
            o->tileX[k] = x;
            o->tileY[k] = yy - 1;
            if (o->spacing[0] != 0) {
                o->travel = 0;
                return;
            }
            if (o->travel < o->height[k]) {
                o->travel = o->height[k];
            }
        }
    }
}

void PistonAdd(short x, int y, short idx)
{
    unsigned char *q;
    short a;
    short b;
    short c;
    short d;
    short n;
    Piston *o;
    short yy;
    short ii;

    yy = y;
    ii = idx;
    q = (unsigned char *)((short)(x + y * ((unsigned short)gMapWidth)) + (int)gMapAttrs);
    a = q[1];
    b = q[2];
    c = q[3];
    d = q[4];
    q[1] = q[2] = q[3] = q[4] = 0;
    n = MapClearAttrColumn(x + y * ((unsigned short)gMapWidth), y, idx);
    o = &gPistonsById[ii];
    {
        short m = n;
        short aa;
        short k;

        if (!(o->flags & 0x8000)) {
            o->flags = 0x8000;
            o->speed = 0x80;
            o->speedAccum = 0;
            o->pos = 0;
            o->stroke = 0;
            o->pauseRetracted = o->pauseExtended = 0x10;
            o->pauseTimer = 0;
        }
        if (o->stroke < (m + 2) * 8) {
            o->stroke = (m + 2) * 8;
        }
        aa = a;
        if (aa != 0 && aa < 0x81) {
            o->speed = aa * 2;
        }
        if (b != 0) {
            o->pauseTimer = b;
        }
        if (c != 0) {
            o->pauseRetracted = c;
        }
        if (d != 0) {
            o->pauseExtended = d;
        }
        for (k = 0; k < 8; k++) {
            if (o->height[k] == 0) {
                break;
            }
        }
        if (k < 8) {
            o->height[k] = m + 2;
            o->tileX[k] = x;
            o->tileY[k] = yy - 1;
        }
    }
}

/* The pair index (ii & 0xFE) is computed before the flags test (found with
 * decomp-permuter); computed inside the if, n and flag swap $a3/$t0. */
static inline short MapClearAttrRow(short off, short x, short idx)
{
    short n;

    for (n = 0; x + n < (short)((unsigned short)gMapWidth); n++) {
        if (gMapShapes[off] != 0) {
            break;
        }
        if (gMapAttrs[off] != idx) {
            break;
        }
        gMapAttrs[off] = 0;
        off++;
    }
    return n;
}

void PegRowAdd(short x, int y, short idx)
{
    unsigned char *q;
    short c0;
    short c1;
    short c2;
    short c3;
    short c4;
    short n;
    short flag;
    short pair;
    PegRow *o;
    short xx;
    short yy;
    short ii;

    xx = x;
    yy = y;
    ii = idx;
    q = &gMapAttrs[(short)(((unsigned short)gMapWidth) + (x + y * ((unsigned short)gMapWidth)))];
    c0 = q[0];
    if (c0 == 0) {
        c0 = 0x100;
    }
    c1 = (signed char)q[1];
    c2 = q[2];
    if (c2 < 0x10) {
        c2 = 0x10;
    }
    c3 = q[3];
    if (c3 < 0x10) {
        c3 = 0x10;
    }
    c4 = q[4];
    q[0] = q[1] = q[2] = q[3] = q[4] = 0;
    n = MapClearAttrRow(x + y * ((unsigned short)gMapWidth), x, idx);
    flag = gMapShapes[yy * (short)((unsigned short)gMapWidth) + xx - (short)((unsigned short)gMapWidth)] == 0;
    o = &gPegRowsById[ii];
    pair = ii & 0xFE;
    if (!(o->flags & 0x8000)) {
        o->flags = 0x8000;
        gTileAttrMoveY[pair] = -1;
        gTileAttrMoveY[pair + 1] = 1;
    }
    {
        short k;

        for (k = 0; k < 8; k++) {
            if (o->width[k] == 0) {
                break;
            }
        }
        if (k < 8) {
            o->width[k] = n;
            o->tileX[k] = xx;
            o->tileY[k] = yy;
            o->standing[k] = flag;
            o->speed[k] = c0;
            o->speedAccum[k] = 0;
            o->phaseStep[k] = c1;
            o->sinkPhase[k] = c2;
            o->period[k] = c2 + c3;
            o->phase[k] = c4;
        }
    }
}

void GimmickUpdateAll(void)
{
    short i;

    for (i = 0; i < 0x100; i++) {
        if (gTileAttrBeltSpeed[i] != 0) {
            gTileAttrSpeedAccum[i] += gTileAttrBeltSpeed[i];
            if (gTileAttrSpeedAccum[i] >= 0x100) {
                gTileAttrSpeedAccum[i] &= 0xFF;
                if (gTileAttrBeltSpeed[i] >= 0) {
                    gTileAttrMoveX[i] = 1;
                } else {
                    gTileAttrMoveX[i] = -1;
                }
            } else {
                gTileAttrMoveX[i] = 0;
            }
        }
    }
    if (gActiveGimmickKinds & 1) {
        for (i = 0; i < 4; i++) {
            if (gPegRows[i].flags & 0x8000) {
                PegRowUpdate(&gPegRows[i], (short)(i + 0x1C));
            }
        }
    }
    if (gActiveGimmickKinds & 2) {
        for (i = 0; i < 16; i++) {
            if (gLoopLifts[i].flags & 0x8000) {
                LoopLiftUpdate((Lift *)&gLoopLifts[i], i + 0x20);
            }
        }
    }
    if (gActiveGimmickKinds & 0x10) {
        for (i = 0; i < 16; i++) {
            if (gPistons[i].flags & 0x8000) {
                if (i < 8) {
                    FloorPistonUpdate(&gPistons[i], i + 0x30);
                } else {
                    CeilingPistonUpdate(&gPistons[i], i + 0x30);
                }
            }
        }
    }
    if (gActiveGimmickKinds & 4) {
        for (i = 0; i < 8; i++) {
            if (gLoadLifts[i].flags & 0x8000) {
                LoadLiftUpdate(&gLoadLifts[i], i + 0x40, 0x18);
            }
        }
    }
    if (gActiveGimmickKinds & 8) {
        for (i = 0; i < 8; i++) {
            if (gTallLoadLifts[i].flags & 0x8000) {
                LoadLiftUpdate(&gTallLoadLifts[i], i + 0x48, 0x30);
            }
        }
    }
}

void GimmickDrawAll(void)
{
    short i;

    gGimmickPrimUsed = 0;
    gGimmickPrims = gGimmickPrimBuffers[gDrawBufferIndex];
    if (gActiveGimmickKinds & 1) {
        for (i = 0; i < 4; i++) {
            if (gPegRows[i].flags & 0x8000) {
                PegRowDraw(&gPegRows[i], i + 0x1C);
            }
        }
    }
    if (gActiveGimmickKinds & 2) {
        for (i = 0; i < 16; i++) {
            if (gLoopLifts[i].flags & 0x8000) {
                LoopLiftDraw((Lift *)&gLoopLifts[i], i + 0x20);
            }
        }
    }
    if (gActiveGimmickKinds & 0x10) {
        for (i = 0; i < 16; i++) {
            if (gPistons[i].flags & 0x8000) {
                if (i < 8) {
                    FloorPistonDraw(&gPistons[i], i + 0x30);
                } else {
                    CeilingPistonDraw(&gPistons[i], i + 0x30);
                }
            }
        }
    }
    if (gActiveGimmickKinds & 4) {
        for (i = 0; i < 8; i++) {
            if (gLoadLifts[i].flags & 0x8000) {
                LoadLiftDraw(&gLoadLifts[i], i + 0x40, 0x18);
            }
        }
    }
    if (gActiveGimmickKinds & 8) {
        for (i = 0; i < 8; i++) {
            if (gTallLoadLifts[i].flags & 0x8000) {
                TallLoadLiftDraw(&gTallLoadLifts[i], i + 0x48, 0x30);
            }
        }
    }
}
