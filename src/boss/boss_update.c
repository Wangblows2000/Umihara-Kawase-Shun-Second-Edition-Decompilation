/* Bosses: tadpole with its eggs and frogs, exit ladder, legged barrel, squid swarm and
   pufferfish. Also the list of the perch points and small helpers of the birds. */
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

/* Defined here: reached through $gp */
short gPerchPointCount;
short gDrawBufferIndex;
short gMapWidth;
u8 *gMapShapes;
u8 *gMapAttrs;
short gMapPixelWidth;
short gMapPixelHeight;

/* A scalar, declared as array: the address must not count as small data */
extern short gCameraCenterY[];
extern short gPlayerCatchProgress;

/* These differ from the definitions (short parameters or results): the code of the
   original has no conversion at the calls. */
#ifndef DREAMCAST /* the headers have the real types there */
int MathAtan2(int x, int y);
short MathLength2D(int x, int y);
int ObjectRandom(void);
int MapTestBox4(); /* (short x, short y) */
#endif

/* Entry of the ordering table being built. A function, not a macro: the code differs otherwise. */
static inline u_long *OtSlotCurrent(short index) {
    return &gOrderingTables[gDrawBufferIndex].ot[index];
}

/* Moves v towards `target` by at most `step`; step first, then limit */
#define APPROACH(v, target, step)   \
    if ((v) >= (target)) {          \
        (v) -= (step);              \
        if ((v) < (target)) {       \
            (v) = (target);         \
        }                           \
    } else {                        \
        (v) += (step);              \
        if ((v) >= (target)) {      \
            (v) = (target);         \
        }                           \
    }

/* The same towards 0, with a test for 0 first */
#define APPROACH_ZERO(v, step)      \
    if ((v) != 0) {                 \
        APPROACH(v, 0, step);       \
    }

/* The same as DropFishUpdateStunned. Not used. */
void DropFishUpdateStunnedUnused(Object *o) {
    o->timer = 0;
    o->work32 = 0;
    ObjectUpdateStunned(o);
}

/* Start of a stage: only the three points that follow the player. */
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

/* Returns the index of the new point, 1 when the list is full.
   Not called: the init callbacks of the birds have copies of it. */
short PerchAddPoint(short x, short y, short depth, short flags) {
    if (gPerchPointCount >= PERCH_POINT_MAX) {
        return 1;
    }
    gPerchPoints[gPerchPointCount].x = x;
    gPerchPoints[gPerchPointCount].y = y;
    gPerchPoints[gPerchPointCount].depth = depth;
    gPerchPoints[gPerchPointCount].flags = flags;
    gPerchPointCount++;
    return gPerchPointCount - 1;
}

/* BIRD_FLAP with a random vertical speed (work30) for 90-153 frames.
   Not called: BirdUpdate has copies of it. */
void BirdStartFlapping(Object *o) {
    o->work30 = (ObjectRandom() & 0x1FF) - 0x100;
    o->timer = (ObjectRandom() & 0x3F) + 90;
    o->state = (o->state & ~BIRD_ACTION_MASK) | BIRD_FLAP;
}

/* Brings the depth (work32) of a bird one step towards the play plane. Not called. */
void BirdStepDepthToZero(Object *o) {
    int depth = o->work32;

    if (depth != 0) {
        if (depth >= 0) {
            depth--;
        } else {
            depth++;
        }
        o->work32 = depth;
    }
}

/* While it spits eggs the tadpole would turn red with work30 above 0x20, but work30 is
   only 4 then: the colour stays neutral. */
void TadpoleDraw(Object *o) {
    SpriteDef *sprites;
    short x, y;
    POLY_FT4 *poly;
    short red;
    int camY;

    sprites = &gSpriteDefs[o->def->spriteBase];
    x = OBJECT_SCREEN_X(o, gCameraCenterX[0]);
    y = OBJECT_SCREEN_Y(o, gCameraCenterY[0], camY);
    poly = SpriteDraw(OtSlotCurrent(32), x, y, o->flags, &sprites[(o->animFrame >> 8) + 1]);
    if (poly != 0 && (o->state & 7) == TADPOLE_SPIT_EGGS) {
        red = o->work30 - 0x20;
        if (red < 0) {
            red = 0;
        }
        SetShadeTex(poly, 0);
        poly->r0 = SPRITE_SHADE_NORMAL + red;
        poly->g0 = SPRITE_SHADE_NORMAL - red / 2;
        poly->b0 = SPRITE_SHADE_NORMAL - red;
    }
}

/* LadderPattern.kinds and the rows of the ladder that is drawn */
#define LADDER_ROW_TOP 1
#define LADDER_ROW_MIDDLE 2
#define LADDER_ROW_END 3
#define LADDER_ROW_ODD 4           /* + for every second row */
#define LADDER_ROW_BELOW_TERRAIN 8 /* + when the tile above it is solid */

#define LADDER_PATTERN_ROWS 24

/* Rows of the ladder strip in the texture. It stands here, before the first switch, because
   of the order of the constants in the original. */
const LadderPattern kLadderTilePattern = { {
    1, 6, 10, 6, 2, 6, 2, 6, 2, 7, 3, 0, 0, 5, 10, 14, 9, 14, 10, 15, 11, 0, 0, 13,
} };

/* Returns 1 if there is no ground dx tiles in front of the object: the same as ObjectNoGroundAhead */
static inline int ObjectNoGroundAheadInline(Object *o, short dx) {
    int x;
    short n; /* column, then loop counter */
    short index;

    x = o->x >> 11;
    if (o->flags & OBJ_FACING_LEFT) {
        n = x - dx;
    } else {
        n = x + dx;
    }
    if ((u16)n < (u16)gMapWidth) {
        index = n + ((o->y >> 11) + 8) * gMapWidth;
        for (n = 0; n < 8; n++) {
            if (gMapShapes[index]) {
                break;
            }
            index -= gMapWidth;
        }
        if (n < 8) {
            goto found;
        }
    }
    return 1;
found:
    return 0;
}

/* Tadpole. Each phase: it hops towards its side, spits eggs after a few hops (not in phase 0),
   backs off and turns at a floor tile FLOOR_ATTR_BOSS, charges to the edge of the floor and turns again.
   After the charge of the last phase it leaps off the floor: then it counts as defeated.
   timer and work30 depend on the action. isPair: 0 or 1, selects the last phase. */
void TadpoleUpdateCommon(Object *o, short isPair) {
    Player *player;
    u16 oldFlags;
    int oldVy;
    u16 speed;

    player = &gPlayer;
    oldFlags = o->flags;
    oldVy = o->vy;
    switch (o->state & TADPOLE_ACTION_MASK) {
    case TADPOLE_WAIT:
    case TADPOLE_CHARGE_WAIT:
        o->vx = 0;
        if (o->flags & OBJ_ON_GROUND) {
            if (--o->timer <= 0) {
                o->timer = 0;
                o->work30 = 0;
                o->state++;
            }
        }
        o->animFrame = ANIM_FRAME(6);
        break;
    case TADPOLE_HOP:
        /* work30: number of hops */
        if (o->flags & OBJ_ON_GROUND) {
            if (o->timer == 0 && ++o->work30 >= 4 && (o->state & TADPOLE_PHASE_MASK)) {
                o->flags ^= OBJ_ON_GROUND;
                o->state = (o->state & ~TADPOLE_ACTION_MASK) | TADPOLE_SPIT_EGGS;
                o->timer = kTadpoleSpitFrames[(o->state >> 4) & 0xF];
                break;
            }
            if (++o->timer >= 30) {
                if (o->floorAttr == FLOOR_ATTR_BOSS) {
                    o->timer = 0;
                    o->work30 = 0;
                    o->state = (o->state & ~TADPOLE_ACTION_MASK) | TADPOLE_BACK_OFF;
                    break;
                }
                o->vx = (o->flags & OBJ_FACING_LEFT) ? -0x180 : 0x180;
                o->vy = -0x800;
                o->timer = 6;
            } else {
                o->vx = 0;
            }
            o->animFrame = ANIM_FRAME(6);
        } else if (o->timer != 0) {
            o->timer--;
            o->animFrame = ANIM_FRAME(7);
        } else {
            o->animFrame = ANIM_FRAME(8);
        }
        break;
    case TADPOLE_SPIT_EGGS:
        o->vx = 0;
        if (--o->timer == 0) {
            o->timer = 60;
            o->state &= ~TADPOLE_ACTION_MASK;
            break;
        }
        if ((o->timer & 0x1F) == 0) {
            /* flags: the egg flies backwards */
            if (ObjectSpawnChild(o->x, o->y, o->type + 1, (o->flags ^ OBJ_FACING_LEFT) & OBJ_FACING_LEFT)) {
                SoundPlaySe(SE_EGG_SPIT);
            }
        }
        o->animFrame = (o->timer & 8) ? ANIM_FRAME(9) : ANIM_FRAME(10);
        break;
    case TADPOLE_BACK_OFF:
        /* work30: 0 stands, 1 goes on, 2 goes back; then it turns and the next phase begins */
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
            o->vx = (o->flags & OBJ_FACING_LEFT) ? -0x180 : 0x180;
            if (++o->timer >= 20) {
                o->timer = 0;
                o->work30++;
            }
            o->animFrame += 0x20;
            if (o->animFrame >= ANIM_FRAME(6)) {
                o->animFrame &= 0xFF;
            }
            break;
        case 2:
            o->vx = (o->flags & OBJ_FACING_LEFT) ? 0x180 : -0x180;
            if (++o->timer >= 20) {
                o->timer = 90;
                o->animFrame = ANIM_FRAME(6);
                o->state = (o->state & ~TADPOLE_ACTION_MASK) | TADPOLE_CHARGE_WAIT;
                o->flags ^= OBJ_FACING_LEFT;
                o->state += TADPOLE_PHASE_STEP;
                break;
            }
            o->animFrame -= 0x20;
            if (o->animFrame < 0) {
                o->animFrame = (o->animFrame & 0xFF) | ANIM_FRAME(5);
            }
            break;
        }
        break;
    case TADPOLE_CHARGE:
        {
            int vx;

            speed = kTadpoleChargeSpeed[(u8)o->state >> 4];
            if (o->flags & OBJ_FACING_LEFT) {
                vx = -(short)speed;
            } else {
                vx = (short)speed;
            }
            o->vx = vx;
        }
        if (ObjectNoGroundAheadInline(o, 4)) {
            if ((o->state & TADPOLE_PHASE_MASK) >= kTadpoleLastPhase[isPair]) {
                o->state = (o->state & ~TADPOLE_ACTION_MASK) | TADPOLE_LEAVE;
                o->timer = 30;
            } else {
                o->state++;
                o->timer = 120;
            }
        }
        o->animFrame += (short)kTadpoleChargeSpeed[(u8)o->state >> 4] >> 3;
        if (o->animFrame >= ANIM_FRAME(6)) {
            o->animFrame &= 0xFF;
        }
        break;
    case TADPOLE_TURN:
        o->vx = 0;
        if (--o->timer == 0) {
            o->timer = 0;
            o->work30 = 0;
            o->flags ^= OBJ_FACING_LEFT;
            o->state = (o->state & ~TADPOLE_ACTION_MASK) | TADPOLE_HOP;
        }
        o->animFrame = ANIM_FRAME(6);
        break;
    case TADPOLE_LEAVE:
        if (o->flags & OBJ_ON_GROUND) {
            o->vx = 0;
            if (--o->timer == 0) {
                o->vx = (o->flags & OBJ_FACING_LEFT) ? -0x200 : 0x200;
                o->vy = -0x800;
                PlayerAddScore(player, o->def->score);
                o->timer = 6;
                gBossDefeated++;
            }
            o->animFrame = ANIM_FRAME(6);
        } else if (o->timer != 0) {
            o->timer--;
            o->animFrame = ANIM_FRAME(7);
        } else {
            o->animFrame = ANIM_FRAME(8);
        }
        break;
    }
    ObjectFallAndMove(o);
    if ((o->flags & OBJ_ON_GROUND) && !(oldFlags & OBJ_ON_GROUND) && oldVy >= 0x200) {
        SoundPlaySe(SE_TADPOLE_LAND);
    }
}

/* Egg of the tadpole and the frog that comes out of it.
   Egg (state FROG_EGG + frames): bounces on the floor a few times, then hatches; in water it
   goes on sinking. Frog: hops and croaks on land, swims at the surface of water (timer:
   frames of the swimming stroke), ends after 30 seconds (work30). */
void FrogUpdate(Object *o) {
    int oldY;
    int vy;
    int n;
    int random;
    short time;
    u16 state;

    state = o->state;
    if (o->state & FROG_EGG_FLAG) {
        if (o->state < FROG_EGG + FROG_HATCH_FRAMES) {
            o->animFrame = (FROG_EGG + FROG_HATCH_FRAMES - 1 - state) * 32 + ANIM_FRAME(1);
            APPROACH_ZERO(o->vx, 16);
            if (--o->state == 0x7FFF) {
                /* out of the egg */
                o->state = 0x40;
                o->timer = 0;
                o->work30 = 0;
                o->flags &= ~OBJ_NO_HOOK;
            }
        } else {
            o->animFrame = 0;
            if ((o->y >> 8) >= gWaterLevel) {
                o->state = FROG_EGG + 0x20;
            } else if (o->flags & OBJ_ON_GROUND) {
                if (--o->state >= FROG_EGG + FROG_HATCH_FRAMES) {
                    /* the bounces get lower */
                    time = o->state - (FROG_EGG + FROG_HATCH_FRAMES);
                    o->vy = -(time << 6) - 0x100;
                } else {
                    o->vx = 0;
                }
            }
        }
    } else {
        if (++o->work30 > 1800) {
            ObjectKill(o);
            return;
        }
        oldY = o->y;
        vy = o->vy;
        if (!(o->flags & OBJ_ON_GROUND)) {
            if ((oldY >> 8) >= gWaterLevel) {
                /* floats 24 pixels below the surface */
                n = oldY - PIXELS(gWaterLevel) - PIXELS(24);
                if (n >= PIXELS(8)) {
                    n = PIXELS(8);
                }
                if (n < -PIXELS(16)) {
                    n = -PIXELS(16);
                }
                o->vy = vy - (n >> 6);
                if (o->vy >= -0x400 && o->vy < -0x200) {
                    o->vy = -0x200;
                }
                if (o->vy > 0x200) {
                    o->vy = 0x200;
                }
                /* lowest point: a stroke, sometimes to the other side */
                if (vy >= 0) {
                    if (o->vy < 0) {
                        if (o->vx == 0 || (u16)ObjectRandom() < 0x3000) {
                            o->flags ^= OBJ_FACING_LEFT;
                        }
                        o->vx = (o->flags & OBJ_FACING_LEFT) ? -0x200 : 0x200;
                        o->timer = 20;
                    }
                }
                /* highest point: sometimes a jump out of the water */
                if (vy < 0) {
                    if (o->vy >= 0 && (u16)ObjectRandom() < 0x6000) {
                        o->vy = -0x480;
                    }
                }
                APPROACH_ZERO(o->vx, 4);
                if (o->timer != 0) {
                    o->timer--;
                    o->animFrame = ANIM_FRAME(10);
                } else {
                    o->animFrame = ANIM_FRAME(9);
                }
                if (ObjectMoveAndLand(o)) {
                    ObjectKill(o);
                    return;
                }
            } else {
                o->animFrame = ANIM_FRAME(7);
                if (o->vy < -0xFF) {
                    o->animFrame = ANIM_FRAME(6);
                }
                if (o->vy >= 0x100) {
                    o->animFrame = ANIM_FRAME(8);
                }
                if (ObjectFallAndMove(o)) {
                    ObjectKill(o);
                    return;
                }
            }
            if (o->vy > 0x200) {
                ObjectSplashAtWater(o, oldY, OBJ_TYPE_SPLASH_MEDIUM - OBJ_TYPE_SPLASH_FIRST);
            }
            return;
        }
        /* on land; state: frames until the next hop, it croaks every 32 frames */
        if (--o->state >= 0) {
            o->vy = 0;
            o->vx = 0;
            n = o->state & 0x1F;
            if (n >= 0x10) {
                if (n == 0x1F) {
                    SoundPlaySe(SE_FROG_CROAK);
                }
                o->animFrame = (o->state & 4) ? ANIM_FRAME(4) : ANIM_FRAME(5);
            } else {
                o->animFrame = ANIM_FRAME(3);
            }
        } else {
            random = ObjectRandom();
            time = ((u16)random >= 0x4000) ? 0x10 : 0x60;
            o->state = time;
            if ((random & 0xFF) < 0x40) {
                o->flags ^= OBJ_FACING_LEFT;
            }
            o->vx = (o->flags & OBJ_FACING_LEFT) ? -0x180 : 0x180;
            o->vy = -0x500;
            o->animFrame = ANIM_FRAME(6);
        }
    }
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    }
}

/* Takes the next `size` shorts of the packet buffer. The sum is written with integers and the
   buffer index in `packet`, because the code of the original adds in this order. */
#define ALLOC_LADDER_PACKET(packet, size)                         \
    {                                                             \
        int start = (int)&gSpritePackets[0][gSpritePacketPos];    \
                                                                  \
        packet = (SPRT *)(int)gDrawBufferIndex;                   \
        packet = (SPRT *)((int)packet << 10);                     \
        packet = (SPRT *)((int)packet + start);                   \
    }                                                             \
    gSpritePacketPos = gSpritePacketPos + (size)

/* Draws the unrolled part of the ladder, one row for each 8 pixels of the map (7.5 on the
   screen). Rows behind terrain are left out. The texture shows a strip of 24 rows (pattern):
   in blocks of 8 rows the longest parts of the ladder that occur in the strip are drawn as one sprite. */
void ExitLadderDraw(Object *o) {
    short rows[8]; /* LADDER_ROW_*, 0 = behind terrain */
    LadderPattern pattern;
    short tile, rowCount, pixelY;
    short i, k, j, m, l, start;
    short bestLength, step, best;
    short y, h;
    short x;
    SPRT *sprite;

    pattern = kLadderTilePattern;
    tile = (o->y >> 11) * gMapWidth + (o->x >> 11) - 1;
    rowCount = o->state >> 3;
    if (rowCount != 0) {
        rowCount++;
    }
    x = OBJECT_SCREEN_X(o, gCameraCenterX[0]) - 10;
    pixelY = o->y >> 8;
    if ((u16)(x + 0x20) >= SCREEN_WIDTH + 0x20) {
        return;
    }
    i = 0;
    while (rowCount != 0) {
        /* kinds of the next 8 rows */
        start = i;
        for (k = 0; k < 8 && i < rowCount; k++, i++, tile += gMapWidth) {
            rows[k] = LADDER_ROW_MIDDLE;
            if (i == rowCount - 1) {
                rows[k] = LADDER_ROW_END;
            }
            if (i == 0) {
                rows[k] = LADDER_ROW_TOP;
            }
            rows[k] |= (i & 1) << 2;
            if (gMapShapes[tile - gMapWidth]) {
                rows[k] |= LADDER_ROW_BELOW_TERRAIN;
            }
            if (gMapShapes[tile]) {
                rows[k] = 0;
            }
        }
        for (j = 0; j < k; j += step) {
            /* longest match of the rows from j on; a hidden row matches everything */
            bestLength = 0;
            best = 0;
            for (m = 0; m < LADDER_PATTERN_ROWS; m++) {
                if (rows[j] == 0 || rows[j] == pattern.kinds[m]) {
                    for (l = 1; m + l < LADDER_PATTERN_ROWS && start + l < rowCount; l++) {
                        if (rows[j + l] == 0) {
                            l++;
                            break;
                        }
                        if (rows[j + l] != pattern.kinds[m + l]) {
                            break;
                        }
                    }
                    /* an even number of rows, unless it is the end: a row is 7.5 pixels high */
                    if (start + j + l < rowCount && l >= 2) {
                        l &= ~1;
                    }
                    if (bestLength < l) {
                        bestLength = l;
                        best = m;
                    }
                }
            }
            step = bestLength;
            if (step != 0) {
                if (rows[j] == 0) {
                    j++;
                    bestLength--;
                }
                if (bestLength != 0 && rows[j + bestLength - 1] == 0) {
                    bestLength--;
                }
            }
            y = (pixelY - gCameraCenterY[0]) * 60 / 64 + (short)((start + j) * 15 / 2 + SCREEN_HEIGHT / 2);
            if (bestLength != 0) {
                h = (bestLength * 15 + 1) / 2;
                if (y + h >= 0 && y < SCREEN_HEIGHT) {
                    if ((u32)(gSpritePacketPos + 10) <= SPRITE_PACKET_SIZE) {
                        ALLOC_LADDER_PACKET(sprite, 10);
                        SetSprt(sprite);
                        SetShadeTex(sprite, 1);
                        SetSemiTrans(sprite, 0);
                        sprite->x0 = x;
                        sprite->y0 = y;
                        sprite->w = 20;
                        sprite->h = h;
                        sprite->u0 = 102;
                        sprite->v0 = best * 15 / 2;
                        sprite->clut = GetClut(176, MAP_CLUT_Y);
                        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[32], sprite);
                    }
                }
            }
            if (step == 0) {
                return;
            }
        }
        if (i >= rowCount) {
            break;
        }
    }
    /* added last, so that it comes before the sprites */
    if ((u32)(gSpritePacketPos + 6) <= SPRITE_PACKET_SIZE) {
        ALLOC_LADDER_PACKET(sprite, 6);
        SetDrawMode((DR_MODE *)sprite, 0, 0, GetTPage(0, 0, 576, 0), 0);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[32], sprite);
    }
}

/* When the boss is defeated the ladder unrolls by a pixel per frame up to work30; each open
   tile pair that it reaches becomes a ladder in the map, with a puff. */
void ExitLadderUpdate(Object *o) {
    short row;
    short index;

    if (gBossDefeated != 0 && o->state < o->work30) {
        o->state++;
        if ((o->state & 7) == 7) {
            row = o->state >> 3;
            index = ((o->y >> 11) + row) * gMapWidth + (o->x >> 11) - 1;
            if (gMapShapes[index] == 0 && gMapShapes[index + 1] == 0) {
                gMapAttrs[index] = MAP_MARK_LADDER;
                gMapAttrs[index + 1] = 0;
                ObjectSpawnInPuff(o->x, o->y + ((row + 1) << 11), 0);
            }
        }
    }
}

/* Next walking picture, facing the way it moves: the same as LeggedBarrelAnimateWalk */
static inline void LeggedBarrelAnimateWalkInline(Object *o) {
    if (o->vx > 0) {
        o->flags &= ~OBJ_FACING_LEFT;
    }
    if (o->vx < 0) {
        o->flags |= OBJ_FACING_LEFT;
    }
    o->animFrame += 0x30;
    if (o->animFrame < ANIM_FRAME(9)) {
        o->animFrame = (o->animFrame & 0xFF) | ANIM_FRAME(14);
    }
    if (o->animFrame >= ANIM_FRAME(15)) {
        o->animFrame = (o->animFrame & 0xFF) | ANIM_FRAME(9);
    }
}

/* Picture while it walks or hops */
#define BARREL_WALK_PICTURE(o)                     \
    if (!((o)->work30 & BARREL_AIR_COUNT_MASK)) {  \
        (o)->animFrame = ANIM_FRAME(15);           \
    } else {                                       \
        LeggedBarrelAnimateWalkInline(o);          \
    }

/* Picture of a jump on the spot */
#define BARREL_JUMP_PICTURE(o)                     \
    if ((o)->work30 & BARREL_AIR_COUNT_MASK) {     \
        (o)->animFrame = ANIM_FRAME(8);            \
    } else {                                       \
        (o)->animFrame = ANIM_FRAME(15);           \
    }

/* Legged barrel: performs kLeggedBarrelScript, a list of pairs (BARREL_* action, frames).
   state: index of the current pair, timer: frames left (0 at the end of the list: stays there), work30:
   BARREL_AIR_*. Only sets speed and picture; the caller moves the object. */
void LeggedBarrelRunScript(Object *o) {
    short action;
    short index;
    int speed; /* a variable: with the number in its place the code differs */

    if (o->flags & OBJ_ON_GROUND) {
        o->work30 = (o->work30 & ~BARREL_AIR_COUNT_MASK) + BARREL_AIR_FRAMES;
    } else if (o->work30 & BARREL_AIR_COUNT_MASK) {
        o->work30--;
    }
    index = o->state;
    if (o->timer > 0 && --o->timer == 0) {
        o->state = (index += 2);
        o->timer = kLeggedBarrelScript[index + 1];
    }
    action = kLeggedBarrelScript[index];
    if (action < BARREL_WALK_LEFT || action == BARREL_SQUAT_UNTIL_CLEAR) {
        if (o->flags & OBJ_ON_GROUND) {
            APPROACH(o->vx, 0, 0x40);
        }
        if (o->work30 & BARREL_AIR_COUNT_MASK) {
            switch (action) {
            case BARREL_IDLE:
            default:
                o->animFrame = 0;
                break;
            case BARREL_STAND_UP:
                o->animFrame += 0x40;
                if (o->animFrame < ANIM_FRAME(5)) {
                    o->animFrame = ANIM_FRAME(5);
                }
                if (o->animFrame > ANIM_FRAME(8)) {
                    o->animFrame = ANIM_FRAME(8);
                }
                break;
            case BARREL_SQUAT_UNTIL_CLEAR:
                /* until the fish are gone */
                if (gEnemyLoad != 0 && o->timer < 4) {
                    o->timer = 4;
                }
                /* fallthrough */
            case BARREL_SQUAT:
                o->animFrame -= 0x40;
                if (o->animFrame < ANIM_FRAME(5)) {
                    o->animFrame = 0;
                }
                if (o->animFrame > ANIM_FRAME(8)) {
                    o->animFrame = ANIM_FRAME(8);
                }
                break;
            case BARREL_THROW_FISH:
                o->animFrame += 0x30;
                if (o->animFrame < ANIM_FRAME(1)) {
                    o->animFrame = (o->animFrame & 0xFF) | ANIM_FRAME(4);
                }
                if (o->animFrame >= ANIM_FRAME(5)) {
                    o->animFrame = (o->animFrame & 0xFF) | ANIM_FRAME(1);
                }
                if ((o->timer & 0x1F) == 0x10) {
                    if (ObjectSpawnChild(o->x, o->y, OBJ_TYPE_BLUE_FISH, 0)) {
                        SoundPlaySe(SE_BUCKET_THROW);
                    }
                }
                break;
            }
        } else {
            o->animFrame = ANIM_FRAME(15);
        }
    } else if (action == BARREL_WALK_LEFT) {
        if (o->flags & OBJ_ON_GROUND) {
            speed = -0x200;
            APPROACH(o->vx, speed, 0x60);
        }
        BARREL_WALK_PICTURE(o);
    } else if (action == BARREL_WALK_RIGHT) {
        if (o->flags & OBJ_ON_GROUND) {
            speed = 0x200;
            APPROACH(o->vx, speed, 0x60);
        }
        BARREL_WALK_PICTURE(o);
    } else if (action == BARREL_HOP_LEFT_LOW) {
        if (o->flags & OBJ_ON_GROUND) {
            o->vx = -0x200;
            o->vy = -0x400;
        }
        BARREL_WALK_PICTURE(o);
    } else if (action == BARREL_HOP_RIGHT_LOW) {
        if (o->flags & OBJ_ON_GROUND) {
            o->vx = 0x200;
            o->vy = -0x400;
        }
        BARREL_WALK_PICTURE(o);
    } else if (action == BARREL_HOP_LEFT_MID) {
        if (o->flags & OBJ_ON_GROUND) {
            o->vx = -0x200;
            o->vy = -0x600;
        }
        BARREL_WALK_PICTURE(o);
    } else if (action == BARREL_HOP_RIGHT_MID) {
        if (o->flags & OBJ_ON_GROUND) {
            o->vx = 0x200;
            o->vy = -0x600;
        }
        BARREL_WALK_PICTURE(o);
    } else if (action == BARREL_HOP_LEFT_HIGH) {
        if (o->flags & OBJ_ON_GROUND) {
            o->vx = -0x100;
            o->vy = -0x800;
            o->work30 |= BARREL_HIGH_JUMP;
        }
        BARREL_WALK_PICTURE(o);
    } else if (action == BARREL_HOP_RIGHT_HIGH) {
        if (o->flags & OBJ_ON_GROUND) {
            o->vx = 0x100;
            o->vy = -0x800;
            o->work30 |= BARREL_HIGH_JUMP;
        }
        BARREL_WALK_PICTURE(o);
    } else if (action == BARREL_JUMP_LOW) {
        if (o->flags & OBJ_ON_GROUND) {
            o->vy = -0x400;
        } else {
            APPROACH(o->vx, 0, 0x10);
        }
        BARREL_JUMP_PICTURE(o);
    } else if (action == BARREL_JUMP_MID) {
        if (o->flags & OBJ_ON_GROUND) {
            o->vy = -0x600;
        } else {
            APPROACH(o->vx, 0, 0x10);
        }
        BARREL_JUMP_PICTURE(o);
    } else if (action == BARREL_JUMP_HIGH) {
        if (o->flags & OBJ_ON_GROUND) {
            o->vy = -0x800;
            o->work30 |= BARREL_HIGH_JUMP;
        } else {
            APPROACH(o->vx, 0, 0x10);
        }
        BARREL_JUMP_PICTURE(o);
    }
    if (o->vy >= 0) {
        o->work30 &= ~BARREL_HIGH_JUMP;
    }
    o->vy = (o->work30 & BARREL_HIGH_JUMP) ? o->vy + OBJECT_GRAVITY / 2 : o->vy + OBJECT_GRAVITY;
    if (o->vy > OBJECT_MAX_SPEED) {
        o->vy = OBJECT_MAX_SPEED;
    }
}

/* o is a squid of the swarm, or a puff in which something appears */
#define IS_SQUID_OF(o, swarm) \
    (((o)->type == OBJ_TYPE_PUFF && (o)->work32 != 0) || (o)->type == (swarm)->type + 1)

/* Invisible object that sends the squids: waits until the player stands on a floor tile
   FLOOR_ATTR_BOSS, then sends three waves of six squids (SQUID_WAVE_*). A wave starts when no
   enemy is left; after the third the boss counts as defeated.
   timer: frames until the next squid; work30: slot of the leader, whose position the swarm
   takes over where it is free (own slot: no leader). */
void SquidSwarmUpdate(Object *o) {
    Object *squid;
    Object *other;
    Object *next;
    short wave;
    short i;
    int best;
    int x, y;

    wave = o->state & SQUID_WAVE_MASK;
    switch (wave) {
    case (short)SQUID_WAVE_WAITING:
        if (gPlayerGroundType[0] == FLOOR_ATTR_BOSS || gPlayerGroundType[0] == FLOOR_ATTR_BOSS_2) {
            o->state &= SQUID_COUNT_MASK;
        }
        return;
    case SQUID_WAVE_LEADER_TURNS_TO_PLAYER:
    case SQUID_WAVE_LEADER_CIRCLES:
    case SQUID_WAVE_INDEPENDENT:
        break;
    default:
        return;
    }
    if ((o->state & SQUID_COUNT_MASK) < SQUIDS_PER_WAVE) {
        if (--o->timer == 0) {
            o->timer = 20;
            squid = ObjectSpawnInPuff(o->x, o->y, (o->type + 1) | 0x8000);
            if (squid != 0) {
                SoundPlaySe(SE_PUFF);
                switch (wave) {
                case SQUID_WAVE_LEADER_TURNS_TO_PLAYER:
                case SQUID_WAVE_LEADER_CIRCLES:
                    /* all start in the direction of the first one */
                    if ((o->state & SQUID_COUNT_MASK) == 0) {
                        gSquidTurnHistory[0] = squid->timer;
                        o->work30 = squid - gObjects;
                    } else {
                        squid->timer = gSquidTurnHistory[0];
                    }
                    break;
                case SQUID_WAVE_INDEPENDENT:
                    squid->timer += 0xE0 + (o->state & SQUID_COUNT_MASK) * 0xC0;
                    o->work30 = o - gObjects;
                    break;
                }
                squid->state = (wave | 1) | (o->state << 8);
            }
            o->state++;
            if ((o->state & SQUID_COUNT_MASK) < SQUIDS_PER_WAVE) {
                o->timer = 20;
            } else {
                o->state |= SQUID_COUNT_MASK;
            }
        }
    }
    if (o->work30 < 0) {
        return;
    }
    squid = &gObjects[o->work30];
    if (squid != o) {
        if (!(((short)squid->flags & OBJ_ACTIVE) && IS_SQUID_OF(squid, o)
              && (squid->state & (SQUID_WAVE_MASK | SQUID_NUMBER_MASK)) == wave && squid->hookState == 0)) {
            /* the leader is gone or stunned: the one with the lowest number takes its place */
            best = 0x1000; /* larger than any SQUID_NUMBER_MASK value */
            next = squid;
            for (i = 0; i < OBJECT_MAX; i++) {
                other = &gObjects[i];
                if (((short)other->flags & OBJ_ACTIVE) && IS_SQUID_OF(other, o)
                    && (other->state & SQUID_WAVE_MASK) == wave && other->hookState == 0
                    && (other->state & SQUID_NUMBER_MASK) < best) {
                    best = other->state & SQUID_NUMBER_MASK;
                    next = other;
                }
            }
            if (best < 0x1000) {
                next->state &= ~SQUID_NUMBER_MASK;
                o->work30 = next - gObjects;
            }
        } else if ((o->state & SQUID_COUNT_MASK) >= SQUIDS_PER_WAVE) {
            x = squid->x >> 8;
            if (x >= 8 && x < gMapPixelWidth - 8) {
                y = squid->y >> 8;
                if (y >= 8 && y < gMapPixelHeight - 8 && !MapTestBox4(x, y)) {
                    o->x = squid->x;
                    o->y = squid->y;
                }
            }
        }
    }
    if (gEnemyLoad == 0) {
        if (wave >= SQUID_WAVE_INDEPENDENT) {
            /* the score of the swarm is 0 in gObjectDefs; its pullBonus of 2916 may be meant for it */
            PlayerAddScore(&gPlayer, o->def->score);
            gBossDefeated++;
            ObjectVanish(o);
        } else {
            o->timer = 240;
            o->work30 = -1;
            o->state = (o->state + SQUID_WAVE_STEP) & SQUID_WAVE_MASK;
        }
    }
}

#define SQUID_SCALE (SPRITE_SCALE_ONE * 3 / 4)

/* As ObjectDraw at 3/4 of the size, turned into the direction in which it swims. */
void SquidDraw(Object *o) {
    SpriteDef *sprites;
    short x, y;
    int camY;
    short otIndex; /* a constant, but with the number at its uses the code differs */

    otIndex = 0x20;
    sprites = &gSpriteDefs[o->def->spriteBase];
    x = OBJECT_SCREEN_X(o, gCameraCenterX[0]);
    y = OBJECT_SCREEN_Y(o, gCameraCenterY[0], camY);
    if (o->hookState != 0 && o->def->stunStarY != OBJ_STARS_NORMAL_PICTURE) {
        if (o->def->stunStarY != OBJ_STARS_NONE) {
            ObjectDrawStunStars(o, o->def->stunStarY, o->hookState);
        }
        if ((u_short)o->hookState >= 0x40 || (o->hookState & 8)) {
            if (o->hookState != HOOK_STATE_CAUGHT) {
                SpriteDrawRotatedScaled(&gOrderingTables[gDrawBufferIndex].ot[otIndex], x, y, o->flags, sprites,
                    0, SQUID_SCALE);
            } else {
                SpriteDrawPinched(&gOrderingTables[gDrawBufferIndex].ot[33], x, y, o->flags, sprites,
                    gPlayerCatchProgress >> 5, SQUID_SCALE);
            }
        }
    } else {
        SpriteDrawRotatedScaled(&gOrderingTables[gDrawBufferIndex].ot[otIndex], x, y, o->flags,
            &sprites[(o->animFrame >> 8) + 1], MathAtan2(o->vx, o->vy), SQUID_SCALE);
    }
}

/* SquidTurnToTarget with 12 per frame */
#define SQUID_TURN_TO_TARGET(o, side)                           \
    if ((o)->work32 != (o)->timer) {                            \
        side = ((o)->work32 - (o)->timer) & ANGLE_HALF;         \
        if (side) {                                             \
            (o)->timer -= 12;                                   \
        } else {                                                \
            (o)->timer += 12;                                   \
        }                                                       \
        if ((side ^ ((o)->work32 - (o)->timer)) & ANGLE_HALF) { \
            (o)->timer = (o)->work32;                           \
        }                                                       \
    }

/* Direction from the object to the player */
#define ANGLE_TO_PLAYER(o, player) MathAtan2(((player)->x - (o)->x) >> 8, ((player)->y - (o)->y) >> 8)

/* Squid: swims in strokes through terrain; there the line cannot hook it.
   timer: direction. work30: phase of the stroke, 0 to 0x47F, + 14 per frame: it glides, from
   0x80 on it speeds up, from 0x1C0 on it slows down.
   work32: chosen at the start of each stroke: the direction to turn to (wave
   SQUID_WAVE_LEADER_TURNS_TO_PLAYER) or the turn per frame, 8 or -8, towards the player. In the
   first two waves the leader stores it in gSquidTurnHistory and the others use the stored values. */
void SquidUpdate(Object *o) {
    short wave;
    short speed;
    short swimX;
    short swimY;
    short side;
    Player *player;

    wave = o->state & SQUID_WAVE_MASK;
    switch (wave) {
    case SQUID_WAVE_LEADER_TURNS_TO_PLAYER:
    case SQUID_WAVE_LEADER_CIRCLES:
    case SQUID_WAVE_INDEPENDENT:
        if (o->work30 == 0) {
            switch (wave) {
            case SQUID_WAVE_LEADER_TURNS_TO_PLAYER:
                if (o->state & SQUID_NUMBER_MASK) {
                    o->work32 = gSquidTurnHistory[o->state & SQUID_HISTORY_MASK];
                } else {
                    player = &gPlayer;
                    gSquidTurnHistory[o->state & SQUID_HISTORY_MASK] = o->work32 = ANGLE_TO_PLAYER(o, player);
                }
                if ((o->state & SQUID_HISTORY_MASK) < 0x1F) {
                    o->state++;
                } else {
                    o->state &= ~SQUID_HISTORY_MASK;
                }
                break;
            case SQUID_WAVE_LEADER_CIRCLES:
                if (o->state & SQUID_NUMBER_MASK) {
                    o->work32 = gSquidTurnHistory[o->state & SQUID_HISTORY_MASK];
                } else {
                    player = &gPlayer;
                    gSquidTurnHistory[o->state & SQUID_HISTORY_MASK] = o->work32 =
                        ((o->timer - ANGLE_TO_PLAYER(o, player)) & ANGLE_HALF) ? 8 : -8;
                }
                if ((o->state & SQUID_HISTORY_MASK) < 0x1F) {
                    o->state++;
                } else {
                    o->state &= ~SQUID_HISTORY_MASK;
                }
                break;
            case SQUID_WAVE_INDEPENDENT:
                player = &gPlayer;
                o->work32 = ((o->timer - ANGLE_TO_PLAYER(o, player)) & ANGLE_HALF) ? 8 : -8;
                break;
            }
        }
        o->work30 += 14;
        if (o->work30 >= 0x480) {
            o->work30 = 0;
        }
        if (o->work30 < 0x80) {
            o->animFrame = (o->work30 / 64) << 8;
            o->vx = o->vx * 15 / 16;
            o->vy = o->vy * 15 / 16;
        } else {
            if (o->work30 < 0x80 + 14) {
                SoundPlaySe(SE_SQUID_SWIM);
            }
            o->animFrame = kSquidSwimFrames[(o->work30 - 0x80) * 18 / 1024];
            if (o->work30 < 0x1C0) {
                swimX = ANGLE_VECTOR_X(o->timer) * 5 / 8;
                swimY = ANGLE_VECTOR_Y(o->timer) * 5 / 8;
                o->vx = swimX - (o->vx - swimX) / 16;
                o->vy = swimY - (o->vy - swimY) / 16;
                switch (wave) {
                case SQUID_WAVE_LEADER_TURNS_TO_PLAYER:
                    SQUID_TURN_TO_TARGET(o, side);
                    break;
                case SQUID_WAVE_LEADER_CIRCLES:
                case SQUID_WAVE_INDEPENDENT:
                    o->timer += o->work32;
                    break;
                }
            } else {
                speed = MathLength2D(o->vx, o->vy) - 2;
                if (speed < 0) {
                    speed = 0;
                }
                swimX = ANGLE_VECTOR_X(o->timer) * speed / 1024;
                swimY = ANGLE_VECTOR_Y(o->timer) * speed / 1024;
                o->vx += (swimX - o->vx) / 16;
                o->vy += (swimY - o->vy) / 16;
                switch (wave) {
                case SQUID_WAVE_LEADER_TURNS_TO_PLAYER:
                    SQUID_TURN_TO_TARGET(o, side);
                    break;
                case SQUID_WAVE_LEADER_CIRCLES:
                case SQUID_WAVE_INDEPENDENT:
                    o->timer += o->work32 * speed / 1024;
                    break;
                }
            }
        }
        o->x += o->vx;
        o->y += o->vy;
        break;
    }
    if (MapTestBox4(o->x >> 8, o->y >> 8)) {
        o->flags |= OBJ_NO_HOOK;
    } else {
        o->flags &= ~OBJ_NO_HOOK;
    }
}

/* The boards hang on the door, in the layer of DEPTH_BACK. */
void DoorBoardsDraw(Object *o) {
    SpriteDef *sprites;
    short x, y;

    sprites = &gSpriteDefs[o->def->spriteBase];
    x = (o->x >> 8) * (DEPTH_BACK + 0x20) / 64 - gDoorLayerScrollX[0] + SCREEN_WIDTH / 2;
    y = (o->y >> 8) * (DEPTH_BACK + 0x20) / 64 - gDoorLayerScrollY[0] + SCREEN_HEIGHT / 2;
    SpriteDraw(OtSlotCurrent(OT_MAP_BACK + 1), x, y, o->flags, &sprites[(o->animFrame >> 8) + 1]);
}

/* Rotated (timer) and scaled (work30); redder with each hit it has taken. */
void PufferfishDraw(Object *o) {
    SpriteDef *sprites;
    short x, y;
    POLY_FT4 *poly;
    short hits;
    int camY;

    sprites = &gSpriteDefs[o->def->spriteBase];
    x = OBJECT_SCREEN_X(o, gCameraCenterX[0]);
    y = OBJECT_SCREEN_Y(o, gCameraCenterY[0], camY);
    poly = SpriteDrawRotatedScaled(OtSlotCurrent(32), x, y, o->flags, &sprites[(o->animFrame >> 8) + 1],
        o->timer, o->work30);
    hits = 16 - (u8)((u_short)o->state >> 4);
#ifdef DREAMCAST
    if (poly == NULL) { /* outside the picture; the original writes to the address 0 */
        return;
    }
#endif
    SetShadeTex(poly, 0);
    poly->r0 = SPRITE_SHADE_NORMAL + hits;
    poly->g0 = SPRITE_SHADE_NORMAL - hits * 2;
    poly->b0 = SPRITE_SHADE_NORMAL - hits * 2;
}

/* Vertical speed with which the pufferfish floats up and down in place; it keeps 48
   pixels away from terrain above and below */
#define PUFFER_GET_FLOAT_SPEED(o, speed)                                 \
    speed = kSinTable[(gStageFrameCount << 3) & (ANGLE_MASK & ~7)] / 16; \
    if (MapTestPoint((o)->x >> 8, ((o)->y >> 8) - 48)) {                 \
        speed += 16;                                                     \
    }                                                                    \
    if (MapTestPoint((o)->x >> 8, ((o)->y >> 8) + 48)) {                 \
        speed -= 16;                                                     \
    }

/* On the line: the tension blows it up (work30: scale, to 1.5). work32: direction
   along the line away from the player, in which it flies off when the line lets go
   (PufferfishUpdateReleased). */
void PufferfishUpdateHooked(Object *o, Player *player) {
    int n; /* tension, then vertical speed */
    RopeNode *node;

    o->animFrame += 0x40;
    if (o->animFrame >= ANIM_FRAME(6)) {
        o->animFrame &= 0xFF;
    }
    o->timer = kSinTable[(gStageFrameCount << 3) & (ANGLE_MASK & ~7)] / 16;
    n = player->ropeLength - player->ropeRestLength;
    if (player->flags & PLAYER_ON_GROUND) {
        n >>= 2;
    }
    n -= 8;
    if (n < 0) {
        n = 0;
    }
    o->work30 += n * 4 - 4;
    if (o->work30 < PUFFER_SCALE_NORMAL) {
        o->work30 = PUFFER_SCALE_NORMAL;
    }
    if (o->work30 >= PUFFER_SCALE_NORMAL * 3 / 2) {
        o->work30 = PUFFER_SCALE_NORMAL * 3 / 2;
    }
    PUFFER_GET_FLOAT_SPEED(o, n);
    APPROACH(o->vy, n, 16);
    APPROACH(o->vx, 0, 16);
    ObjectMoveHookedNoPull(o, player);
    node = player->ropeNodeCount != 1 ? &player->ropeNodes[1] : &player->ropeNodes[0];
    o->work32 = MathAtan2(node[0].x - node[1].x, node[0].y - node[1].y);
    o->state |= PUFFER_ON_LINE;
}

/* The pufferfish hit terrain: takes one hit off. Returns 1 for the last one: it gives its
   points, counts as defeated and flies off (PUFFER_DEFEATED, 180 frames). */
short PufferfishTakeHit(Object *o) {
    short angle;

    SoundPlaySe(SE_PUFFER_BOUNCE);
    if ((o->state & PUFFER_HITS_MASK) == 0) {
        return 0;
    }
    o->state -= PUFFER_HIT;
    if ((o->state & PUFFER_HITS_MASK) != 0) {
        return 0;
    }
    PlayerAddScore(&gPlayer, o->def->score);
    o->work32 = 180;
    gBossDefeated++;
    o->state |= PUFFER_DEFEATED;
    angle = MathAtan2(o->vx, o->vy);
    o->vx = ANGLE_VECTOR_X(angle) * 2;
    o->vy = ANGLE_VECTOR_Y(angle) * 2;
    SoundPlaySe(SE_PUFFER_LAUNCH);
    o->flags |= OBJ_NO_HOOK | OBJ_NO_TOUCH;
    return 1;
}

/* Bounces off the terrain, off a line 16 pixels above the map and off the water surface
   (from above); hit: result of the move. Sets `bounced` to 1. */
#define PUFFER_BOUNCE(o, hit, bounced)                                                      \
    if (((o)->y < -PIXELS(16) && (o)->vy < 0)                                               \
        || (PIXELS(gWaterLevel) < (o)->y && (o)->vy > 0)) {                                 \
        bounced = 1;                                                                        \
        (o)->vy = -(o)->vy;                                                                 \
    } else if (hit & (HIT_FLOOR | HIT_CEILING)) {                                           \
        bounced = 1;                                                                        \
        (o)->vy = -(o)->vy;                                                                 \
    }                                                                                       \
    if (hit & HIT_WALLS) {                                                                  \
        bounced = 1;                                                                        \
        (o)->vx = -(o)->vx;                                                                 \
    }

/* updateStunned, after the line let go: a pufferfish that was blown up enough flies off and
   shrinks, and takes a hit at each bounce; otherwise it goes on as before. */
void PufferfishUpdateReleased(Object *o) {
    short bounced;
    int hit;
    short speed;

    if (o->state & PUFFER_ON_LINE) {
        /* first frame */
        speed = o->work30 >> 3;
        if (speed >= 0x220) {
            o->vx = ANGLE_VECTOR_X(o->work32) * speed >> 8;
            o->vy = ANGLE_VECTOR_Y(o->work32) * speed >> 8;
            SoundPlaySe(SE_PUFFER_LAUNCH);
            o->work32 = 180;
            o->state = (o->state & (~(PUFFER_ON_LINE | PUFFER_ACTION_MASK))) | PUFFER_AIM;
        } else {
            o->hookState = 0;
            if (!(o->flags & OBJ_NO_UPDATE)) {
                o->def->update(o);
            }
            o->work32 = -1;
            o->state &= ~(PUFFER_ON_LINE | PUFFER_ACTION_MASK);
        }
    }
    o->work30 -= 8;
    if (o->work30 < PUFFER_SCALE_NORMAL / 4) {
        o->work30 = PUFFER_SCALE_NORMAL / 4;
        if (o->hookState >= 5) {
            o->hookState -= 2;
        }
    }
    o->vx = o->vx * 127 / 128;
    o->vy = o->vy * 127 / 128;
    hit = CollideMove16x32((Player *)o);
    if (hit & HIT_STUCK) {
        ObjectKill(o);
        return;
    }
    bounced = 0;
    PUFFER_BOUNCE(o, hit, bounced);
    if (bounced) {
        if (o->vx >= -0x40 && o->vx < 0x40) {
            if (o->vx < 0) {
                o->flags ^= OBJ_FACING_LEFT;
            } else {
                o->flags &= ~OBJ_FACING_LEFT;
            }
        }
        if (PufferfishTakeHit(o)) {
            o->hookState = 0;
        }
    }
}

/* Turns the pufferfish upright by `step`: the same as PufferfishTurnUpright */
#define PUFFER_TURN_UPRIGHT(o, step)          \
    if ((o)->timer != 0) {                    \
        if ((o)->timer & ANGLE_HALF) {        \
            (o)->timer += (step);             \
            if (!((o)->timer & ANGLE_HALF)) { \
                (o)->timer = 0;               \
            }                                 \
        } else {                              \
            (o)->timer -= (step);             \
            if ((o)->timer & ANGLE_HALF) {    \
                (o)->timer = 0;               \
            }                                 \
        }                                     \
    }

/* PufferfishRestoreScale with 8 per frame */
#define PUFFER_RESTORE_SCALE(o)                        \
    if ((o)->work30 != 0) {                            \
        APPROACH((o)->work30, PUFFER_SCALE_NORMAL, 8); \
    }

/* Next picture: the same as PufferfishAnimate */
#define PUFFER_ANIMATE(o, step)                      \
    (o)->animFrame += (step);                        \
    if ((o)->animFrame >= ANIM_FRAME(6)) {           \
        (o)->animFrame &= 0xFF;                      \
    }

/* Pufferfish, not hooked. Drifts forward; at a wall it turns, or pauses and then rises and
   sinks for 6 seconds. After a launch by the line (PUFFER_AIM) it turns to the player and rams him.
   timer: rotation; work30: scale; work32: frames left in the action. Returns 1 when it ends. */
short PufferfishUpdateStates(Object *o) {
    int speed;
    int hit;
    int vy;
    int nextAction; /* only assigned: needed for the code of the original, like `flags` in PUFFER_AIM */
    short n; /* angle, or whether it bounced */
    Player *player;

    if ((o->state & PUFFER_ACTION_MASK) == PUFFER_DEFEATED) {
        /* flies in circles and shrinks */
        o->timer = n = o->timer + 0x40;
        o->vx -= ANGLE_VECTOR_X(n) >> 4;
        o->vy -= ANGLE_VECTOR_Y(n) >> 4;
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
    switch (o->state & PUFFER_ACTION_MASK) {
    case PUFFER_DRIFT:
        PUFFER_ANIMATE(o, 0x40);
        PUFFER_TURN_UPRIGHT(o, 4);
        PUFFER_RESTORE_SCALE(o);
        PUFFER_GET_FLOAT_SPEED(o, speed);
        APPROACH(o->vy, speed, 16);
        speed = 0x80;
        if (o->flags & OBJ_FACING_LEFT) {
            speed = -0x80;
        }
        APPROACH(o->vx, speed, 16);
        hit = ObjectMoveBox16x32(o);
        if (hit & HIT_STUCK) {
            return 1;
        }
        if (hit & HIT_WALLS) {
            o->vx = 0;
        }
        /* a wall 64 pixels ahead counts too */
        if (o->flags & OBJ_FACING_LEFT) {
            if (MapTestPoint((o->x >> 8) - 64, o->y >> 8)) {
                hit |= HIT_WALL_LEFT;
            }
        } else {
            if (MapTestPoint((o->x >> 8) + 64, o->y >> 8)) {
                hit |= HIT_WALL_RIGHT;
            }
        }
        if (o->work32 != 0) {
            o->work32--;
        }
        if (!(hit & HIT_WALLS)) {
            return 0;
        }
        if (o->work32 != 0) {
            o->work32 = 0;
            o->flags ^= OBJ_FACING_LEFT;
        } else {
            hit = ObjectRandom();
            o->work32 = 60;
            o->state = (o->state & (~(PUFFER_SINKS | PUFFER_ACTION_MASK)))
                | (nextAction = (hit & PUFFER_SINKS) | PUFFER_PAUSE); /* random direction for PUFFER_RISE_SINK */
        }
        break;
    case PUFFER_PAUSE:
        PUFFER_ANIMATE(o, 0x40);
        PUFFER_TURN_UPRIGHT(o, 4);
        PUFFER_RESTORE_SCALE(o);
        PUFFER_GET_FLOAT_SPEED(o, speed);
        APPROACH(o->vy, speed, 16);
        vy = o->vy;
        if (vy >= speed) {
            o->vy = vy - 4;
            if (o->vy < speed) {
                o->vy = speed;
            }
        } else {
            o->vy = vy + 4;
            if (o->vy >= speed) {
                o->vy = speed;
            }
        }
        if (ObjectMoveBox16x32(o) & HIT_STUCK) {
            return 1;
        }
        if (--o->work32 < 0) {
            o->work32 = 360;
            o->state++;
        }
        break;
    case PUFFER_RISE_SINK:
        PUFFER_ANIMATE(o, 0x40);
        PUFFER_TURN_UPRIGHT(o, 4);
        PUFFER_RESTORE_SCALE(o);
        speed = -0x80;
        if (o->state & PUFFER_SINKS) {
            speed = 0x80;
        }
        APPROACH(o->vy, speed, 4);
        APPROACH(o->vx, 0, 8);
        hit = ObjectMoveBox16x32(o);
        if (hit & HIT_STUCK) {
            return 1;
        }
        if (hit & HIT_WALLS) {
            o->vx = 0;
        }
        if (o->state & PUFFER_SINKS) {
            if (PIXELS(gWaterLevel) < o->y || MapTestPoint(o->x >> 8, (o->y >> 8) + 48) || (hit & HIT_FLOOR)) {
                o->state &= ~PUFFER_SINKS;
            }
        } else {
            if (o->y < -PIXELS(16) || MapTestPoint(o->x >> 8, (o->y >> 8) - 48) || (hit & HIT_CEILING)) {
                o->state |= PUFFER_SINKS;
            }
        }
        if (--o->work32 < 0) {
            o->work32 = 60;
            o->state &= ~PUFFER_ACTION_MASK;
        }
        break;
    case PUFFER_AIM:
        PUFFER_ANIMATE(o, 0x80);
        if (o->work32 > 60) {
            PUFFER_TURN_UPRIGHT(o, 6);
            PUFFER_RESTORE_SCALE(o);
        } else {
            /* turns its front to the player, 8 per frame */
            player = &gPlayer;
            n = ANGLE_TO_PLAYER(o, player);
            if (o->work32 == 60) {
                int flags = (o->flags & (0xFFFF & ~OBJ_FACING_LEFT)) | ((u_short)n >> 9 & OBJ_FACING_LEFT);

                o->flags = flags;
            }
            n = n + ((o->flags & OBJ_FACING_LEFT) ? ANGLE_QUARTER : -ANGLE_QUARTER);
            if (o->timer != n) {
                if ((o->timer - n) & ANGLE_HALF) {
                    o->timer += 8;
                    if (!((o->timer - n) & ANGLE_HALF)) {
                        o->timer = n;
                    }
                } else {
                    o->timer -= 8;
                    if ((o->timer - n) & ANGLE_HALF) {
                        o->timer = n;
                    }
                }
            }
        }
        PUFFER_GET_FLOAT_SPEED(o, speed);
        APPROACH(o->vy, speed, 16);
        APPROACH(o->vx, 0, 8);
        if (ObjectMoveBox16x32(o) & HIT_STUCK) {
            return 1;
        }
        if (--o->work32 != 0) {
            return 0;
        }
        o->work32 = 240;
        o->state++;
        n = o->timer + ((o->flags & OBJ_FACING_LEFT) ? -ANGLE_QUARTER : ANGLE_QUARTER);
        o->vx = ANGLE_VECTOR_X(n) * 2;
        o->vy = ANGLE_VECTOR_Y(n) * 2;
        break;
    case PUFFER_RAM:
        PUFFER_ANIMATE(o, 0x80);
        if (o->work32 >= 60) {
            o->vx = o->vx * 127 / 128;
            o->vy = o->vy * 127 / 128;
        } else {
            PUFFER_TURN_UPRIGHT(o, 6);
            PUFFER_RESTORE_SCALE(o);
            o->vx = o->vx * 7 / 8;
            o->vy = o->vy * 7 / 8;
        }
        hit = CollideMove16x32((Player *)o);
        if (hit & HIT_STUCK) {
            return 1;
        }
        n = 0;
        PUFFER_BOUNCE(o, hit, n);
        if (n) {
            /* only the first bounce is a hit */
            if (o->work32 > 60) {
                o->work32 = 60;
                if (PufferfishTakeHit(o)) {
                    return 0;
                }
            }
        }
        if (--o->work32 != 0) {
            return 0;
        }
        o->work32 = -1;
        o->state &= ~PUFFER_ACTION_MASK;
        break;
    }
    return 0;
}

/* The tadpole comes from 64 pixels above its marker. */
int TadpoleInit(Object *o, short from) {
    if (from == SPAWN_FROM_MAP) {
        ObjectDefMarkNeeded(o->type + 1);
        o->timer = 90;
        o->y -= PIXELS(64);
    }
    return 0;
}

void TadpoleUpdateSingle(Object *o) {
    TadpoleUpdateCommon(o, 0);
}

void TadpoleUpdatePair(Object *o) {
    TadpoleUpdateCommon(o, 1);
}

/* An egg that flies out of the tadpole. */
int FrogInit(Object *o) {
    short speed = (ObjectRandom() & 0xFF) + 0x10;
    int vx;

    if (o->flags & OBJ_FACING_LEFT) {
        vx = -speed;
    } else {
        vx = speed;
    }
    o->vx = vx;
    o->state = FROG_EGG + 0x14;
    return 0;
}
