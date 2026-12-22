#include "common.h"
#include "game/enemy.h"
#include "game/gimmick.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"

extern short gDoorTiles[];

short gMapPixelHeight;
u8 *gMapShapes;
u8 *gMapAttrs;
short gMapWidth;

short MathAtan2(int dx, int dy);

void FrogUpdateStunned(Object *o) {
    int d;

    if ((o->y >> 8) >= gWaterLevel) {
        d = o->y - (gWaterLevel << 8) - 0x1800;
        if (d >= 0x800) {
            d = 0x800;
        }
        if (d < -0x1000) {
            d = -0x1000;
        }
        o->vy -= d >> 6;
        if (o->vy < -0x200) {
            o->vy = -0x200;
        }
        if (o->vy > 0x200) {
            o->vy = 0x200;
        }
        o->vy -= 0x48;
    }
    ObjectUpdateStunned(o);
}

int ExitLadderInit(Object *o) {
    short i;
    short row;
    short idx;

    idx = ((unsigned short)gMapWidth) * ((o->y >> 11) + 1) + (o->x >> 11) - 1;
    row = (o->y >> 11) + 1;
    for (i = 0; ; i++, idx += ((unsigned short)gMapWidth)) {
        if (!(gMapShapes[idx] | gMapShapes[idx + 1])) {
            if (gMapAttrs[idx] != 3 || gMapAttrs[idx + 1] != 0) {
                break;
            }
        }
        if (row + i >= gMapPixelHeight) {
            break;
        }
    }
    o->work30 = (i + 1) << 3;
    o->state = 0;
    return 0;
}

int LeggedBarrelInit(Object *o) {
    Object *n;

    o->state = -2;
    o->timer = 1;
    ObjectDefMarkNeeded(o->type + 1);
    ObjectDefMarkNeeded(9);
    o->flags |= 0x8000;
    n = ObjectSpawn(o->x, o->y, o->type + 1, o->flags & 3, 3);
    if (n) {
        n->state = o - gObjects;
    }
    o->flags &= 0x7FFF;
    o->y -= 0x600;
    return 0;
}

void LeggedBarrelUpdate(Object *o) {
    LeggedBarrelRunScript(o);
    if (ObjectMoveAndLand(o)) {
        ObjectKill(o);
    }
}

int BarrelHookTargetInit(void) {
    return 0;
}

void BarrelHookTargetUpdateHooked(Object *o, int a) {
    Object *p = &gObjects[o->state];

    if (!(p->flags & 0x8000)) {
        ObjectVanish(o);
    } else {
        o->vx = p->x - o->x;
        o->vy = p->y + kBarrelHookTargetOffsetY[p->animFrame >> 8] - o->y;
    }
    ObjectMoveHookedNoPull(o, a);
}

void BarrelHookTargetUpdate(Object *o) {
    Object *p = &gObjects[o->state];

    if (!(p->flags & 0x8000)) {
        ObjectVanish(o);
    } else {
        o->vx = p->x - o->x;
        o->vy = p->y + kBarrelHookTargetOffsetY[p->animFrame >> 8] - o->y;
    }
    ObjectMoveAndLand(o);
}

int SquidSwarmInit(Object *o) {
    ObjectDefMarkNeeded(o->type + 1);
    o->state = -0x1000;
    o->timer = 0x78;
    o->work30 = -1;
    return 0;
}

int SquidInit(Object *o, short arg) {
    if (arg == 1) {
        o->timer = MathAtan2((gPlayer.x - o->x) >> 8, (gPlayer.y - o->y) >> 8);
    }
    return 0;
}

void SquidUpdateStunned(Object *o) {
    if (o->hookState >= 0x1F) {
        o->hookState = 0x1E;
    }
    if (o->hookState) {
        ObjectUpdateStunned(o);
    } else {
        o->animFrame = 0;
        o->work30 = 0;
        o->state = (o->state & 0xFFF) | 0x2000;
    }
}

int DoorBoardsInit(Object *o) {
    o->y -= 0x800;
    return 0;
}

void DoorBoardsUpdate(Object *o) {
    short idx;

    if (gBossDefeated) {
        idx = (o->y >> 11) * (short)((unsigned short)gMapWidth) + (o->x >> 11) - 1;
        gMapAttrs[idx] = 2;
        gMapAttrs[idx + 1] = 0;
        gDoorTiles[0] = idx;
        SoundPlaySe(0x1C);
        ObjectKill(o);
    }
}

int PufferfishInit(Object *o) {
    o->state = 0x100;
    o->work30 = 0x1000;
    o->timer = 0;
    return 0;
}

void PufferfishUpdate(Object *o) {
    if (PufferfishUpdateStates(o)) {
        ObjectKill(o);
    }
}

/* `x -= dx; col = x;` keeps the int arithmetic (and dx's sign extension)
 * in the arms; a plain `col = x - dx` is narrowed to short by fold. Short col
 * is then reused as the loop counter. The local `w` and the goto give the
 * returns. */
int ObjectNoGroundAhead(Object *o, short dx) {
    int x;
    short col;
    u16 w;
    short idx;

    x = o->x >> 11;
    if (o->flags & 1) {
        x -= dx;
        col = x;
    } else {
        x += dx;
        col = x;
    }
    w = ((unsigned short)gMapWidth);
    if ((u16)col < w) {
        idx = col + ((o->y >> 11) + 8) * (short)w;
        for (col = 0; col < 8; col++) {
            if (gMapShapes[idx]) {
                break;
            }
            idx -= w;
        }
        if (col < 8) {
            goto found;
        }
    }
    return 1;
found:
    return 0;
}

void ObjectApproachVelX(Object *o, short lim, short d) {
    if (o->vx >= lim) {
        o->vx -= d;
        if (o->vx < lim) {
            o->vx = lim;
        }
    } else {
        o->vx += d;
        if (o->vx >= lim) {
            o->vx = lim;
        }
    }
}

/* only diff: load-delay nop lands before label (gas) vs after label (ASPSX) */
void LeggedBarrelAnimateWalk(Object *o) {
    if (o->vx > 0) {
        o->flags &= ~1;
    }
    if (o->vx < 0) {
        o->flags |= 1;
    }
    o->animFrame += 0x30;
    if (o->animFrame < 0x900) {
        o->animFrame = (o->animFrame & 0xFF) | 0xE00;
    }
    if (o->animFrame >= 0xF00) {
        o->animFrame = (o->animFrame & 0xFF) | 0x900;
    }
}

void BarrelHookTargetFollow(Object *o) {
    Object *p = &gObjects[o->state];

    if (!(p->flags & 0x8000)) {
        ObjectVanish(o);
    } else {
        o->vx = p->x - o->x;
        o->vy = p->y + kBarrelHookTargetOffsetY[p->animFrame >> 8] - o->y;
    }
}

void SquidTurnToTarget(Object *o, short step) {
    short d;

    if (o->work32 != o->timer) {
        d = (o->work32 - o->timer) & 0x200;
        if (d) {
            o->timer -= step;
        } else {
            o->timer += step;
        }
        if ((d ^ (o->work32 - o->timer)) & 0x200) {
            o->timer = o->work32;
        }
    }
}

void PufferfishAnimate(Object *o, short a) {
    o->animFrame += a;
    if (o->animFrame >= 0x600) {
        o->animFrame &= 0xFF;
    }
}

void PufferfishTurnUpright(Object *o, short a) {
    if (o->timer) {
        if (o->timer & 0x200) {
            o->timer += a;
            if (!(o->timer & 0x200)) {
                o->timer = 0;
            }
        } else {
            o->timer -= a;
            if (o->timer & 0x200) {
                o->timer = 0;
            }
        }
    }
}

void PufferfishRestoreScale(Object *o, short a) {
    if (o->work30) {
        if (o->work30 >= 0x1000) {
            o->work30 -= a;
            if (o->work30 < 0x1000) {
                o->work30 = 0x1000;
            }
        } else {
            o->work30 += a;
            if (o->work30 >= 0x1000) {
                o->work30 = 0x1000;
            }
        }
    }
}
