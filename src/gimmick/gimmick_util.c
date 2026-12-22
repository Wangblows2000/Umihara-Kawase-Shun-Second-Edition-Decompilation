#include "common.h"
#include "game/collision.h"
#include "game/gimmick.h"
#include "game/map.h"
#include "game/player.h"
#include "game/sprite.h"

unsigned char *gMapShapes;
unsigned char *gMapAttrs;

short gMapWidth;
short gMapHeight;

short gWaterPhase;
int *gTrapFile;

short GimmickLoadSprite(short *tbl, short i)
{
    if (i != 0 && tbl[i] == -1) {
        tbl[i] = SpriteSetLoad((char *)gTrapFile + gTrapFile[i]);
    }
    return tbl[i];
}

short MapClearAttrRunDown(short x, short y, short v)
{
    short n;

    x += y * gMapWidth;
    for (n = 0; y + n < gMapHeight; n++) {
        if (gMapShapes[x] != 0) {
            break;
        }
        if (gMapAttrs[x] != v) {
            break;
        }
        gMapAttrs[x] = 0;
        x += gMapWidth;
    }
    return n;
}

short MapClearAttrRunRight(short x, short y, short v)
{
    short n;
    short idx = x + gMapWidth * y;

    for (n = 0; x + n < gMapWidth; n++) {
        if (gMapShapes[idx] != 0) {
            break;
        }
        if (gMapAttrs[idx] != v) {
            break;
        }
        gMapAttrs[idx] = 0;
        idx++;
    }
    return n;
}

short LightDot3(short a, short b, short c)
{
    short r = -(a * 373 + b * 748 + c * 592) / 1024;

    if (r < 0) {
        r = 0;
    }
    return r;
}

short LightDot2(short a, short b)
{
    short r = -(a * 373 + b * 592) / 1024;

    if (r < 0) {
        r = 0;
    }
    return r;
}

void TallLiftClearTiles(short x, short y, short n)
{
    short i;
    short idx;
    unsigned char *p;
    unsigned char *q;

    y >>= 3;
    idx = x + gMapWidth * y;
    p = gMapShapes + idx;
    q = gMapAttrs + idx;
    for (i = 0; i < 7; i++) {
        if (y >= n) {
            break;
        }
        if (y >= 0) {
            p[0] = p[1] = p[2] = 0;
            q[0] = q[1] = q[2] = 0;
        }
        y++;
        p += gMapWidth;
        q += gMapWidth;
    }
}

int PlayerIsCrushed(int unused, BoxBody *o)
{
    BoxBody tmp;

    if (((u16)o->flags) & 0x2000) {
        return 0;
    }
    tmp = *o;
    return CollideMove16x32(&tmp) & 1;
}

short PistonStep(Piston *p)
{
    short d = 0;
    short old;
    short step;

    p->speedAccum += p->speed;
    if (p->speedAccum & 0xFF00) {
        step = p->speedAccum >> 8;
        old = p->pos;
        p->speedAccum &= 0xFF;
        if (p->pauseTimer) {
            p->pauseTimer--;
        } else {
            p->pos += step;
            if (p->pos < 0) {
                p->pos = 0;
                p->speed = -p->speed;
                p->pauseTimer = p->pauseRetracted;
            }
            if (p->pos >= p->stroke) {
                p->pos = p->stroke - 1;
                p->speed = -p->speed;
                p->pauseTimer = p->pauseExtended;
            }
            d = p->pos - old;
        }
    }
    return d;
}

short PegGetHeight(short a, short b)
{
    short r = a;

    if (a < b) {
        if (a >= 16) {
            r = 16;
        }
        return r;
    }
    r = 16 - (a - b);
    if (r < 0) {
        r = 0;
    }
    return r;
}

void WaterAdvance(void)
{
    gWaterPhase++;
}

