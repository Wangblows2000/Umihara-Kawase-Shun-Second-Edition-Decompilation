#include "common.h"

typedef struct Obj {
    /* 0x00 */ short flags;
    /* 0x02 */ u16 unk2;
    /* 0x04 */ int x;
    /* 0x08 */ int y;
    /* 0x0C */ int vx;
    /* 0x10 */ int vy;
    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
    /* 0x1C */ short unk1C;
    /* 0x1E */ short unk1E;
    /* 0x20 */ short unk20;
    /* 0x22 */ short unk22;
    /* 0x24 */ short unk24;
    /* 0x26 */ short unk26;
    /* 0x28 */ short unk28;
    /* 0x2A */ short unk2A;
    /* 0x2C */ short unk2C;
    /* 0x2E */ short unk2E;
    /* 0x30 */ short unk30;
    /* 0x32 */ short unk32;
} Obj; /* size 0x34 */

extern short D_8007F41C;
extern short D_8007F3F4;
extern short D_8007F398[];
extern Obj D_800A4940[];
extern int D_80069618[];
extern Obj D_80081430[];
extern u16 D_800A8050[8][8];
extern u16 D_800A80D0[8][8];

short D_8007F30C;
u8 *D_8007F310;
u8 *D_8007F318;
u16 D_8007F388;
short D_8007F400;

void func_80026F34(Obj *o);
void func_80026A04(short a);
Obj *func_80025FCC(int x, int y, short type, int dir, int e);
void func_8002C0F8(Obj *o);
short func_80027548(Obj *o);
void func_80027640(Obj *o);
void func_800275F8(Obj *o);
void func_80026FB8(Obj *o, int a);
short func_80022D34(int dx, int dy);
void func_8003AD78(short id);
short func_8002E224(Obj *o);
void func_8005317C(RECT *r, void *p);
int func_8005311C(RECT *r, void *p);
void func_80052E70(int a);

void func_8002F20C(Obj *o) {
    int d;

    if ((o->y >> 8) >= D_8007F41C) {
        d = o->y - (D_8007F41C << 8) - 0x1800;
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
    func_80026F34(o);
}

int func_8002F2B8(Obj *o) {
    short i;
    short row;
    short idx;

    idx = D_8007F388 * ((o->y >> 11) + 1) + (o->x >> 11) - 1;
    row = (o->y >> 11) + 1;
    for (i = 0; ; i++, idx += D_8007F388) {
        if (!(D_8007F310[idx] | D_8007F310[idx + 1])) {
            if (D_8007F318[idx] != 3 || D_8007F318[idx + 1] != 0) {
                break;
            }
        }
        if (row + i >= D_8007F30C) {
            break;
        }
    }
    o->unk30 = (i + 1) << 3;
    o->unk2C = 0;
    return 0;
}

int func_8002F37C(Obj *o) {
    Obj *n;

    o->unk2C = -2;
    o->unk2E = 1;
    func_80026A04(o->unk22 + 1);
    func_80026A04(9);
    o->flags |= 0x8000;
    n = func_80025FCC(o->x, o->y, o->unk22 + 1, o->flags & 3, 3);
    if (n) {
        n->unk2C = o - D_800A4940;
    }
    o->flags &= 0x7FFF;
    o->y -= 0x600;
    return 0;
}

void func_8002F448(Obj *o) {
    func_8002C0F8(o);
    if (func_80027548(o)) {
        func_80027640(o);
    }
}

int func_8002F488(void) {
    return 0;
}

void func_8002F490(Obj *o, int a) {
    Obj *p = &D_800A4940[o->unk2C];

    if (!(p->flags & 0x8000)) {
        func_800275F8(o);
    } else {
        o->vx = p->x - o->x;
        o->vy = p->y + D_80069618[p->unk1C >> 8] - o->y;
    }
    func_80026FB8(o, a);
}

void func_8002F558(Obj *o) {
    Obj *p = &D_800A4940[o->unk2C];

    if (!(p->flags & 0x8000)) {
        func_800275F8(o);
    } else {
        o->vx = p->x - o->x;
        o->vy = p->y + D_80069618[p->unk1C >> 8] - o->y;
    }
    func_80027548(o);
}

int func_8002F614(Obj *o) {
    func_80026A04(o->unk22 + 1);
    o->unk2C = -0x1000;
    o->unk2E = 0x78;
    o->unk30 = -1;
    return 0;
}

int func_8002F668(Obj *o, short arg) {
    if (arg == 1) {
        o->unk2E = func_80022D34((D_80081430->x - o->x) >> 8, (D_80081430->y - o->y) >> 8);
    }
    return 0;
}

void func_8002F6CC(Obj *o) {
    if (o->unk24 >= 0x1F) {
        o->unk24 = 0x1E;
    }
    if (o->unk24) {
        func_80026F34(o);
    } else {
        o->unk1C = 0;
        o->unk30 = 0;
        o->unk2C = (o->unk2C & 0xFFF) | 0x2000;
    }
}

int func_8002F734(Obj *o) {
    o->y -= 0x800;
    return 0;
}

void func_8002F74C(Obj *o) {
    short idx;

    if (D_8007F3F4) {
        idx = (o->y >> 11) * (short)D_8007F388 + (o->x >> 11) - 1;
        D_8007F318[idx] = 2;
        D_8007F318[idx + 1] = 0;
        D_8007F398[0] = idx;
        func_8003AD78(0x1C);
        func_80027640(o);
    }
}

int func_8002F7DC(Obj *o) {
    o->unk2C = 0x100;
    o->unk30 = 0x1000;
    o->unk2E = 0;
    return 0;
}

void func_8002F7F8(Obj *o) {
    if (func_8002E224(o)) {
        func_80027640(o);
    }
}

/* `x -= dx; col = x;` keeps the int arithmetic (and dx's sign extension)
 * in the arms; a plain `col = x - dx` is narrowed to short by fold. Short col
 * is then reused as the loop counter. The local `w` and the goto give the
 * returns. */
int func_8002F830(Obj *o, short dx) {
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
    w = D_8007F388;
    if ((u16)col < w) {
        idx = col + ((o->y >> 11) + 8) * (short)w;
        for (col = 0; col < 8; col++) {
            if (D_8007F310[idx]) {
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

void func_8002F8F4(Obj *o, short lim, short d) {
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
void func_8002F950(Obj *o) {
    if (o->vx > 0) {
        o->flags &= ~1;
    }
    if (o->vx < 0) {
        o->flags |= 1;
    }
    o->unk1C += 0x30;
    if (o->unk1C < 0x900) {
        o->unk1C = (o->unk1C & 0xFF) | 0xE00;
    }
    if (o->unk1C >= 0xF00) {
        o->unk1C = (o->unk1C & 0xFF) | 0x900;
    }
}

void func_8002F9E0(Obj *o) {
    Obj *p = &D_800A4940[o->unk2C];

    if (!(p->flags & 0x8000)) {
        func_800275F8(o);
    } else {
        o->vx = p->x - o->x;
        o->vy = p->y + D_80069618[p->unk1C >> 8] - o->y;
    }
}

void func_8002FA90(Obj *o, short step) {
    short d;

    if (o->unk32 != o->unk2E) {
        d = (o->unk32 - o->unk2E) & 0x200;
        if (d) {
            o->unk2E -= step;
        } else {
            o->unk2E += step;
        }
        if ((d ^ (o->unk32 - o->unk2E)) & 0x200) {
            o->unk2E = o->unk32;
        }
    }
}

void func_8002FAFC(Obj *o, short a) {
    o->unk1C += a;
    if (o->unk1C >= 0x600) {
        o->unk1C &= 0xFF;
    }
}

void func_8002FB2C(Obj *o, short a) {
    if (o->unk2E) {
        if (o->unk2E & 0x200) {
            o->unk2E += a;
            if (!(o->unk2E & 0x200)) {
                o->unk2E = 0;
            }
        } else {
            o->unk2E -= a;
            if (o->unk2E & 0x200) {
                o->unk2E = 0;
            }
        }
    }
}

void func_8002FB7C(Obj *o, short a) {
    if (o->unk30) {
        if (o->unk30 >= 0x1000) {
            o->unk30 -= a;
            if (o->unk30 < 0x1000) {
                o->unk30 = 0x1000;
            }
        } else {
            o->unk30 += a;
            if (o->unk30 >= 0x1000) {
                o->unk30 = 0x1000;
            }
        }
    }
}

void func_8002FBDC(void) {
    RECT r;
    short i, j;

    r.x = 0xC8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    func_8005317C(&r, D_800A8050);
    r.x = 0xE8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    func_8005317C(&r, D_800A80D0);
    func_80052E70(0);
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            D_800A8050[i][j] = D_800A8050[0][(i + j) & 7];
            D_800A80D0[i][j] = D_800A80D0[0][(i + j) & 7];
        }
    }
    D_8007F400 = 0;
}

void func_8002FD04(void) {
    RECT r;

    r.x = 0xC8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    D_8007F400 = (D_8007F400 + 0xA0) & 0x7FF;
    func_8005311C(&r, D_800A8050[7 - (D_8007F400 >> 8)]);
    r.x = 0xD8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    func_8005311C(&r, D_800A8050[D_8007F400 >> 8]);
    r.x = 0xE8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    func_8005311C(&r, D_800A80D0[7 - (D_8007F400 >> 8)]);
    r.x = 0xF8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    func_8005311C(&r, D_800A80D0[D_8007F400 >> 8]);
}
