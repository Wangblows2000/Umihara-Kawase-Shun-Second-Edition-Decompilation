#include "common.h"
#include "psyq/libgpu.h"
#include "game/collision.h"
#include "game/enemy.h"
#include "game/gimmick.h"
#include "game/main.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

/* object type descriptor (0x3C bytes) */

short gPerchPointCount;
short gDrawBufferIndex;           /* current buffer index */

extern short gCameraCenterY[];

int MathAtan2(int dx, int dy);

/* ordering-table slot of the current buffer; as an inline helper the
 * symbol+slot offset stays unfolded (lui/addiu sym; addiu pri*4) */
static inline unsigned int *OtSlotCurrent(short pri) {
    return &gOrderingTables[gDrawBufferIndex].ot[pri];
}

int ObjectRandom(void);

short gMapWidth;           /* map width */
unsigned char *gMapShapes;  /* collision map */
unsigned char *gMapAttrs;

void DropFishUpdateStunnedUnused(Object *o) {
    o->timer = 0;
    o->work32 = 0;
    ObjectUpdateStunned(o);
}

void PerchResetPoints(void) {
    short i;

    gPerchPointCount = 3;
    for (i = 0; i < 3; i++) {
        gPerchPoints[i].x = 0;
        gPerchPoints[i].y = 0;
        gPerchPoints[i].depth = -12;
        gPerchPoints[i].flags = 0;
    }
}

short PerchAddPoint(short a, short b, short c, short d) {
    if (gPerchPointCount >= 0x20) {
        return 1;
    }
    gPerchPoints[gPerchPointCount].x = a;
    gPerchPoints[gPerchPointCount].y = b;
    gPerchPoints[gPerchPointCount].depth = c;
    gPerchPoints[gPerchPointCount].flags = d;
    gPerchPointCount++;
    return gPerchPointCount - 1;
}

void BirdStartFlapping(Object *o) {
    o->work30 = (ObjectRandom() & 0x1FF) - 0x100;
    o->timer = (ObjectRandom() & 0x3F) + 0x5A;
    o->state = (o->state & ~7) | 1;
}

void BirdStepDepthToZero(Object *o) {
    int v = o->work32;

    if (v != 0) {
        if (v >= 0) {
            v--;
        } else {
            v++;
        }
        o->work32 = v;
    }
}

void TadpoleDraw(Object *o) {
    SpriteDef *p;
    short x, y;
    unsigned char *prim;
    short v;
    int cy;

    p = &gSpriteDefs[o->def->spriteBase];
    x = ((o->x >> 8) - gCameraCenterX[0]) * 60 / 64 + 0xA0;
    y = ((o->y >> 8) - (cy = gCameraCenterY[0] - 16)) * 60 / 64 + 0x62;
    prim = SpriteDraw(OtSlotCurrent(32), x, y, ((unsigned short)o->flags), &p[(o->animFrame >> 8) + 1]);
    if (prim != 0 && (o->state & 7) == 2) {
        v = o->work30 - 0x20;
        if (v < 0) {
            v = 0;
        }
        SetShadeTex(prim, 0);
        prim[4] = v - 0x80;
        prim[5] = -0x80 - v / 2;
        prim[6] = -0x80 - v;
    }
}

INCLUDE_RODATA("asm/nonmatchings/boss/boss_update", kLadderTilePattern);

/* same as ObjectNoGroundAhead (code_8002F20C), inlined here */
static inline int ObjectNoGroundAheadInline(Object *o, short dx) {
    int x; short col; short idx; x = o->x >> 11; if (((unsigned short)o->flags) & 1) col = x - dx; else col = x + dx; if ((u16)col < (u16)gMapWidth) { idx = col + ((o->y >> 11) + 8) * gMapWidth; for (col = 0; col < 8; col++) { if (gMapShapes[idx]) break; idx -= (u16)gMapWidth; } if (col < 8) goto found; } return 1; found: return 0;
}

void TadpoleUpdateCommon(Object *o, short mode) {
    char *pl;
    u16 flags;
    int vy;
    u16 v;

    pl = (char *)&gPlayer;
    flags = ((unsigned short)o->flags);
    vy = o->vy;
    switch (o->state & 0xF) {
    case 0:
    case 4:
        o->vx = 0;
        if (((unsigned short)o->flags) & 2) {
            if (--o->timer <= 0) {
                o->timer = 0;
                o->work30 = 0;
                o->state++;
            }
        }
        o->animFrame = 0x600;
        break;
    case 1:
        if (((unsigned short)o->flags) & 2) {
            if (o->timer == 0 && ++o->work30 >= 4 && (o->state & 0xF0)) {
                o->flags ^= 2;
                o->state = (o->state & 0xFFF0) | 2;
                o->timer = kTadpoleSpitFrames[(o->state >> 4) & 0xF];
                break;
            }
            if (++o->timer >= 0x1E) {
                if (o->floorAttr == 5) {
                    o->timer = 0;
                    o->work30 = 0;
                    o->state = (o->state & 0xFFF0) | 3;
                    break;
                }
                o->vx = (((unsigned short)o->flags) & 1) ? -0x180 : 0x180;
                o->vy = -0x800;
                o->timer = 6;
            } else {
                o->vx = 0;
            }
            o->animFrame = 0x600;
        } else if (o->timer != 0) {
            o->timer--;
            o->animFrame = 0x700;
        } else {
            o->animFrame = 0x800;
        }
        break;
    case 2:
        o->vx = 0;
        if (--o->timer == 0) {
            o->timer = 0x3C;
            o->state &= 0xFFF0;
            break;
        }
        if ((o->timer & 0x1F) == 0) {
            if (ObjectSpawnChild(o->x, o->y, o->type + 1, (((unsigned short)o->flags) ^ 1) & 1)) {
                SoundPlaySe(0x1D);
            }
        }
        o->animFrame = (o->timer & 8) ? 0x900 : 0xA00;
        break;
    case 3:
        switch (o->work30) {
        case 0:
        default:
            if (++o->timer < 10) {
                o->vx = 0;
            } else {
                o->timer = 0;
                o->work30++;
            }
            break;
        case 1:
            o->vx = (((unsigned short)o->flags) & 1) ? -0x180 : 0x180;
            if (++o->timer >= 0x14) {
                o->timer = 0;
                o->work30++;
            }
            o->animFrame += 0x20;
            if (o->animFrame >= 0x600) {
                o->animFrame &= 0xFF;
            }
            break;
        case 2:
            o->vx = (((unsigned short)o->flags) & 1) ? 0x180 : -0x180;
            if (++o->timer >= 0x14) {
                o->timer = 0x5A;
                o->animFrame = 0x600;
                o->state = (o->state & 0xFFF0) | 4;
                o->flags ^= 1;
                o->state += 0x10;
                break;
            }
            o->animFrame -= 0x20;
            if (o->animFrame < 0) {
                o->animFrame = (o->animFrame & 0xFF) | 0x500;
            }
            break;
        }
        break;
    case 5:
        { int s; v = kTadpoleChargeSpeed[(unsigned char)o->state >> 4]; if (((unsigned short)o->flags) & 1) s = -(short)v; else s = (short)v; o->vx = s; }
        if (ObjectNoGroundAheadInline(o, 4)) {
            if ((o->state & 0xF0) >= kTadpoleLastPhase[mode]) {
                o->state = (o->state & 0xFFF0) | 7;
                o->timer = 0x1E;
            } else {
                o->state++;
                o->timer = 0x78;
            }
        }
        o->animFrame += (short)kTadpoleChargeSpeed[(unsigned char)o->state >> 4] >> 3;
        if (o->animFrame >= 0x600) {
            o->animFrame &= 0xFF;
        }
        break;
    case 6:
        o->vx = 0;
        if (--o->timer == 0) {
            o->timer = 0;
            o->work30 = 0;
            o->flags ^= 1;
            o->state = (o->state & 0xFFF0) | 1;
        }
        o->animFrame = 0x600;
        break;
    case 7:
        if (((unsigned short)o->flags) & 2) {
            o->vx = 0;
            if (--o->timer == 0) {
                o->vx = (((unsigned short)o->flags) & 1) ? -0x200 : 0x200;
                o->vy = -0x800;
                PlayerAddScore(pl, o->def->score);
                o->timer = 6;
                gBossDefeated++;
            }
            o->animFrame = 0x600;
        } else if (o->timer != 0) {
            o->timer--;
            o->animFrame = 0x700;
        } else {
            o->animFrame = 0x800;
        }
        break;
    }
    ObjectFallAndMove(o);
    if ((((unsigned short)o->flags) & 2) && !(flags & 2) && vy >= 0x200) {
        SoundPlaySe(0x1F);
    }
}

void FrogUpdate(Object *o) {
    int y;
    int vy;
    int d;
    int r;
    short t;
    u16 st;

    st = o->state;
    if (o->state & 0x8000) {
        if (o->state < -0x7FF0) {
            o->animFrame = (-0x7FF1 - st) * 32 + 0x100;
            if (o->vx != 0) {
                if (o->vx >= 0) {
                    o->vx -= 16;
                    if (o->vx < 0) {
                        o->vx = 0;
                    }
                } else {
                    o->vx += 16;
                    if (o->vx >= 0) {
                        o->vx = 0;
                    }
                }
            }
            if (--o->state == 0x7FFF) {
                o->state = 0x40;
                o->timer = 0;
                o->work30 = 0;
                o->flags &= ~0x1000;
            }
        } else {
            o->animFrame = 0;
            if ((o->y >> 8) >= gWaterLevel) {
                o->state = -0x7FE0;
            } else if (((unsigned short)o->flags) & 2) {
                if (--o->state >= -0x7FF0) {
                    t = o->state + 0x7FF0;
                    o->vy = -(t << 6) - 0x100;
                } else {
                    o->vx = 0;
                }
            }
        }
    } else {
        if (++o->work30 > 0x708) {
            ObjectKill(o);
            return;
        }
        y = o->y;
        vy = o->vy;
        if (!(((unsigned short)o->flags) & 2)) {
            if ((y >> 8) >= gWaterLevel) {
                d = y - (gWaterLevel << 8) - 0x1800;
                if (d >= 0x800) {
                    d = 0x800;
                }
                if (d < -0x1000) {
                    d = -0x1000;
                }
                o->vy = vy - (d >> 6);
                if (o->vy >= -0x400 && o->vy < -0x200) {
                    o->vy = -0x200;
                }
                if (o->vy > 0x200) {
                    o->vy = 0x200;
                }
                if (vy >= 0) {
                    if (o->vy < 0) {
                        if (o->vx == 0 || (u16)ObjectRandom() < 0x3000) {
                            o->flags ^= 1;
                        }
                        o->vx = (((unsigned short)o->flags) & 1) ? -0x200 : 0x200;
                        o->timer = 0x14;
                    }
                }
                if (vy < 0) {
                    if (o->vy >= 0 && (u16)ObjectRandom() < 0x6000) {
                        o->vy = -0x480;
                    }
                }
                if (o->vx != 0) {
                    if (o->vx >= 0) {
                        o->vx -= 4;
                        if (o->vx < 0) {
                            o->vx = 0;
                        }
                    } else {
                        o->vx += 4;
                        if (o->vx >= 0) {
                            o->vx = 0;
                        }
                    }
                }
                if (o->timer != 0) {
                    o->timer--;
                    o->animFrame = 0xA00;
                } else {
                    o->animFrame = 0x900;
                }
                if (ObjectMoveAndLand(o)) {
                    ObjectKill(o);
                    return;
                }
            } else {
                o->animFrame = 0x700;
                if (o->vy < -0xFF) {
                    o->animFrame = 0x600;
                }
                if (o->vy >= 0x100) {
                    o->animFrame = 0x800;
                }
                if (ObjectFallAndMove(o)) {
                    ObjectKill(o);
                    return;
                }
            }
            if (o->vy > 0x200) {
                ObjectSplashAtWater(o, y, 2);
            }
            return;
        }
        if (--o->state >= 0) {
            o->vy = 0;
            o->vx = 0;
            d = o->state & 0x1F;
            if (d >= 0x10) {
                if (d == 0x1F) {
                    SoundPlaySe(0x1E);
                }
                o->animFrame = (o->state & 4) ? 0x400 : 0x500;
            } else {
                o->animFrame = 0x300;
            }
        } else {
            r = ObjectRandom();
            t = ((u16)r >= 0x4000) ? 0x10 : 0x60;
            o->state = t;
            if ((r & 0xFF) < 0x40) {
                o->flags ^= 1;
            }
            o->vx = (((unsigned short)o->flags) & 1) ? -0x180 : 0x180;
            o->vy = -0x500;
            o->animFrame = 0x600;
        }
    }
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    }
}

void ExitLadderDraw(Object *o) {
    short cols[8];
    LadderPattern tbl;
    short idx, n, y8;
    short i, k, j, m, l, start;
    short bl, len, best;
    short sy, h;
    short x;
    SPRT *s;

    tbl = kLadderTilePattern;
    idx = (o->y >> 11) * gMapWidth + (o->x >> 11) - 1;
    n = o->state >> 3;
    if (n != 0) {
        n++;
    }
    x = ((o->x >> 8) - gCameraCenterX[0]) * 60 / 64 + 0x96;
    y8 = o->y >> 8;
    if ((u16)(x + 0x20) >= 0x160) {
        return;
    }
    i = 0;
    while (n != 0) {
        start = i;
        for (k = 0; k < 8 && i < n; k++, i++, idx += gMapWidth) {
            cols[k] = 2;
            if (i == n - 1) {
                cols[k] = 3;
            }
            if (i == 0) {
                cols[k] = 1;
            }
            cols[k] |= (i & 1) << 2;
            if (gMapShapes[idx - gMapWidth]) {
                cols[k] |= 8;
            }
            if (gMapShapes[idx]) {
                cols[k] = 0;
            }
        }
        for (j = 0; j < k; j += len) {
            bl = 0;
            best = 0;
            for (m = 0; m < 24; m++) {
                if (cols[j] == 0 || cols[j] == tbl.kinds[m]) {
                    for (l = 1; m + l < 24 && start + l < n; l++) {
                        if (cols[j + l] == 0) {
                            l++;
                            break;
                        }
                        if (cols[j + l] != tbl.kinds[m + l]) {
                            break;
                        }
                    }
                    if (start + j + l < n && l >= 2) {
                        l &= ~1;
                    }
                    if (bl < l) {
                        bl = l;
                        best = m;
                    }
                }
            }
            len = bl;
            if (len != 0) {
                if (cols[j] == 0) {
                    j++;
                    bl--;
                }
                if (bl != 0 && cols[j + bl - 1] == 0) {
                    bl--;
                }
            }
            sy = (y8 - gCameraCenterY[0]) * 60 / 64 + (short)((start + j) * 15 / 2 + 0x70);
            if (bl != 0) {
                h = (bl * 15 + 1) / 2;
                if (sy + h >= 0 && sy < 0xE0) {
                    if ((unsigned)(gSpritePacketPos + 10) <= 0x200) {
                        {
                            int p = (int)&gSpritePackets[0][gSpritePacketPos];
                            s = (SPRT *)(int)gDrawBufferIndex;
                            s = (SPRT *)((int)s << 10);
                            s = (SPRT *)((int)s + p);
                        }
                        gSpritePacketPos = gSpritePacketPos + 10;
                        SetSprt(s);
                        SetShadeTex(s, 1);
                        SetSemiTrans(s, 0);
                        s->x0 = x;
                        s->y0 = sy;
                        s->w = 0x14;
                        s->h = h;
                        s->u0 = 0x66;
                        s->v0 = best * 15 / 2;
                        s->clut = GetClut(0xB0, 0x1E2);
                        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[32], s);
                    }
                }
            }
            if (len == 0) {
                return;
            }
        }
        if (i >= n) {
            break;
        }
    }
    {
        if ((unsigned)(gSpritePacketPos + 6) <= 0x200) {
            {
                int p = (int)&gSpritePackets[0][gSpritePacketPos];
                s = (SPRT *)(int)gDrawBufferIndex;
                s = (SPRT *)((int)s << 10);
                s = (SPRT *)((int)s + p);
            }
            gSpritePacketPos = gSpritePacketPos + 6;
            SetDrawMode(s, 0, 0, GetTPage(0, 0, 0x240, 0), 0);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[32], s);
        }
    }
}

void ExitLadderUpdate(Object *o) {
    short t;
    short idx;

    if (gBossDefeated != 0 && o->state < o->work30) {
        o->state++;
        if ((o->state & 7) == 7) {
            t = o->state >> 3;
            idx = ((o->y >> 11) + t) * gMapWidth + (o->x >> 11) - 1;
            if (gMapShapes[idx] == 0 && gMapShapes[idx + 1] == 0) {
                gMapAttrs[idx] = 1;
                gMapAttrs[idx + 1] = 0;
                ObjectSpawnInPuff(o->x, o->y + ((t + 1) << 11), 0);
            }
        }
    }
}

/* the walk-cycle tail is duplicated in every state of the original
 * (only the final unk1C store is cross-jumped), so it is a macro */
#define WALK_ANIM(o)                                        \
    if (!((o)->work30 & 0xF)) {                              \
        (o)->animFrame = 0xF00;                                 \
    } else {                                                \
        if ((o)->vx > 0) {                                \
            (o)->flags &= ~1;                                \
        }                                                   \
        if ((o)->vx < 0) {                                \
            (o)->flags |= 1;                                 \
        }                                                   \
        (o)->animFrame += 0x30;                                 \
        if ((o)->animFrame < 0x900) {                           \
            (o)->animFrame = ((o)->animFrame & 0xFF) | 0xE00;       \
        }                                                   \
        if ((o)->animFrame >= 0xF00) {                          \
            (o)->animFrame = ((o)->animFrame & 0xFF) | 0x900;       \
        }                                                   \
    }

#define FRICTION(o, d)                                      \
    if ((o)->vx >= 0) {                                   \
        (o)->vx -= (d);                                   \
        if ((o)->vx < 0) {                                \
            (o)->vx = 0;                                  \
        }                                                   \
    } else {                                                \
        (o)->vx += (d);                                   \
        if ((o)->vx >= 0) {                               \
            (o)->vx = 0;                                  \
        }                                                   \
    }

#define APPROACH(o, lim)                                    \
    if ((o)->vx >= (lim)) {                               \
        (o)->vx -= 0x60;                                  \
        if ((o)->vx < (lim)) {                            \
            (o)->vx = (lim);                              \
        }                                                   \
    } else {                                                \
        (o)->vx += 0x60;                                  \
        if ((o)->vx >= (lim)) {                           \
            (o)->vx = (lim);                              \
        }                                                   \
    }

void LeggedBarrelRunScript(Object *o) {
    short st;
    short i;
    int lim;

    if (((unsigned short)o->flags) & 2) {
        o->work30 = (o->work30 & 0xFFF0) + 7;
    } else if (o->work30 & 0xF) {
        o->work30--;
    }
    i = o->state;
    if (o->timer > 0 && --o->timer == 0) {
        o->state = (i += 2);
        o->timer = kLeggedBarrelScript[i + 1];
    }
    st = kLeggedBarrelScript[i];
    if (st < 4 || st == 15) {
        if (((unsigned short)o->flags) & 2) {
            FRICTION(o, 0x40);
        }
        if (o->work30 & 0xF) {
            switch (st) {
            case 0:
            default:
                o->animFrame = 0;
                break;
            case 1:
                o->animFrame += 0x40;
                if (o->animFrame < 0x500) {
                    o->animFrame = 0x500;
                }
                if (o->animFrame > 0x800) {
                    o->animFrame = 0x800;
                }
                break;
            case 15:
                if (gEnemyLoad != 0 && o->timer < 4) {
                    o->timer = 4;
                }
                /* fallthrough */
            case 2:
                o->animFrame -= 0x40;
                if (o->animFrame < 0x500) {
                    o->animFrame = 0;
                }
                if (o->animFrame > 0x800) {
                    o->animFrame = 0x800;
                }
                break;
            case 3:
                o->animFrame += 0x30;
                if (o->animFrame < 0x100) {
                    o->animFrame = (o->animFrame & 0xFF) | 0x400;
                }
                if (o->animFrame >= 0x500) {
                    o->animFrame = (o->animFrame & 0xFF) | 0x100;
                }
                if ((o->timer & 0x1F) == 0x10) {
                    if (ObjectSpawnChild(o->x, o->y, 9, 0)) {
                        SoundPlaySe(0x1B);
                    }
                }
                break;
            }
        } else {
            o->animFrame = 0xF00;
        }
    } else if (st == 4) {
        if (((unsigned short)o->flags) & 2) {
            lim = -0x200;
            APPROACH(o, lim);
        }
        WALK_ANIM(o);
    } else if (st == 5) {
        if (((unsigned short)o->flags) & 2) {
            lim = 0x200;
            APPROACH(o, lim);
        }
        WALK_ANIM(o);
    } else if (st == 6) {
        if (((unsigned short)o->flags) & 2) {
            o->vx = -0x200;
            o->vy = -0x400;
        }
        WALK_ANIM(o);
    } else if (st == 7) {
        if (((unsigned short)o->flags) & 2) {
            o->vx = 0x200;
            o->vy = -0x400;
        }
        WALK_ANIM(o);
    } else if (st == 8) {
        if (((unsigned short)o->flags) & 2) {
            o->vx = -0x200;
            o->vy = -0x600;
        }
        WALK_ANIM(o);
    } else if (st == 9) {
        if (((unsigned short)o->flags) & 2) {
            o->vx = 0x200;
            o->vy = -0x600;
        }
        WALK_ANIM(o);
    } else if (st == 10) {
        if (((unsigned short)o->flags) & 2) {
            o->vx = -0x100;
            o->vy = -0x800;
            o->work30 |= 0x8000;
        }
        WALK_ANIM(o);
    } else if (st == 11) {
        if (((unsigned short)o->flags) & 2) {
            o->vx = 0x100;
            o->vy = -0x800;
            o->work30 |= 0x8000;
        }
        WALK_ANIM(o);
    } else if (st == 12) {
        if (((unsigned short)o->flags) & 2) {
            o->vy = -0x400;
        } else {
            FRICTION(o, 0x10);
        }
        if (o->work30 & 0xF) {
            o->animFrame = 0x800;
        } else {
            o->animFrame = 0xF00;
        }
    } else if (st == 13) {
        if (((unsigned short)o->flags) & 2) {
            o->vy = -0x600;
        } else {
            FRICTION(o, 0x10);
        }
        if (o->work30 & 0xF) {
            o->animFrame = 0x800;
        } else {
            o->animFrame = 0xF00;
        }
    } else if (st == 14) {
        if (((unsigned short)o->flags) & 2) {
            o->vy = -0x800;
            o->work30 |= 0x8000;
        } else {
            FRICTION(o, 0x10);
        }
        if (o->work30 & 0xF) {
            o->animFrame = 0x800;
        } else {
            o->animFrame = 0xF00;
        }
    }
    if (o->vy >= 0) {
        o->work30 &= 0x7FFF;
    }
    o->vy = (o->work30 & 0x8000) ? o->vy + 0x24 : o->vy + 0x48;
    if (o->vy > 0x600) {
        o->vy = 0x600;
    }
}

short gMapPixelWidth;
short gMapPixelHeight;
/* (short x, short y); no prototype in scope here: the target's calls pass the
 * ints without the sign extension a prototype would give */
int MapTestBox4();

void SquidSwarmUpdate(Object *o) {
    Object *p;
    Object *e;
    Object *q;
    short kind;
    short i;
    int best;
    int x, y;

    kind = o->state & 0xF000;
    switch (kind) {
    case -0x1000:
        if (gPlayerGroundType[0] == 5 || gPlayerGroundType[0] == 6) {
            o->state &= 0xFFF;
        }
        return;
    case 0:
    case 0x1000:
    case 0x2000:
        break;
    default:
        return;
    }
    if ((o->state & 0xFFF) < 6) {
        if (--o->timer == 0) {
            o->timer = 0x14;
            p = ObjectSpawnInPuff(o->x, o->y, (o->type + 1) | 0x8000);
            if (p != 0) {
                SoundPlaySe(0x1C);
                switch (kind) {
                case 0:
                case 0x1000:
                    if ((o->state & 0xFFF) == 0) {
                        gSquidTurnHistory[0] = p->timer;
                        o->work30 = p - gObjects;
                    } else {
                        p->timer = gSquidTurnHistory[0];
                    }
                    break;
                case 0x2000:
                    p->timer += 0xE0 + (o->state & 0xFFF) * 0xC0;
                    o->work30 = o - gObjects;
                    break;
                }
                p->state = (kind | 1) | (o->state << 8);
            }
            o->state++;
            if ((o->state & 0xFFF) < 6) {
                o->timer = 0x14;
            } else {
                o->state |= 0xFFF;
            }
        }
    }
    if (o->work30 < 0) {
        return;
    }
    p = &gObjects[o->work30];
    if (p != o) {
        if (!(((short)((unsigned short)p->flags) & 0x8000) && ((p->type == 6 && p->work32 != 0) || p->type == o->type + 1)
              && (p->state & 0xFF00) == kind && p->hookState == 0)) {
            best = 0x1000;
            q = p;
            for (i = 0; i < 16; i++) {
                e = &gObjects[i];
                if (((short)((unsigned short)e->flags) & 0x8000) && ((e->type == 6 && e->work32 != 0) || e->type == o->type + 1)
                    && (e->state & 0xF000) == kind && e->hookState == 0 && (e->state & 0xF00) < best) {
                    best = e->state & 0xF00;
                    q = e;
                }
            }
            if (best < 0x1000) {
                q->state &= 0xF0FF;
                o->work30 = q - gObjects;
            }
        } else if ((o->state & 0xFFF) >= 6) {
            x = p->x >> 8;
            if (x >= 8 && x < gMapPixelWidth - 8) {
                y = p->y >> 8;
                if (y >= 8 && y < gMapPixelHeight - 8 && !MapTestBox4(x, y)) {
                    o->x = p->x;
                    o->y = p->y;
                }
            }
        }
    }
    if (gEnemyLoad == 0) {
        if (kind >= 0x2000) {
            PlayerAddScore(&gPlayer, o->def->score);
            gBossDefeated++;
            ObjectVanish(o);
        } else {
            o->timer = 0xF0;
            o->work30 = -1;
            o->state = (o->state + 0x1000) & 0xF000;
        }
    }
}

extern unsigned short gPlayerCatchProgress;

/* `pri` must be a variable: its REG_EQUIV constant is rematerialised
 * (li 0x20; sll; sra) in the join block, folded in the fallthrough one. */
void SquidDraw(Object *o) {
    SpriteDef *p;
    short x, y;
    int cy;
    short pri;

    pri = 0x20;
    p = &gSpriteDefs[o->def->spriteBase];
    x = ((o->x >> 8) - gCameraCenterX[0]) * 60 / 64 + 0xA0;
    y = ((o->y >> 8) - (cy = gCameraCenterY[0] - 16)) * 60 / 64 + 0x62;
    if (o->hookState != 0 && o->def->stunStarY != 1) {
        if (o->def->stunStarY != 0) {
            ObjectDrawStunStars(o, o->def->stunStarY, o->hookState);
        }
        if ((unsigned short)o->hookState >= 0x40 || (o->hookState & 8)) {
            if (o->hookState != -0x20) {
                SpriteDrawRotatedScaled(&gOrderingTables[gDrawBufferIndex].ot[pri], x, y, ((unsigned short)o->flags), p, 0, 0xC00);
            } else {
                SpriteDrawPinched(&gOrderingTables[gDrawBufferIndex].ot[33], x, y, ((unsigned short)o->flags), p, (short)gPlayerCatchProgress >> 5, 0xC00);
            }
        }
    } else {
        SpriteDrawRotatedScaled(&gOrderingTables[gDrawBufferIndex].ot[pri], x, y, ((unsigned short)o->flags), &p[(o->animFrame >> 8) + 1], MathAtan2(o->vx, o->vy), 0xC00);
    }
}

short MathLength2D(int vx, int vy);

void SquidUpdate(Object *o) {
    short kind;
    short sp;
    short c;
    short s;
    short d;
    Object *pl;

    kind = o->state & 0xF000;
    switch (kind) {
    case 0:
    case 0x1000:
    case 0x2000:
        if (o->work30 == 0) {
            switch (kind) {
            case 0:
                if (o->state & 0xF00) {
                    o->work32 = gSquidTurnHistory[o->state & 0x3F];
                } else {
                    pl = (Object *)&gPlayer;
                    gSquidTurnHistory[o->state & 0x3F] = o->work32 = MathAtan2(
                        (pl->x - o->x) >> 8,
                        (pl->y - o->y) >> 8);
                }
                if ((o->state & 0x3F) < 0x1F) {
                    o->state++;
                } else {
                    o->state &= 0xFFC0;
                }
                break;
            case 0x1000:
                if (o->state & 0xF00) {
                    o->work32 = gSquidTurnHistory[o->state & 0x3F];
                } else {
                    pl = (Object *)&gPlayer;
                    gSquidTurnHistory[o->state & 0x3F] = o->work32 = ((o->timer - MathAtan2(
                        (pl->x - o->x) >> 8,
                        (pl->y - o->y) >> 8)) & 0x200) ? 8 : -8;
                }
                if ((o->state & 0x3F) < 0x1F) {
                    o->state++;
                } else {
                    o->state &= 0xFFC0;
                }
                break;
            case 0x2000:
                pl = (Object *)&gPlayer;
                o->work32 = ((o->timer - MathAtan2(
                    (pl->x - o->x) >> 8,
                    (pl->y - o->y) >> 8)) & 0x200) ? 8 : -8;
                break;
            }
        }
        o->work30 += 0xE;
        if (o->work30 >= 0x480) {
            o->work30 = 0;
        }
        if (o->work30 < 0x80) {
            o->animFrame = (o->work30 / 64) << 8;
            o->vx = o->vx * 15 / 16;
            o->vy = o->vy * 15 / 16;
        } else {
            if (o->work30 < 0x8E) {
                SoundPlaySe(0x20);
            }
            o->animFrame = kSquidSwimFrames[(o->work30 - 0x80) * 18 / 1024];
            if (o->work30 < 0x1C0) {
                c = kSinTable[o->timer & 0x3FF] * 5 / 8;
                s = kSinTable[(o->timer - 0x100) & 0x3FF] * 5 / 8;
                o->vx = c - (o->vx - c) / 16;
                o->vy = s - (o->vy - s) / 16;
                switch (kind) {
                case 0:
                    if (o->work32 != o->timer) {
                        d = (o->work32 - o->timer) & 0x200;
                        if (d) {
                            o->timer -= 12;
                        } else {
                            o->timer += 12;
                        }
                        if ((d ^ (o->work32 - o->timer)) & 0x200) {
                            o->timer = o->work32;
                        }
                    }
                    break;
                case 0x1000:
                case 0x2000:
                    o->timer += o->work32;
                    break;
                }
            } else {
                sp = MathLength2D(o->vx, o->vy) - 2;
                if (sp < 0) {
                    sp = 0;
                }
                c = kSinTable[o->timer & 0x3FF] * sp / 1024;
                s = kSinTable[(o->timer - 0x100) & 0x3FF] * sp / 1024;
                o->vx += (c - o->vx) / 16;
                o->vy += (s - o->vy) / 16;
                switch (kind) {
                case 0:
                    if (o->work32 != o->timer) {
                        d = (o->work32 - o->timer) & 0x200;
                        if (d) {
                            o->timer -= 12;
                        } else {
                            o->timer += 12;
                        }
                        if ((d ^ (o->work32 - o->timer)) & 0x200) {
                            o->timer = o->work32;
                        }
                    }
                    break;
                case 0x1000:
                case 0x2000:
                    o->timer += o->work32 * sp / 1024;
                    break;
                }
            }
        }
        o->x += o->vx;
        o->y += o->vy;
        break;
    }
    if (MapTestBox4(o->x >> 8, o->y >> 8)) {
        o->flags |= 0x1000;
    } else {
        o->flags &= ~0x1000;
    }
}

void DoorBoardsDraw(Object *o) {
    SpriteDef *p;
    short x, y;

    p = &gSpriteDefs[o->def->spriteBase];
    x = (o->x >> 8) * 56 / 64 - gDoorLayerScrollX[0] + 0xA0;
    y = (o->y >> 8) * 56 / 64 - gDoorLayerScrollY[0] + 0x70;
    SpriteDraw(OtSlotCurrent(29), x, y, ((unsigned short)o->flags), &p[(o->animFrame >> 8) + 1]);
}

void PufferfishDraw(Object *o) {
    SpriteDef *p;
    short x, y;
    unsigned char *prim;
    short v;
    int cy;

    p = &gSpriteDefs[o->def->spriteBase];
    x = ((o->x >> 8) - gCameraCenterX[0]) * 60 / 64 + 0xA0;
    y = ((o->y >> 8) - (cy = gCameraCenterY[0] - 16)) * 60 / 64 + 0x62;
    prim = SpriteDrawRotatedScaled(OtSlotCurrent(32), x, y, ((unsigned short)o->flags), &p[(o->animFrame >> 8) + 1], o->timer, o->work30);
    v = 16 - (unsigned char)((unsigned short)o->state >> 4);
    SetShadeTex(prim, 0);
    prim[4] = v - 0x80;
    prim[5] = -0x80 - v * 2;
    prim[6] = -0x80 - v * 2;
}

void PufferfishUpdateHooked(Object *o, Player *r) {
    int s;
    RopeNode *q;

    o->animFrame += 0x40;
    if (o->animFrame >= 0x600) {
        o->animFrame &= 0xFF;
    }
    o->timer = kSinTable[(gStageFrameCount << 3) & 0x3F8] / 16;
    s = r->ropeLength - r->ropeRestLength;
    if (((unsigned short)r->flags) & 2) {
        s >>= 2;
    }
    s -= 8;
    if (s < 0) {
        s = 0;
    }
    o->work30 += s * 4 - 4;
    if (o->work30 < 0x1000) {
        o->work30 = 0x1000;
    }
    if (o->work30 >= 0x1800) {
        o->work30 = 0x1800;
    }
    s = kSinTable[(gStageFrameCount << 3) & 0x3F8] / 16;
    if (MapTestPoint(o->x >> 8, (o->y >> 8) - 0x30)) {
        s += 16;
    }
    if (MapTestPoint(o->x >> 8, (o->y >> 8) + 0x30)) {
        s -= 16;
    }
    if (o->vy >= s) {
        o->vy -= 16;
        if (o->vy < s) {
            o->vy = s;
        }
    } else {
        o->vy += 16;
        if (o->vy >= s) {
            o->vy = s;
        }
    }
    if (o->vx >= 0) {
        o->vx -= 16;
        if (o->vx < 0) {
            o->vx = 0;
        }
    } else {
        o->vx += 16;
        if (o->vx >= 0) {
            o->vx = 0;
        }
    }
    ObjectMoveHookedNoPull(o, r);
    q = r->ropeNodeCount != 1 ? &r->ropeNodes[1] : &r->ropeNodes[0];
    o->work32 = MathAtan2(q[0].x - q[1].x, q[0].y - q[1].y);
    o->state |= 0x4000;
}

short PufferfishTakeHit(Object *o) {
    short a;

    SoundPlaySe(0x22);
    if ((o->state & 0x3F0) == 0) {
        return 0;
    }
    o->state -= 0x10;
    if ((o->state & 0x3F0) != 0) {
        return 0;
    }
    PlayerAddScore(&gPlayer, o->def->score);
    o->work32 = 0xB4;
    gBossDefeated++;
    o->state |= 0xF;
    a = MathAtan2(o->vx, o->vy);
    o->vx = kSinTable[a & 0x3FF] * 2;
    o->vy = kSinTable[(a - 0x100) & 0x3FF] * 2;
    SoundPlaySe(0x21);
    o->flags |= 0x3000;
    return 1;
}

void PufferfishUpdateReleased(Object *o) {
    short f;
    int r;
    short s;

    if (o->state & 0x4000) {
        s = o->work30 >> 3;
        if (s >= 0x220) {
            o->vx = kSinTable[o->work32 & 0x3FF] * s >> 8;
            o->vy = kSinTable[(o->work32 - 0x100) & 0x3FF] * s >> 8;
            SoundPlaySe(0x21);
            o->work32 = 0xB4;
            o->state = (o->state & 0xBFF0) | 4;
        } else {
            o->hookState = 0;
            if (!(((unsigned short)o->flags) & 0x80)) {
                o->def->update(o);
            }
            o->work32 = -1;
            o->state &= 0xBFF0;
        }
    }
    o->work30 -= 8;
    if (o->work30 < 0x400) {
        o->work30 = 0x400;
        if (o->hookState >= 5) {
            o->hookState -= 2;
        }
    }
    o->vx = o->vx * 127 / 128;
    o->vy = o->vy * 127 / 128;
    r = CollideMove16x32(o);
    if (r & 1) {
        ObjectKill(o);
        return;
    }
    f = 0;
    if ((o->y < -0x1000 && o->vy < 0) || ((gWaterLevel << 8) < o->y && o->vy > 0)) {
        f = 1;
        o->vy = -o->vy;
    } else if (r & 0xC000) {
        f = 1;
        o->vy = -o->vy;
    }
    if (r & 0x3000) {
        f = 1;
        o->vx = -o->vx;
    }
    if (f) {
        if (o->vx >= -0x40 && o->vx < 0x40) {
            if (o->vx < 0) {
                o->flags ^= 1;
            } else {
                o->flags &= ~1;
            }
        }
        if (PufferfishTakeHit(o)) {
            o->hookState = 0;
        }
    }
}

#define TOWARD(v, t, d)                                     \
    if ((v) >= (t)) {                                       \
        (v) -= (d);                                         \
        if ((v) < (t)) {                                    \
            (v) = (t);                                      \
        }                                                   \
    } else {                                                \
        (v) += (d);                                         \
        if ((v) >= (t)) {                                   \
            (v) = (t);                                      \
        }                                                   \
    }

#define TOWARD0(v, d)                                       \
    if ((v) >= 0) {                                         \
        (v) -= (d);                                         \
        if ((v) < 0) {                                      \
            (v) = 0;                                        \
        }                                                   \
    } else {                                                \
        (v) += (d);                                         \
        if ((v) >= 0) {                                     \
            (v) = 0;                                        \
        }                                                   \
    }

#define TURN0(o, d)                                         \
    if ((o)->timer != 0) {                                  \
        if ((o)->timer & 0x200) {                           \
            (o)->timer += (d);                              \
            if (!((o)->timer & 0x200)) {                    \
                (o)->timer = 0;                             \
            }                                               \
        } else {                                            \
            (o)->timer -= (d);                              \
            if ((o)->timer & 0x200) {                       \
                (o)->timer = 0;                             \
            }                                               \
        }                                                   \
    }

#define SCALE1000(o)                                        \
    if ((o)->work30 != 0) {                                  \
        if ((o)->work30 >= 0x1000) {                         \
            (o)->work30 -= 8;                                \
            if ((o)->work30 < 0x1000) {                      \
                (o)->work30 = 0x1000;                        \
            }                                               \
        } else {                                            \
            (o)->work30 += 8;                                \
            if ((o)->work30 >= 0x1000) {                     \
                (o)->work30 = 0x1000;                        \
            }                                               \
        }                                                   \
    }

#define BOB(o, s)                                           \
    s = kSinTable[(gStageFrameCount << 3) & 0x3F8] / 16;         \
    if (MapTestPoint((o)->x >> 8, ((o)->y >> 8) - 0x30)) { \
        s += 16;                                            \
    }                                                       \
    if (MapTestPoint((o)->x >> 8, ((o)->y >> 8) + 0x30)) { \
        s -= 16;                                            \
    }

short PufferfishUpdateStates(Object *o) {
    int s;
    int r;
    int v;
    int w;
    short a;
    short t;
    Object *pl;

    if ((o->state & 0xF) == 0xF) {
        o->timer = a = o->timer + 0x40;
        o->vx -= kSinTable[a & 0x3FF] >> 4;
        o->vy -= kSinTable[(a - 0x100) & 0x3FF] >> 4;
        o->work30 = o->work30 * 63 / 64;
        if (o->work30 <= 0x100) {
            o->work30 = 0x100;
        }
        if (--o->work32 < 0) {
            return 1;
        }
        o->x += o->vx;
        o->y += o->vy;
        return 0;
    }
    switch (o->state & 0xF) {
    case 0:
        o->animFrame += 0x40;
        if (o->animFrame >= 0x600) {
            o->animFrame &= 0xFF;
        }
        TURN0(o, 4);
        SCALE1000(o);
        BOB(o, s);
        TOWARD(o->vy, s, 16);
        s = 0x80;
        if (((unsigned short)o->flags) & 1) {
            s = -0x80;
        }
        TOWARD(o->vx, s, 16);
        r = ObjectMoveBox16x32(o);
        if (r & 1) {
            return 1;
        }
        if (r & 0x3000) {
            o->vx = 0;
        }
        if (((unsigned short)o->flags) & 1) {
            if (MapTestPoint((o->x >> 8) - 0x40, o->y >> 8)) {
                r |= 0x2000;
            }
        } else {
            if (MapTestPoint((o->x >> 8) + 0x40, o->y >> 8)) {
                r |= 0x1000;
            }
        }
        if (o->work32 != 0) {
            o->work32--;
        }
        if (!(r & 0x3000)) {
            return 0;
        }
        if (o->work32 != 0) {
            o->work32 = 0;
            o->flags ^= 1;
        } else {
            r = ObjectRandom();
            o->work32 = 0x3C;
            o->state = (o->state & 0xDFF0) | (w = (r & 0x2000) | 1);
        }
        break;
    case 1:
        o->animFrame += 0x40;
        if (o->animFrame >= 0x600) {
            o->animFrame &= 0xFF;
        }
        TURN0(o, 4);
        SCALE1000(o);
        BOB(o, s);
        TOWARD(o->vy, s, 16);
        v = o->vy;
        if (v >= s) {
            o->vy = v - 4;
            if (o->vy < s) {
                o->vy = s;
            }
        } else {
            o->vy = v + 4;
            if (o->vy >= s) {
                o->vy = s;
            }
        }
        if (ObjectMoveBox16x32(o) & 1) {
            return 1;
        }
        if (--o->work32 < 0) {
            o->work32 = 0x168;
            o->state++;
        }
        break;
    case 2:
        o->animFrame += 0x40;
        if (o->animFrame >= 0x600) {
            o->animFrame &= 0xFF;
        }
        TURN0(o, 4);
        SCALE1000(o);
        s = -0x80;
        if (o->state & 0x2000) {
            s = 0x80;
        }
        TOWARD(o->vy, s, 4);
        TOWARD0(o->vx, 8);
        r = ObjectMoveBox16x32(o);
        if (r & 1) {
            return 1;
        }
        if (r & 0x3000) {
            o->vx = 0;
        }
        if (o->state & 0x2000) {
            if ((gWaterLevel << 8) < o->y || MapTestPoint(o->x >> 8, (o->y >> 8) + 0x30) || (r & 0x8000)) {
                o->state &= ~0x2000;
            }
        } else {
            if (o->y < -0x1000 || MapTestPoint(o->x >> 8, (o->y >> 8) - 0x30) || (r & 0x4000)) {
                o->state |= 0x2000;
            }
        }
        if (--o->work32 < 0) {
            o->work32 = 0x3C;
            o->state &= 0xFFF0;
        }
        break;
    case 4:
        o->animFrame += 0x80;
        if (o->animFrame >= 0x600) {
            o->animFrame &= 0xFF;
        }
        if (o->work32 > 0x3C) {
            TURN0(o, 6);
            SCALE1000(o);
        } else {
            pl = (Object *)&gPlayer;
            a = MathAtan2((pl->x - o->x) >> 8, (pl->y - o->y) >> 8);
            if (o->work32 == 0x3C) {
                int f = ((short)((unsigned short)o->flags) & 0xFFFE) | ((unsigned short)a >> 9 & 1);
                o->flags = f;
            }
            a = a + ((((unsigned short)o->flags) & 1) ? 0x100 : -0x100);
            if (o->timer != a) {
                if ((o->timer - a) & 0x200) {
                    o->timer += 8;
                    if (!((o->timer - a) & 0x200)) {
                        o->timer = a;
                    }
                } else {
                    o->timer -= 8;
                    if ((o->timer - a) & 0x200) {
                        o->timer = a;
                    }
                }
            }
        }
        BOB(o, s);
        TOWARD(o->vy, s, 16);
        TOWARD0(o->vx, 8);
        if (ObjectMoveBox16x32(o) & 1) {
            return 1;
        }
        if (--o->work32 != 0) {
            return 0;
        }
        o->work32 = 0xF0;
        o->state++;
        a = o->timer + ((((unsigned short)o->flags) & 1) ? -0x100 : 0x100);
        o->vx = kSinTable[a & 0x3FF] * 2;
        o->vy = kSinTable[(a - 0x100) & 0x3FF] * 2;
        break;
    case 5:
        o->animFrame += 0x80;
        if (o->animFrame >= 0x600) {
            o->animFrame &= 0xFF;
        }
        if (o->work32 >= 0x3C) {
            o->vx = o->vx * 127 / 128;
            o->vy = o->vy * 127 / 128;
        } else {
            TURN0(o, 6);
            SCALE1000(o);
            o->vx = o->vx * 7 / 8;
            o->vy = o->vy * 7 / 8;
        }
        r = CollideMove16x32(o);
        if (r & 1) {
            return 1;
        }
        a = 0;
        if ((o->y < -0x1000 && o->vy < 0) || ((gWaterLevel << 8) < o->y && o->vy > 0)) {
            a = 1;
            o->vy = -o->vy;
        } else if (r & 0xC000) {
            a = 1;
            o->vy = -o->vy;
        }
        if (r & 0x3000) {
            a = 1;
            o->vx = -o->vx;
        }
        if (a) {
            if (o->work32 > 0x3C) {
                o->work32 = 0x3C;
                if (PufferfishTakeHit(o)) {
                    return 0;
                }
            }
        }
        if (--o->work32 != 0) {
            return 0;
        }
        o->work32 = -1;
        o->state &= 0xFFF0;
        break;
    }
    return 0;
}

int TadpoleInit(Object *o, short a1) {
    if (a1 == 0) {
        ObjectDefMarkNeeded((short)(o->type + 1));
        o->timer = 0x5A;
        o->y -= 0x4000;
    }
    return 0;
}

void TadpoleUpdateSingle(Object *o) {
    TadpoleUpdateCommon(o, 0);
}

void TadpoleUpdatePair(Object *o) {
    TadpoleUpdateCommon(o, 1);
}

int FrogInit(Object *o) {
    short v = (ObjectRandom() & 0xFF) + 0x10;
    int r;

    if (((unsigned short)o->flags) & 1) {
        r = -v;
    } else {
        r = v;
    }
    o->vx = r;
    o->state = 0x8014;
    return 0;
}
