#include "common.h"
#include "psyq/libgpu.h"
#include "game/enemy.h"
#include "game/main.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

short gDrawBufferIndex;

extern short gCameraCenterY[];
extern unsigned short gPlayerCatchProgress[];

SpriteDef *gStunStarSprites;

SPRT *SpriteDrawShaded(void *ot, short x, short y, short shade, SpriteDef *d);

/* The clamped amplitude is its own variable r: assigning b itself keeps the
 * incoming SI param pseudo live across b's HI copy (global conflict, b in a3).
 * Both arms clamp, as in the target. */
void ObjectDrawStunStars(Object *o, short a, short b)
{
    short ang, j, i;
    short dx, z, sx, sy;
    short r;

    if (a < 0) {
        if (b < 0) {
            r = -(b << 1);
            if (r >= 0x18) {
                r = 0x18;
            }
        } else {
            r = b;
            if (r >= 0x18) {
                r = 0x18;
            }
        }
        ang = (gStageFrameCount << 3) + ((o - gObjects) << 5);
        j = (short)(gStageFrameCount >> 1) % 6;
        for (i = 0; i < 3; i++) {
            dx = kSinTable[ang & 0x3FF] * r / 1024;
            z = kSinTable[(ang - 0x100) & 0x3FF] * r / 8192;
            sx = ((o->x >> 8) + dx - gCameraCenterX[0]) * (z + 60) / 64 + 0xA0;
            sy = ((o->y >> 8) + a - gCameraCenterY[0]) * (z + 60) / 64 + 0x70;
            SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[33 + z], sx, sy, (z << 4) + 0x80, &gStunStarSprites[j]);
            j += 3;
            while (j >= 6) {
                j -= 6;
            }
            ang += 0x155;
        }
    }
}

void ObjectDraw(Object *o, short pri)
{
    SpriteDef *p;
    short x, y;
    int cy;

    p = &gSpriteDefs[o->def->spriteBase];
    x = ((o->x >> 8) - gCameraCenterX[0]) * 60 / 64 + 0xA0;
    y = ((o->y >> 8) - (cy = gCameraCenterY[0] - 16)) * 60 / 64 + 0x62;
    if (o->hookState != 0 && o->def->stunStarY != 1) {
        if (o->def->stunStarY != 0) {
            ObjectDrawStunStars(o, o->def->stunStarY, o->hookState);
        }
        if ((unsigned short)o->hookState >= 0x40 || (o->hookState & 8)) {
            if (o->hookState != -0x20) {
                SpriteDraw(&gOrderingTables[gDrawBufferIndex].ot[pri], x, y, o->flags, p);
            } else {
                SpriteDrawPinched(&gOrderingTables[gDrawBufferIndex].ot[33], x, y, o->flags, p, (short)gPlayerCatchProgress[0] >> 5, 0x1000);
            }
        }
    } else {
        SpriteDraw(&gOrderingTables[gDrawBufferIndex].ot[pri], x, y, o->flags, &p[(o->animFrame >> 8) + 1]);
    }
}

/* gPlayerCatchProgress is an array (not small data), so its address is split and the
 * `lui` gets its own register; s computed before the call gives the high
 * part a low LUID, so sched1 places it early. */
void ObjectDrawUnmirrored(Object *o, short pri)
{
    SpriteDef *p;
    short x, y;
    int cy;

    p = &gSpriteDefs[o->def->spriteBase];
    x = ((o->x >> 8) - gCameraCenterX[0]) * 60 / 64 + 0xA0;
    y = ((o->y >> 8) - (cy = gCameraCenterY[0] - 16)) * 60 / 64 + 0x62;
    if (o->hookState != 0 && o->def->stunStarY != 1) {
        if (o->def->stunStarY != 0) {
            ObjectDrawStunStars(o, o->def->stunStarY, o->hookState);
        }
        if ((unsigned short)o->hookState >= 0x40 || (o->hookState & 8)) {
            if (o->hookState != -0x20) {
                SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[pri], x, y, 0x80, p);
            } else {
                short s = (short)gPlayerCatchProgress[0] >> 5;
                SpriteDrawPinched(&gOrderingTables[gDrawBufferIndex].ot[33], x, y, 0, p, s, 0x1000);
            }
        }
    } else {
        SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[pri], x, y, 0x80, &p[(o->animFrame >> 8) + 1]);
    }
}

short gMapPixelHeight;

/* Remove an actor that died or fell below the screen; lets go of the
 * player's hook when it is attached to this actor. */
static inline void ObjectRemoveInline(Object *o)
{
    Player *p = &gPlayer;

    if ((p->hookTarget & 0xF000) == 0x1000 && o == &gObjects[p->hookTarget]) {
        p->ropeState &= 0x9FFF;
    }
    if (o->hookState != 0) {
        SoundPlaySe(0xD);
    }
    o->flags = 0;
    EnemyLoadRemove(o);
}

/* Actor update loop. ObjectRemoveInline is inlined twice and the copies are
 * cross-jumped; the extra gPlayer reference orders i/&gPlayer in s3/s2.
 * The player contact test is a one-trip do/while (0) with break as the early
 * exit. The target supports a loop there: t gets t0 ahead of the unk20 temp
 * (t1), and the delay slot of the 0x2000 test is filled from the callback
 * path, not from its branch target; with plain ifs and continue, or an inline
 * function, 11 or more insns differ. The extent of the block is inferred. */
void ObjectUpdateAll(void)
{
    short i;
    Object *o;
    Player *pl;
    int y;
    short t;
    short w, h;

    PerchUpdatePlayerPoints();
    for (i = 0; i < 0x10; i++) {
        if (!(gObjects[i].flags & 0x8000)) {
            continue;
        }
        o = &gObjects[i];
        y = o->y;
        if (o->hookState != 0) {
            if (o->hookState >= 0) {
                if (--o->hookState == 0) {
                    SoundPlaySe(0xD);
                }
                o->def->updateStunned(o);
            } else if (o->hookState == -0x20) {
                o->def->updateCaught(o, &gPlayer);
                goto moved;
            } else {
                if (o->hookState >= -0xF) {
                    if (--o->hookState == -0x10 && !(o->flags & 0x4000) && (unsigned short)o->def->stunStarY >= 2) {
                        SoundPlaySe(0xC);
                    }
                }
                pl = &gPlayer;
                if (pl->hookOffsetX != 0) {
                    if (pl->hookOffsetX >= 0) {
                        pl->hookOffsetX--;
                    } else {
                        pl->hookOffsetX++;
                    }
                }
                if (pl->hookOffsetY != 0) {
                    if (pl->hookOffsetY >= 0) {
                        pl->hookOffsetY--;
                    } else {
                        pl->hookOffsetY++;
                    }
                }
                pl->hookPullScale = 0x800;
                o->def->updateHooked(o, pl);
            }
        } else if (!(o->flags & 0x80)) {
            o->def->update(o);
        }
        ObjectSplashByDef(o, y);
    moved:
        if (!(o->flags & 0x8000)) {
            ObjectRemoveInline(o);
            return;
        }
        o->pixelX = (o->x >> 8) - (o->flags & 1);
        o->pixelY = o->y >> 8;
        if (o->pixelY >= gMapPixelHeight + 0xE0) {
            ObjectRemoveInline(o);
            return;
        }
        do {
            t = o->hookState;
            if (t > 0) {
                break;
            }
            pl = &gPlayer;
            if (t < 0 && (pl->ropeNodeCount != 1 || pl->catchProgress != 0)) {
                break;
            }
            w = o->halfWidth + ((unsigned short)pl->halfWidth);
            h = o->halfHeight + ((unsigned short)pl->halfHeight);
            if ((unsigned short)(w + (o->pixelX - ((unsigned short)pl->pixelX))) > w * 2) {
                break;
            }
            if ((unsigned short)(h + (o->pixelY + o->boxOffsetY - (((unsigned short)pl->pixelY) + ((unsigned short)pl->boxOffsetY)))) > h * 2) {
                break;
            }
            /* touching the player: run the callback, or knock out a stunned actor */
            if (t == 0 || (o->flags & 0x4000)) {
                if (!(o->flags & 0x2000)) {
                    o->def->touchPlayer(o, pl);
                }
            } else {
                pl->catchProgress = 0x200;
                o->hookState = -0x20;
                o->flags |= 0x1000;
                pl->ropeState &= 0x7FFF;
                SoundPlaySe(0x10);
            }
        } while (0);
    }
}
