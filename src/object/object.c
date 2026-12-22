/* Objects: update loop with the contact test against the player, and the common
   drawing of an object with the stars of a stunned one. */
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

/* Defined here: reached through $gp */
short gDrawBufferIndex;
short gMapPixelHeight;
SpriteDef *gStunStarSprites;

/* Scalars, declared as arrays: the address must not count as small data */
extern short gCameraCenterY[];
extern short gPlayerCatchProgress[];

SPRT *SpriteDrawShaded(void *ot, short x, short y, short shade, SpriteDef *sprite);

/* Draws three stars that circle over a stunned or hooked object (or the player).
   offsetY: centre of the circle relative to y, nothing is drawn unless it is negative.
   stunTimer: sets the radius, which grows while an object gets hooked (negative values)
   and shrinks at the end of the stun. */
void ObjectDrawStunStars(Object *o, short offsetY, short stunTimer) {
    short angle, sprite, i;
    short dx, depth, x, y;
    short radius;

    if (offsetY < 0) {
        /* both branches limit the radius: needed for the code of the original */
        if (stunTimer < 0) {
            radius = -(stunTimer << 1);
            if (radius >= 0x18) {
                radius = 0x18;
            }
        } else {
            radius = stunTimer;
            if (radius >= 0x18) {
                radius = 0x18;
            }
        }
        angle = (gStageFrameCount << 3) + ((o - gObjects) << 5);
        sprite = (short)(gStageFrameCount >> 1) % 6;
        for (i = 0; i < 3; i++) {
            dx = ANGLE_VECTOR_X(angle) * radius / 1024;
            depth = ANGLE_VECTOR_Y(angle) * radius / 8192;
            x = ((o->x >> 8) + dx - gCameraCenterX[0]) * (depth + 60) / 64 + SCREEN_WIDTH / 2;
            y = ((o->y >> 8) + offsetY - gCameraCenterY[0]) * (depth + 60) / 64 + SCREEN_HEIGHT / 2;
            SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[33 + depth], x, y,
                (depth << 4) + SPRITE_SHADE_NORMAL, &gStunStarSprites[sprite]);
            sprite += 3;
            while (sprite >= 6) {
                sprite -= 6;
            }
            angle += ANGLE_FULL / 3;
        }
    }
}

/* Draws an object in entry otIndex of the ordering table: the current picture of its
   animation or, while it is hooked or stunned, the stunned picture with stars. That
   one blinks in the last 0x40 frames of the stun and is pinched while the object is caught. */
void ObjectDraw(Object *o, short otIndex) {
    SpriteDef *sprites;
    short x, y;
    int camY;

    sprites = &gSpriteDefs[o->def->spriteBase];
    x = OBJECT_SCREEN_X(o, gCameraCenterX[0]);
    y = OBJECT_SCREEN_Y(o, gCameraCenterY[0], camY);
    if (o->hookState != 0 && o->def->stunStarY != OBJ_STARS_NORMAL_PICTURE) {
        if (o->def->stunStarY != OBJ_STARS_NONE) {
            ObjectDrawStunStars(o, o->def->stunStarY, o->hookState);
        }
        /* unsigned: negative (hooked) states do not blink */
        if ((u_short)o->hookState >= 0x40 || (o->hookState & 8)) {
            if (o->hookState != HOOK_STATE_CAUGHT) {
                SpriteDraw(&gOrderingTables[gDrawBufferIndex].ot[otIndex], x, y, o->flags, sprites);
            } else {
                SpriteDrawPinched(&gOrderingTables[gDrawBufferIndex].ot[33], x, y, o->flags, sprites,
                    gPlayerCatchProgress[0] >> 5, SPRITE_SCALE_ONE);
            }
        }
    } else {
        SpriteDraw(&gOrderingTables[gDrawBufferIndex].ot[otIndex], x, y, o->flags, &sprites[(o->animFrame >> 8) + 1]);
    }
}

/* The same as ObjectDraw for a sprite that is not mirrored. */
void ObjectDrawUnmirrored(Object *o, short otIndex) {
    SpriteDef *sprites;
    short x, y;
    int camY;

    sprites = &gSpriteDefs[o->def->spriteBase];
    x = OBJECT_SCREEN_X(o, gCameraCenterX[0]);
    y = OBJECT_SCREEN_Y(o, gCameraCenterY[0], camY);
    if (o->hookState != 0 && o->def->stunStarY != OBJ_STARS_NORMAL_PICTURE) {
        if (o->def->stunStarY != OBJ_STARS_NONE) {
            ObjectDrawStunStars(o, o->def->stunStarY, o->hookState);
        }
        if ((u_short)o->hookState >= 0x40 || (o->hookState & 8)) {
            if (o->hookState != HOOK_STATE_CAUGHT) {
                SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[otIndex], x, y, SPRITE_SHADE_NORMAL,
                    sprites);
            } else {
                short pinch = gPlayerCatchProgress[0] >> 5;

                SpriteDrawPinched(&gOrderingTables[gDrawBufferIndex].ot[33], x, y, 0, sprites, pinch,
                    SPRITE_SCALE_ONE);
            }
        }
    } else {
        SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[otIndex], x, y, SPRITE_SHADE_NORMAL,
            &sprites[(o->animFrame >> 8) + 1]);
    }
}

/* Frees the slot of an object that ended or fell below the map. The line is meant to let go of it, but the
   test never matches (see ROPE_TARGET_OBJECT). The same as ObjectRemove. */
static inline void ObjectRemoveInline(Object *o) {
    Player *player = &gPlayer;

    if ((player->hookTarget & 0xF000) == ROPE_TARGET_OBJECT && o == &gObjects[player->hookTarget]) {
        player->ropeState &= ~(ROPE_HOOKED | ROPE_FLYING);
    }
    if (o->hookState != 0) {
        SoundPlaySe(SE_STUN_STOP);
    }
    o->flags = 0;
    EnemyLoadRemove(o);
}

/* One frame of all objects: the callback for the hook state, splash at the water
   surface, removal below the map and contact with the player. Contact calls touchPlayer;
   an object on the line is caught instead, once the line has no bend.
   The loop ends when an object is removed: the ones after it miss this frame. */
void ObjectUpdateAll(void) {
    short i;
    Object *o;
    Player *player;
    int oldY;
    short hookState;
    short w, h;

    PerchUpdatePlayerPoints();
    for (i = 0; i < OBJECT_MAX; i++) {
        if (!(gObjects[i].flags & OBJ_ACTIVE)) {
            continue;
        }
        o = &gObjects[i];
        oldY = o->y;
        if (o->hookState != 0) {
            if (o->hookState >= 0) {
                if (--o->hookState == 0) {
                    SoundPlaySe(SE_STUN_STOP);
                }
                o->def->updateStunned(o);
            } else if (o->hookState == HOOK_STATE_CAUGHT) {
                o->def->updateCaught(o, &gPlayer);
                goto moved;
            } else {
                if (o->hookState > HOOK_STATE_HELD) {
                    if (--o->hookState == HOOK_STATE_HELD && !(o->flags & OBJ_NO_CATCH)
                        && (u_short)o->def->stunStarY > OBJ_STARS_NORMAL_PICTURE) {
                        SoundPlaySe(SE_STUN);
                    }
                }
                /* the lure moves to the centre of the object */
                player = &gPlayer;
                if (player->hookOffsetX != 0) {
                    if (player->hookOffsetX >= 0) {
                        player->hookOffsetX--;
                    } else {
                        player->hookOffsetX++;
                    }
                }
                if (player->hookOffsetY != 0) {
                    if (player->hookOffsetY >= 0) {
                        player->hookOffsetY--;
                    } else {
                        player->hookOffsetY++;
                    }
                }
                player->hookPullScale = 0x800;
                o->def->updateHooked(o, player);
            }
        } else if (!(o->flags & OBJ_NO_UPDATE)) {
            o->def->update(o);
        }
        ObjectSplashByDef(o, oldY);
    moved:
        if (!(o->flags & OBJ_ACTIVE)) {
            ObjectRemoveInline(o);
            return;
        }
        o->pixelX = (o->x >> 8) - (o->flags & OBJ_FACING_LEFT);
        o->pixelY = o->y >> 8;
        if (o->pixelY >= gMapPixelHeight + SCREEN_HEIGHT) {
            ObjectRemoveInline(o);
            return;
        }
        /* Contact with the player. A block that is left with break: with nested ifs or
           continue the code differs from the original. */
        do {
            hookState = o->hookState;
            if (hookState > 0) {
                break;
            }
            player = &gPlayer;
            if (hookState < 0 && (player->ropeNodeCount != 1 || player->catchProgress != 0)) {
                break;
            }
            w = o->halfWidth + player->halfWidth;
            h = o->halfHeight + player->halfHeight;
            if ((u_short)(w + (o->pixelX - player->pixelX)) > w * 2) {
                break;
            }
            if ((u_short)(h + (o->pixelY + o->boxOffsetY - (player->pixelY + player->boxOffsetY))) > h * 2) {
                break;
            }
            if (hookState == 0 || (o->flags & OBJ_NO_CATCH)) {
                if (!(o->flags & OBJ_NO_TOUCH)) {
                    o->def->touchPlayer(o, player);
                }
            } else {
                player->catchProgress = 0x200;
                o->hookState = HOOK_STATE_CAUGHT;
                o->flags |= OBJ_NO_HOOK;
                player->ropeState &= ~ROPE_OUT;
                SoundPlaySe(SE_CATCH);
            }
        } while (0);
    }
}
