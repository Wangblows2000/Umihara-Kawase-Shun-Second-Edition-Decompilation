#include "common.h"

typedef struct Obj {
    /* 0x00 */ u16 flags;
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
} Obj;

typedef struct {
    short x, y, unk4, unk6;
} Spark;

typedef struct {
    short unk0, unk2, unk4;
} ObjParam;

extern ObjParam D_8006937C[];
extern ObjParam D_80069384[];
extern Spark D_800A4C80[];
short D_8007F3FC;

short func_80027504(Obj *o);
short func_8002726C(Obj *o, int a, int b, int c);
int func_8001AD60(Obj *o);
int func_80027884(Obj *o);
u32 func_8001D7A0(Obj *o);
void func_80027184(Obj *o);
void func_80027640(Obj *o);
void func_80027840(Obj *o);
void func_80026A04(short a);
void func_80026F34(Obj *o);
void func_80026F74(Obj *o);
void func_80027D48(Obj *o, ObjParam *p);
void func_80027F24(Obj *o, int a, int b, int c, int d);

void func_8002A068(Obj *o) {
    o->unk1C = 0;
    func_80027184(o);
    if (func_80027504(o)) {
        func_80027640(o);
    }
}

int func_8002A0AC(Obj *o, short arg) {
    int r;

    switch (arg) {
    case 0:
        o->unk2C = -1;
        o->y -= 0x800;
        break;
    case 1:
    default:
        o->unk2C = 1;
        o->vy = 0x800;
        o->y -= 0x800;
        r = func_8001AD60(o);
        o->vy = 0;
        if (r & 1) {
            return 1;
        }
        func_80027840(o);
        return 0;
    case 2:
        o->unk2C = 3;
        o->vy = -0x800;
        o->y -= 0x1000;
        o->vx = (func_80027884(o) & 0x3FF) - 0x200;
        if (o->vx < 0) {
            o->flags |= 1;
        } else {
            o->flags &= ~1;
        }
        break;
    }
    return 0;
}

void func_8002A1B8(Obj *o) {
    u16 old = o->flags;

    if (func_8002726C(o, 0xF0, 0x30, 0x600) == 0) {
        if (!((o->flags ^ old) & 1)) {
            return;
        }
        if (o->unk2C < 0) {
            return;
        }
        if (--o->unk2C >= 0) {
            return;
        }
    }
    func_80027640(o);
}

int func_8002A240(Obj *o, short arg) {
    int r;

    if (arg == 0) {
        func_80026A04(o->unk22 + 1);
    }
    switch (arg) {
    case 0:
        o->unk2C = -1;
        o->y -= 0x800;
        break;
    case 1:
    default:
        o->unk2C = 1;
        o->vy = 0x800;
        o->y -= 0x800;
        r = func_8001AD60(o);
        o->vy = 0;
        if (r & 1) {
            return 1;
        }
        func_80027840(o);
        return 0;
    case 2:
        o->unk2C = 3;
        o->vy = -0x800;
        o->y -= 0x1000;
        o->vx = (func_80027884(o) & 0x3FF) - 0x200;
        if (o->vx < 0) {
            o->flags |= 1;
        } else {
            o->flags &= ~1;
        }
        break;
    }
    return 0;
}

void func_8002A370(Obj *o) {
    ObjParam *p = D_8006937C;
    short d;

    func_80027D48(o, p);
    if (o->unk2E < 0) {
        if (o->flags & 2) {
            if (o->unk2E < p->unk4 + 0x28) {
                d = o->unk2E - p->unk4;
                if (d < 0) {
                    goto big;
                }
                if (d & 8) {
                    o->unk1C = 0x700;
                    return;
                }
            }
            o->unk1C = 0x600;
            return;
        big:
            o->unk1C = 0x800;
        } else {
            o->unk1C = 0;
        }
    }
}

int func_8002A41C(Obj *o, short arg) {
    if (arg == 2) {
        o->vy = -0xC0;
        o->y -= 0x2000;
        if (o->flags & 1) {
            o->vx = -0x1C0;
            o->x -= 0xC00;
        } else {
            o->vx = 0x1C0;
            o->x += 0xC00;
        }
    }
    return 0;
}

void func_8002A47C(Obj *o) {
    u32 r;

    o->unk1C += 0x60;
    if (o->unk1C >= 0x300) {
        o->unk1C &= 0xFF;
    }
    o->vy += 0x40;
    if (o->vy > 0x400) {
        o->vy = 0x400;
    }
    r = func_8001D7A0(o);
    if (r & 0x3001) {
        goto kill;
    }
    if (!(r & 0x8000)) {
        if (++o->unk2E >= 0x2D) {
            goto kill;
        }
    } else {
        o->unk2E = 0;
        o->vy = -(o->vy / 2) - 0x100;
        if (o->vy > -0x180) {
            o->vy = -0x180;
        }
    }
    if (++o->unk2C < 0xB4) {
        return;
    }
kill:
    func_80027640(o);
}

int func_8002A58C(Obj *o, short arg) {
    if (arg == 0) {
        o->y -= 0x800;
        func_80026A04(o->unk22 + 1);
    }
    return 0;
}

#ifdef NON_MATCHING
/* lhu/sh of unk2C use $a0 (arg copy) instead of $s0 in the original */
void func_8002A5D0(Obj *o) {
    func_80026F74(o);
    o->unk2C++;
    func_80027F24(o, 0xF0, 3, 0x14, 0);
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8002A068", func_8002A5D0);
#endif

void func_8002A618(Obj *o) {
    o->unk2C++;
    func_80027184(o);
    if (func_80027504(o)) {
        func_80027640(o);
    } else {
        func_80027F24(o, 0xF0, 3, 0x14, 0);
    }
}

int func_8002A684(Obj *o) {
    o->unk2C = 2;
    o->unk2E = 0;
    o->vy = -0x600;
    if (o->flags & 1) {
        o->vx = -0x100;
    } else {
        o->vx = 0x100;
    }
    return 0;
}

void func_8002A6BC(Obj *o) {
    o->unk2E = 0;
    func_80026F34(o);
}

#ifdef NON_MATCHING
/* lhu/sh of unk2C use $a0 (arg copy) instead of $s0 in the original */
void func_8002A6DC(Obj *o) {
    func_80026F74(o);
    o->unk2C++;
    func_80027F24(o, 0x12C, 3, 8, 1);
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8002A068", func_8002A6DC);
#endif

void func_8002A728(Obj *o) {
    o->unk2C++;
    func_80027184(o);
    if (func_80027504(o)) {
        func_80027640(o);
    } else {
        func_80027F24(o, 0x12C, 3, 8, 1);
    }
}

int func_8002A798(Obj *o) {
    o->vy = -0x600;
    if (o->flags & 1) {
        o->vx = -0x180;
    } else {
        o->vx = 0x180;
    }
    return 0;
}

int func_8002A7C4(Obj *o, short arg) {
    if (arg == 0) {
        o->unk2C |= 0x80;
    } else {
        func_80027840(o);
    }
    o->y += 0x200;
    o->unk2C |= 0x10;
    o->unk2C = (o->unk2C & ~7) | ((o->flags & 1) << 2);
    return 0;
}

void func_8002A83C(Obj *o) {
    if (o->unk24) {
        func_80026F34(o);
    } else {
        o->unk1C = 0;
        o->unk30 = 0;
        o->unk2C &= ~8;
    }
}

#ifdef NON_MATCHING
/* lhu/sh of unk2C use $a0 (arg copy) instead of $s0 in the original */
void func_8002A888(Obj *o) {
    func_80026F74(o);
    o->unk2C++;
    func_80027F24(o, 0xB4, 1, 0x10, 0);
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8002A068", func_8002A888);
#endif

void func_8002A8D0(Obj *o) {
    o->unk2C++;
    func_80027184(o);
    if (func_80027504(o)) {
        func_80027640(o);
    } else {
        func_80027F24(o, 0xB4, 1, 0x10, 0);
    }
}

int func_8002A93C(Obj *o, short arg) {
    int r;

    switch (arg) {
    case 0:
        o->unk2C = -1;
        o->y -= 0x800;
        break;
    case 1:
    default:
        o->unk2C = 2;
        o->vy = 0x800;
        o->y -= 0x800;
        r = func_8001AD60(o);
        o->vy = 0;
        if (r & 1) {
            return 1;
        }
        func_80027840(o);
        return 0;
    case 2:
        o->unk30 = -0x4B;
        o->unk2E = 1;
        o->unk2C = 2;
        o->vy = -0x600;
        if (o->flags & 1) {
            o->vx = -0xC0;
        } else {
            o->vx = 0xC0;
        }
        break;
    }
    return 0;
}

void func_8002AA30(Obj *o) {
    ObjParam *p = D_80069384;

    func_80027D48(o, p);
    if (o->unk2E < 0) {
        if (o->flags & 2) {
            o->unk1C = 0x600;
            if (o->unk2E < p->unk4 + 8) {
                o->unk1C = 0x700;
            }
            if (o->unk2E < p->unk4) {
                o->unk1C = 0x800;
            }
        } else {
            o->unk1C = 0;
        }
    }
}

void func_8002AAD0(Obj *o) {
    o->unk2E = 0;
    o->unk32 = 0;
    func_80026F34(o);
}

static inline void spark(int x, int y, int a, int b) {
    if (D_8007F3FC < 0x20) {
        D_800A4C80[D_8007F3FC].x = x;
        D_800A4C80[D_8007F3FC].y = y;
        D_800A4C80[D_8007F3FC].unk4 = a;
        D_800A4C80[D_8007F3FC].unk6 = b;
        D_8007F3FC++;
    }
}

int func_8002AAF4(Obj *o) {
    o->y -= 0x600;
    spark(o->x >> 8, o->y >> 8, 0, 0);
    return 1;
}

int func_8002AB4C(Obj *o) {
    o->y -= 0x600;
    spark(o->x >> 8, o->y >> 8, -0x20, 0);
    return 1;
}
