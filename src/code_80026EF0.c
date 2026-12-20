#include "common.h"

typedef struct ObjDef ObjDef;
typedef struct Obj Obj;

struct ObjDef {
    u8 pad0[0x8];
    void (*unk8)(Obj *);
    u8 padC[0x8];
    int (*unk14)(Obj *);
    u8 pad18[0x16];
    u16 unk2E;
    u16 unk30;
    u16 unk32;
    u8 pad34[0x6];
    s16 unk3A;
}; /* 0x3C */

struct Obj {
    s16 unk0;
    u16 pad2;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    u16 unk14;
    u16 unk16;
    u16 unk18;
    s16 unk1A;
    s16 unk1C;
    u16 pad1E[2];
    s16 unk22;
    s16 unk24;
    u16 pad26;
    ObjDef *unk28;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
}; /* 0x34 */

typedef struct {
    u8 pad0[0xB];
    u8 unkB[3];
    u8 padE[3];
    u8 unk11[3];
    u8 pad14[0x14];
} StageItem; /* 0x28 */

typedef struct {
    u8 pad0[0x4];
    int unk4;
    u8 pad8[0x64];
    u16 unk6C;
    u8 pad6E[0xE];
    s16 unk7C;
} D_80081430_t;

short D_8007F3F6;
extern short D_8007F368;
extern StageItem D_800696D8[];
extern ObjDef D_8006880C[];
extern ObjDef D_80068974;
extern D_80081430_t D_80081430;
extern Obj D_800A4940[];
extern u16 D_8007F830[];
extern s16 D_80080190[];
extern s16 D_8006934C[];
extern u16 D_8007F342;
extern s16 D_8007F41C;
extern s16 D_8007F41E;
extern char D_8006936C[];

short func_8001D814(short, short);
short func_80027504(Obj *o);
short func_80027548(Obj *o);
void func_80027184(Obj *o);
void func_80027640(Obj *o);

void func_80026EF0(Obj *o) {
    o->unk24 = 0;
    if (!(o->unk0 & 0x80)) {
        o->unk28->unk8(o);
    }
}

void func_80026F34(Obj *o) {
    func_80027184(o);
    if (func_80027504(o)) {
        func_80027640(o);
    }
}

void func_80026F74(int a, int b) {
    func_80025BDC(a, b, (short)func_80025A54(a, b));
}

void func_80026FB8(int a, int b) {
    func_80025BDC(a, b, 0);
}

void func_80026FD8(short id) {
    short i;

    for (i = 0; i < 3; i++) {
        if (D_800696D8[D_8007F368].unkB[i] == id) {
            D_8007F3F6 += D_800696D8[D_8007F368].unk11[i];
            return;
        }
    }
}

void func_8002705C(Obj *o) {
    short i;

    for (i = 0; i < 3; i++) {
        if (D_800696D8[D_8007F368].unkB[i] == o->unk22) {
            D_8007F3F6 += D_800696D8[D_8007F368].unk11[i];
            return;
        }
    }
}

void func_800270DC(Obj *o, short idx) {
    ObjDef *def = &D_8006880C[idx];

    o->unk10 = 0;
    o->unkC = 0;
    o->unk14 = def->unk2E;
    o->unk16 = def->unk30;
    o->unk18 = def->unk32;
    o->unk1C = 0;
    o->unk22 = idx;
    o->unk28 = def;
    o->unk24 = 0;
    o->unk2C = o->unk2E = o->unk30 = o->unk32 = 0;
}

void func_80027148(void) {
}

void func_80027150(int a, int b) {
    func_80018300(b, 0);
}

void func_80027174(void) {
}

int func_8002717C(void) {
    return 0;
}

void func_80027184(Obj *o) {
    int d;
    int target;
    int step;
    u16 f;

    if (!(o->unk0 & 2)) {
        return;
    }
    f = D_8007F830[o->unk1A];
    if (f & 1) {
        if (!(f & 8)) {
            d = o->unkC + D_8006934C[(o->unk0 & 0xF00) >> 8];
            if ((unsigned)(d + 0x500) <= 0xA00) {
                o->unkC = d;
            }
        }
        step = 4;
    } else {
        step = 0x20;
    }
    target = D_80080190[o->unk1A];
    d = o->unkC - target;
    if (d != 0) {
        if (o->unkC > 0) {
            d -= step;
            if (d < 0) {
                d = 0;
            }
        } else {
            d += step;
            if (d > 0) {
                d = 0;
            }
        }
        o->unkC = d + target;
    }
}

short func_8002726C(Obj *o, short a1, short a2, short a3) {
    int r;

    if (o->unk0 & 2) {
        o->unk1C += a2;
        if (o->unk1C >= a3) {
            o->unk1C &= 0xFF;
        }
        if (o->unk0 & 1) {
            o->unkC = -a1;
        } else {
            o->unkC = a1;
        }
    }
    o->unk10 += 0x48;
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
    r = o->unk28->unk14(o);
    if (r & 1) {
        return 1;
    }
    if ((r & 0x8000) && o->unk10 >= 0) {
        o->unk10 = 0x48;
        o->unk0 |= 2;
        o->unk8 = (o->unk8 & ~0xFF) | 0xC0;
        if (r & 0x2000) {
            o->unk0 &= ~1;
        }
        if (r & 0x1000) {
            o->unk0 |= 1;
        }
        if (o->unk32) {
            o->unk32--;
        } else if (o->unk0 & 1) {
            if (!func_8001D814((short)((o->unk4 >> 8) - 8), (short)((o->unk8 >> 8) + 0x16))) {
                o->unk32 = 4;
                o->unk0 &= ~1;
            }
        } else {
            if (!func_8001D814((short)((o->unk4 >> 8) + 7), (short)((o->unk8 >> 8) + 0x16))) {
                o->unk32 = 4;
                o->unk0 |= 1;
            }
        }
    } else {
        o->unk0 &= ~2;
    }
    if (r & 0x4000) {
        o->unk10 = 0;
    }
    if (r & 0x3000) {
        o->unkC = 0;
    }
    return 0;
}

void func_8002749C(Obj *o) {
    if (o->unkC > 0x600) {
        o->unkC = 0x600;
    }
    if (o->unkC < -0x600) {
        o->unkC = -0x600;
    }
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
    if (o->unk10 < -0x600) {
        o->unk10 = -0x600;
    }
}

short func_80027504(Obj *o) {
    o->unk10 += 0x48;
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
    return func_80027548(o);
}

short func_80027548(Obj *o) {
    int r = o->unk28->unk14(o);

    if (r & 1) {
        return 1;
    }
    if ((r & 0x8000) && o->unk10 >= 0) {
        o->unk10 = 0x48;
        o->unk0 |= 2;
        o->unk8 |= 0xFF;
    } else {
        o->unk0 &= ~2;
    }
    if (r & 0x4000) {
        o->unk10 = 0;
    }
    if (r & 0x3000) {
        o->unkC = 0;
    }
    return 0;
}

void func_800275F8(Obj *o) {
    if (o->unk24) {
        o->unk24 = 0;
        func_8003AD78(0xD);
    }
    func_80026A54(o);
    o->unk0 = 0;
}

void func_80027640(Obj *o) {
    func_80026A54(o);
    o->unk22 = 6;
    o->unk28 = &D_80068974;
    o->unk0 = -0x5000;
    o->unk1C = 0;
    o->unk32 = 0;
    o->unk30 = 0;
    if ((D_80081430.unk7C & 0xF000) == 0x1000 && o == &D_800A4940[D_80081430.unk7C]) {
        D_80081430.unk6C &= 0x9FFF;
    }
    if (o->unk24) {
        o->unk24 = 0;
        func_8003AD78(0xD);
    }
}

short func_800276F8(Obj *o, short a1, short a2, short a3) {
    int r;

    o->unk1C += a2;
    if (o->unk1C >= a3) {
        o->unk1C &= 0xFF;
    }
    if (o->unk0 & 2) {
        if (o->unk0 & 1) {
            o->unkC = -a1;
        } else {
            o->unkC = a1;
        }
    }
    o->unk10 += 0x48;
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
    r = o->unk28->unk14(o);
    if (r & 1) {
        return 1;
    }
    if ((r & 0x8000) && o->unk10 >= 0) {
        o->unk0 |= 2;
        o->unk10 = 0x48;
        if (r & 0x2000) {
            o->unk0 &= ~1;
        }
        if (r & 0x1000) {
            o->unk0 |= 1;
        }
    } else {
        o->unk0 &= ~2;
    }
    if (r & 0x4000) {
        o->unk10 = 0;
    }
    if (r & 0x3000) {
        o->unkC = 0;
    }
    return 0;
}

void func_80027840(Obj *o) {
    if (o->unk4 >= D_80081430.unk4) {
        o->unk0 |= 1;
    } else {
        o->unk0 &= ~1;
    }
}

short func_80027884(void) {
    return func_800237F4();
}

short func_800278A8(Obj *o, int a1) {
    return func_8002302C((short)(((o - D_800A4940) * 16 + a1) * 16), D_8006936C);
}

void func_80027900(Obj *o, int a1, int a2) {
    if (!(D_8007F342 & 0x100)) {
        if ((((short)(o->unk8 >> 8) - D_8007F41C) ^ ((short)(a1 >> 8) - D_8007F41E)) & 0x8000) {
            if (func_80025FCC(o->unk4, o->unk8, (short)(a2 + 2), 0, 3)) {
                func_8003AD78((short)(a2 + 0x16));
            }
        }
    }
}

void func_800279A8(Obj *o, int a1) {
    short v = o->unk28->unk3A;

    if (v && !(D_8007F342 & 0x100)) {
        if ((((short)(o->unk8 >> 8) - D_8007F41C) ^ ((short)(a1 >> 8) - D_8007F41E)) & 0x8000) {
            if (func_80025FCC(o->unk4, o->unk8, (short)(v + 2), 0, 3)) {
                func_8003AD78((short)(v + 0x16));
            }
        }
    }
}
