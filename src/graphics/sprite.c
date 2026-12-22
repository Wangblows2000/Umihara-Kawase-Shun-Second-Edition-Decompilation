/* Drawing of object sprites: normal, turned, scaled, distorted and shaded, as packets in gSpritePackets.
   Also the loading of the sprite sets that the object types of a stage need. */

#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/main.h"
#include "game/object.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

/* Defined here: reached through $gp */
short gSpritePacketPos;
short gDrawBufferIndex;
SpriteDef *gStunStarSprites;
int gEnemyFileName;
char gEnemyFileIndex;
short gEnemyLoad;

/* Returns the first sprite of a set of U3TEKI.BIN and loads it the first time (ObjectLoadSpriteFile, inline).
   cache: first sprite of each set, -1 = not loaded. */
static inline short ObjectLoadSpriteSet(short *cache, short setIndex) {
    void *data;

    if (setIndex != 0 && cache[setIndex] == -1) {
        gEnemyFileIndex = setIndex;
        data = FileLoad((char *)&gEnemyFileName, NULL);
        cache[setIndex] = SpriteSetLoad(data);
        FileRelease(data);
    }
    EnemySpawnReset();
    return cache[setIndex];
}

/* Adds an object to gEnemyLoad if its type is one of those that appear again and again (EnemyLoadAdd, inline). */
static inline void ObjectAddPopulation(Object *obj) {
    short i;

    for (i = 0; i < STAGE_ENEMY_TYPE_COUNT; i++) {
        if (obj->type == gStageDefs[gStageIndex].enemyTypes[i]) {
            gEnemyLoad += gStageDefs[gStageIndex].spawnWeights[i];
            return;
        }
    }
}

/* Loads the sprite sets of all object types that the stage needs: those already marked, the ones that every stage
   uses, their splashes and the types that appear again and again. Then adds up the weights of the enemies that are
   there in gEnemyLoad. */
void ObjectLoadGraphics(void) {
    short cache[0x100];
    short i, j, k;

    ObjectDefMarkNeeded(OBJ_TYPE_STUN_STARS);
    ObjectDefMarkNeeded(OBJ_TYPE_PUFF);
    ObjectDefMarkNeeded(OBJ_TYPE_SPLASH_MEDIUM);
    for (i = 0; i < OBJECT_DEF_COUNT; i++) {
        if ((gObjectDefs[i].loadFlags & OBJ_DEF_NEEDED) && gObjectDefs[i].splashKind != 0) {
            ObjectDefMarkNeeded(gObjectDefs[i].splashKind + OBJ_TYPE_SPLASH_FIRST);
        }
    }
    for (i = 0; i < STAGE_ENEMY_TYPE_COUNT; i++) {
        if ((j = gStageDefs[gStageIndex].enemyTypes[i]) != 0) {
            ObjectDefMarkNeeded(j);
        }
    }
    for (i = 0; i < 0x100; i++) {
        cache[i] = -1;
    }
    for (i = OBJECT_DEF_COUNT - 1; i >= 0; i--) {
        if ((gObjectDefs[i].loadFlags & OBJ_DEF_NEEDED) && (k = gObjectDefs[i].spriteFile) >= 0) {
            gObjectDefs[i].spriteBase = ObjectLoadSpriteSet(cache, k);
        }
    }
    DrawSync(0);
    gStunStarSprites = &gSpriteDefs[gObjectDefs[OBJ_TYPE_STUN_STARS].spriteBase];
    gEnemyLoad = 0;
    for (i = 0; i < OBJECT_MAX; i++) {
        if (gObjects[i].flags & OBJ_ACTIVE) {
            ObjectAddPopulation(&gObjects[i]);
        }
    }
}

#define SPRITE_PRIM_SIZE(type) (sizeof(type) / sizeof(short)) /* in shorts, as gSpritePacketPos */

/* Draws a sprite at the screen position (x, y). */
void *SpriteDraw(void *ot, short x, short y, short flags, SpriteDef *sprite) {
    POLY_FT4 *poly;
    short left, top, w, h;
    short pos;

    w = sprite->w;
    h = sprite->h;
    top = sprite->y + y;
    if (top + sprite->h < 0 || top >= SCREEN_HEIGHT) {
        return NULL;
    }
    if (flags & SPRITE_FACING_LEFT) {
        left = x + sprite->x;
        if (left + w < 0 || left >= SCREEN_WIDTH) {
            return NULL;
        }
    } else {
        left = x - sprite->x;
        if (left < 0 || left - w >= SCREEN_WIDTH) {
            return NULL;
        }
    }
    pos = gSpritePacketPos;
    if (pos + SPRITE_PRIM_SIZE(POLY_FT4) > SPRITE_PACKET_SIZE) {
        return NULL;
    }
    gSpritePacketPos = pos + SPRITE_PRIM_SIZE(POLY_FT4);
    poly = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][pos];
    SetPolyFT4(poly);
    SetShadeTex(poly, 1);
    SetSemiTrans(poly, 0);
    if (flags & SPRITE_FACING_LEFT) {
        poly->x0 = left;
        poly->y0 = top;
        poly->x1 = left + w - 1;
        poly->y1 = top;
        poly->x2 = left;
        poly->y2 = top + h - 1;
        poly->x3 = left + w - 1;
        poly->y3 = top + h - 1;
        poly->u0 = sprite->u;
        poly->v0 = sprite->v;
        poly->u1 = sprite->u + w - 1;
        poly->v1 = sprite->v;
        poly->u2 = sprite->u;
        poly->v2 = sprite->v + h - 1;
        poly->u3 = sprite->u + w - 1;
        poly->v3 = sprite->v + h - 1;
    } else {
        poly->x0 = left;
        poly->y0 = top;
        poly->x1 = left - w + 1;
        poly->y1 = top;
        poly->x2 = left;
        poly->y2 = top + h - 1;
        poly->x3 = left - w + 1;
        poly->y3 = top + h - 1;
        poly->u0 = sprite->u;
        poly->v0 = sprite->v;
        poly->u1 = sprite->u + w - 1;
        poly->v1 = sprite->v;
        poly->u2 = sprite->u;
        poly->v2 = sprite->v + h - 1;
        poly->u3 = sprite->u + w - 1;
        poly->v3 = sprite->v + h - 1;
    }
    poly->tpage = sprite->tpage;
    poly->clut = sprite->clut;
    AddPrim(ot, poly);
    return poly;
}

/* Draws a sprite turned by quarters * 90 degrees around (x, y), clockwise. */
void *SpriteDrawQuarterTurn(ot, x, y, flags, sprite, quarters)
    void *ot;
    short x;
    short y;
    short flags;
    SpriteDef *sprite;
    short quarters;
{
    POLY_FT4 *poly;
    short w, h;
    short pos;
    short left, top, right, bottom;
    short dx0, dx1, dx2, dx3;

    h = sprite->h;
    w = sprite->w;
    if (y < -0x20 || y >= SCREEN_HEIGHT + 0x20) {
        return NULL;
    }
    if (x < -0x20 || x >= SCREEN_WIDTH + 0x20) {
        return NULL;
    }
    pos = gSpritePacketPos;
    if (pos + SPRITE_PRIM_SIZE(POLY_FT4) > SPRITE_PACKET_SIZE) {
        return NULL;
    }
    gSpritePacketPos = pos + SPRITE_PRIM_SIZE(POLY_FT4);
    poly = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][pos];
    SetPolyFT4(poly);
    SetShadeTex(poly, 1);
    SetSemiTrans(poly, 0);
    poly->u0 = sprite->u;
    poly->v0 = sprite->v;
    poly->u1 = sprite->u + w - 1;
    poly->v1 = sprite->v;
    poly->u2 = sprite->u;
    poly->v2 = sprite->v + h - 1;
    poly->u3 = sprite->u + w - 1;
    poly->v3 = sprite->v + h - 1;
    left = sprite->x;
    top = sprite->y;
    dx0 = dx2 = left;
    right = left + w - 1;
    dx1 = dx3 = right;
    bottom = top + h - 1;
    if (!(flags & SPRITE_FACING_LEFT)) {
        dx0 = dx2 = -left;
        dx1 = dx3 = -right;
    }
    switch (quarters) {
    case 0:
        poly->x0 = x + dx0;
        poly->y0 = y + top;
        poly->x1 = x + dx1;
        poly->y1 = y + top;
        poly->x2 = x + dx2;
        poly->y2 = y + bottom;
        poly->x3 = x + dx3;
        poly->y3 = y + bottom;
        break;
    case 1:
        poly->x0 = x - top;
        poly->y0 = y + dx0;
        poly->x1 = x - top;
        poly->y1 = y + dx1;
        poly->x2 = x - bottom;
        poly->y2 = y + dx2;
        poly->x3 = x - bottom;
        poly->y3 = y + dx3;
        break;
    case 2:
        poly->x0 = x - dx0;
        poly->y0 = y - top;
        poly->x1 = x - dx1;
        poly->y1 = y - top;
        poly->x2 = x - dx2;
        poly->y2 = y - bottom;
        poly->x3 = x - dx3;
        poly->y3 = y - bottom;
        break;
    case 3:
        poly->x0 = x + top;
        poly->y0 = y - dx0;
        poly->x1 = x + top;
        poly->y1 = y - dx1;
        poly->x2 = x + bottom;
        poly->y2 = y - dx2;
        poly->x3 = x + bottom;
        poly->y3 = y - dx3;
        break;
    }
    poly->tpage = sprite->tpage;
    poly->clut = sprite->clut;
    AddPrim(ot, poly);
    return poly;
}

/* Draws a sprite turned by an angle around (x, y). Not called. */
void *SpriteDrawRotated(void *ot, short x, short y, short flags, SpriteDef *sprite, short angle) {
    POLY_FT4 *poly;
    short w, h;
    short pos;
    short left, top, right, bottom;
    short dx0, dx1, dx2, dx3;
    short cosine, sine;

    h = sprite->h;
    w = sprite->w;
    if (y < -0x40 || y >= SCREEN_HEIGHT + 0x40) {
        return NULL;
    }
    if (x < -0x40 || x >= SCREEN_WIDTH + 0x40) {
        return NULL;
    }
    pos = gSpritePacketPos;
    if (pos + SPRITE_PRIM_SIZE(POLY_FT4) > SPRITE_PACKET_SIZE) {
        return NULL;
    }
    gSpritePacketPos = pos + SPRITE_PRIM_SIZE(POLY_FT4);
    poly = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][pos];
    SetPolyFT4(poly);
    SetShadeTex(poly, 1);
    SetSemiTrans(poly, 0);
    poly->u0 = sprite->u;
    poly->v0 = sprite->v;
    poly->u1 = sprite->u + w - 1;
    poly->v1 = sprite->v;
    poly->u2 = sprite->u;
    poly->v2 = sprite->v + h - 1;
    poly->u3 = sprite->u + w - 1;
    poly->v3 = sprite->v + h - 1;
    left = sprite->x;
    top = sprite->y;
    dx0 = dx2 = left;
    right = left + w - 1;
    dx1 = dx3 = right;
    bottom = top + h - 1;
    if (!(flags & SPRITE_FACING_LEFT)) {
        dx0 = dx2 = -left;
        dx1 = dx3 = -right;
    }
    cosine = kSinTable[(angle + ANGLE_QUARTER) & ANGLE_MASK];
    sine = kSinTable[angle & ANGLE_MASK];
    poly->x0 = x + (cosine * dx0 - sine * top) / 1024;
    poly->y0 = y + (cosine * top + sine * dx0) / 1024;
    poly->x1 = x + (cosine * dx1 - sine * top) / 1024;
    poly->y1 = y + (cosine * top + sine * dx1) / 1024;
    poly->x2 = x + (cosine * dx2 - sine * bottom) / 1024;
    poly->y2 = y + (cosine * bottom + sine * dx2) / 1024;
    poly->x3 = x + (cosine * dx3 - sine * bottom) / 1024;
    poly->y3 = y + (cosine * bottom + sine * dx3) / 1024;
    poly->tpage = sprite->tpage;
    poly->clut = sprite->clut;
    AddPrim(ot, poly);
    return poly;
}

/* Draws a sprite turned by an angle around (x, y) and scaled. */
void *SpriteDrawRotatedScaled(void *ot, short x, short y, short flags, SpriteDef *sprite, short angle, short scale) {
    POLY_FT4 *poly;
    short w, h;
    short pos;
    short left, top, right, bottom;
    short dx0, dx1, dx2, dx3;
    short cosine, sine;

    h = sprite->h;
    w = sprite->w;
    if (y < -0x40 || y >= SCREEN_HEIGHT + 0x40) {
        return NULL;
    }
    if (x < -0x40 || x >= SCREEN_WIDTH + 0x40) {
        return NULL;
    }
    pos = gSpritePacketPos;
    if (pos + SPRITE_PRIM_SIZE(POLY_FT4) > SPRITE_PACKET_SIZE) {
        return NULL;
    }
    gSpritePacketPos = pos + SPRITE_PRIM_SIZE(POLY_FT4);
    poly = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][pos];
    SetPolyFT4(poly);
    SetShadeTex(poly, 1);
    SetSemiTrans(poly, 0);
    poly->u0 = sprite->u;
    poly->v0 = sprite->v;
    poly->u1 = sprite->u + w - 1;
    poly->v1 = sprite->v;
    poly->u2 = sprite->u;
    poly->v2 = sprite->v + h - 1;
    poly->u3 = sprite->u + w - 1;
    poly->v3 = sprite->v + h - 1;
    left = sprite->x * scale / SPRITE_SCALE_ONE;
    dx0 = dx2 = left;
    right = left + w * scale / SPRITE_SCALE_ONE - 1;
    dx1 = dx3 = right;
    top = sprite->y * scale / SPRITE_SCALE_ONE;
    bottom = top + h * scale / SPRITE_SCALE_ONE - 1;
    if (!(flags & SPRITE_FACING_LEFT)) {
        dx0 = dx2 = -left;
        dx1 = dx3 = -right;
    }
    cosine = kSinTable[(angle + ANGLE_QUARTER) & ANGLE_MASK];
    sine = kSinTable[angle & ANGLE_MASK];
    poly->x0 = x + (cosine * dx0 - sine * top) / 1024;
    poly->y0 = y + (cosine * top + sine * dx0) / 1024;
    poly->x1 = x + (cosine * dx1 - sine * top) / 1024;
    poly->y1 = y + (cosine * top + sine * dx1) / 1024;
    poly->x2 = x + (cosine * dx2 - sine * bottom) / 1024;
    poly->y2 = y + (cosine * bottom + sine * dx2) / 1024;
    poly->x3 = x + (cosine * dx3 - sine * bottom) / 1024;
    poly->y3 = y + (cosine * bottom + sine * dx3) / 1024;
    poly->tpage = sprite->tpage;
    poly->clut = sprite->clut;
    AddPrim(ot, poly);
    return poly;
}

/* Draws a scaled sprite as a trapezoid: the upper edge has (pinch + 8) / 16 of the width, the lower one
   2 * pinch / 16, both at most the full width; the height follows the upper edge. Used while a caught object goes into
   the backpack (pinch 16 down to 0). (The x offsets and the corners share their variables, and u1 is reduced in both
   branches: needed for matching.) */
void *SpriteDrawPinched(void *ot, short x, short y, short flags, SpriteDef *sprite, short pinch, short scale) {
    POLY_FT4 *poly;
    short left, top, w, h;
    short topScale, bottomScale;
    short x0, x1, x2, x3;
    short v2, u0, v0, u1;
    short y0, y1, y2, y3;
    short pos;

    w = sprite->w;
    h = sprite->h;
    top = y + sprite->y;
    if (top + sprite->h < 0 || top >= SCREEN_HEIGHT) {
        return NULL;
    }
    if (flags & SPRITE_FACING_LEFT) {
        left = x + sprite->x;
        if (left + w < 0 || left >= SCREEN_WIDTH) {
            return NULL;
        }
    } else {
        left = x - sprite->x;
        if (left < 0 || left - w >= SCREEN_WIDTH) {
            return NULL;
        }
    }
    topScale = pinch + 8;
    if (topScale > 16) {
        topScale = 16;
    }
    bottomScale = pinch * 2;
    if (bottomScale > 16) {
        bottomScale = 16;
    }
    x0 = sprite->x * topScale / 16 * scale / SPRITE_SCALE_ONE;
    x1 = (sprite->x + sprite->w) * topScale / 16 * scale / SPRITE_SCALE_ONE;
    y0 = y1 = y + sprite->y * topScale / 16 * scale / SPRITE_SCALE_ONE;
    x2 = sprite->x * bottomScale / 16 * scale / SPRITE_SCALE_ONE;
    x3 = (sprite->x + sprite->w) * bottomScale / 16 * scale / SPRITE_SCALE_ONE;
    y2 = y3 = y + (sprite->y + sprite->h) * topScale / 16 * scale / SPRITE_SCALE_ONE;
    v0 = sprite->v;
    v2 = v0 + h;
    u0 = sprite->u;
    u1 = u0 + w;
    if (flags & SPRITE_FACING_LEFT) {
        x0 = x + x0;
        x1 = x + x1;
        x2 = x + x2;
        x3 = x + x3;
        u1 -= 1;
    } else {
        x0 = x - x0;
        x1 = x - x1;
        x2 = x - x2;
        x3 = x - x3;
        u1 -= 1;
    }
    pos = gSpritePacketPos;
    if (pos + SPRITE_PRIM_SIZE(POLY_FT4) > SPRITE_PACKET_SIZE) {
        return NULL;
    }
    gSpritePacketPos = pos + SPRITE_PRIM_SIZE(POLY_FT4);
    poly = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][pos];
    SetPolyFT4(poly);
    SetShadeTex(poly, 1);
    SetSemiTrans(poly, 0);
    poly->x0 = x0;
    poly->y0 = y0;
    poly->x1 = x1;
    poly->y1 = y1;
    poly->x2 = x2;
    poly->y2 = y2;
    poly->x3 = x3;
    poly->y3 = y3;
    poly->u0 = u0;
    poly->v0 = v0;
    poly->u1 = u1;
    poly->v1 = v0;
    poly->u2 = u0;
    poly->v2 = v2;
    poly->u3 = u1;
    poly->v3 = v2;
    poly->tpage = sprite->tpage;
    poly->clut = sprite->clut;
    AddPrim(ot, poly);
    return poly;
}

/* Draws a sprite as a rectangle, never mirrored; shade: brightness. The test for room counts the DR_MODE in bytes
   and so asks for more than is used. */
SPRT *SpriteDrawShaded(void *ot, short x, short y, short shade, SpriteDef *sprite) {
    SPRT *sprt;
    DR_MODE *mode;
    short left, top, w, h;
    short pos;

    w = sprite->w;
    h = sprite->h;
    top = sprite->y + y;
    if (top + sprite->h < 0 || top >= SCREEN_HEIGHT) {
        return NULL;
    }
    left = x + sprite->x;
    if (left + w < 0 || left >= SCREEN_WIDTH) {
        return NULL;
    }
    pos = gSpritePacketPos;
    if (pos + SPRITE_PRIM_SIZE(SPRT) + sizeof(DR_MODE) > SPRITE_PACKET_SIZE) {
        return NULL;
    }
    gSpritePacketPos = pos + SPRITE_PRIM_SIZE(SPRT) + SPRITE_PRIM_SIZE(DR_MODE);
    sprt = (SPRT *)&gSpritePackets[gDrawBufferIndex][pos];
    mode = (DR_MODE *)&gSpritePackets[gDrawBufferIndex][(short)(pos + SPRITE_PRIM_SIZE(SPRT))];
    SetSprt(sprt);
    if (shade == SPRITE_SHADE_NORMAL) {
        SetShadeTex(sprt, 1);
    } else {
        SetShadeTex(sprt, 0);
        sprt->r0 = shade;
        sprt->g0 = shade;
        sprt->b0 = shade;
    }
    SetSemiTrans(sprt, 0);
    sprt->x0 = left;
    sprt->y0 = top;
    sprt->w = w;
    sprt->h = h;
    sprt->u0 = sprite->u;
    sprt->v0 = sprite->v;
    sprt->clut = sprite->clut;
    SetDrawMode(mode, 0, 0, sprite->tpage, NULL);
    AddPrim(ot, sprt);
    AddPrim(ot, mode);
    return sprt;
}
