#include "common.h"

short D_8007F5A6;
short D_8007F5B2;
int D_8007F320;
short D_8007F5AA;
short D_8007F5AC;
short D_8007F598;
short D_8007F59A;
extern char D_800B75B0[];

short func_8003C590(void);
short func_8003D768(void);
short func_8003D7D0(short);
short func_8003C790(void *, short);
short func_8003ECCC(void);
short *func_8003EAD8(short);
void func_8004CF64(void);
void func_8004D044(void);

void func_8004CBF4(void) {
    D_8007F5A6 = 3;
    D_8007F5B2 = 7;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(7);
}

void func_8004CC50(void) {
    D_8007F5A6 = 4;
    D_8007F5B2 = 7;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(7);
}

void func_8004CCAC(void) {
    D_8007F5A6 = 5;
    D_8007F5B2 = 8;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(8);
}

int func_8004CD08(void) {
    D_8007F5A6 = 6;
    D_8007F5B2 = 8;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
        if (D_8007F320 & 0x80) {
            func_8003AD78(0x14);
            func_8004C958(8);
            return 0;
        }
    } while (!(D_8007F320 & 0x40));
    func_8004C958(8);
    return -1;
}

void func_8004CD88(void) {
    D_8007F5A6 = 7;
    D_8007F5B2 = 7;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(7);
}

void func_8004CDE0(void) {
    D_8007F5A6 = 8;
    D_8007F5B2 = 7;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(8);
}

void func_8004CE3C(void) {
    D_8007F5A6 = 0x18;
    D_8007F5B2 = 8;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(8);
}

/* a0 is not used; the only caller (func_80044794) passes 0 and sign-extends
 * the result to short. */
short func_8004CE98(int a0) {
    D_8007F5A6 = 9;
    D_8007F5B2 = 8;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
        if (D_8007F320 & 0x80) {
            func_8003AD78(0x14);
            func_8004C958(8);
            return 0;
        }
    } while (!(D_8007F320 & 0x40));
    func_8004C958(8);
    return -1;
}

int func_8004CF18(void) {
    short r = func_8003C590();

    if (r == 0 || r == 3) {
        return 0;
    }
    func_8004CF64();
    return -1;
}

void func_8004CF64(void) {
    D_8007F5A6 = 0xA;
    D_8007F5B2 = 6;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(6);
}

int func_8004CFC0(short a0) {
    switch (func_8003D768()) {
    case 0:
        if (func_8003D7D0(a0) == 0) {
            return 0;
        }
        func_8004D044();
        return -1;
    case 3:
        if (func_8003D7D0(a0) == 0) {
            return 0;
        }
    }
    func_8004D044();
    return -1;
}

void func_8004D044(void) {
    D_8007F5A6 = 0xB;
    D_8007F5B2 = 6;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(6);
}

int func_8004D0A0(void) {
    D_8007F5A6 = 0xC;
    D_8007F5B2 = 8;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
        if (D_8007F320 & 0x800) {
            func_8003AD78(0x14);
            func_8004C958(8);
            return 0;
        }
    } while (!(D_8007F320 & 0x40));
    func_8004C958(8);
    return -1;
}

void func_8004D120(void) {
    D_8007F5A6 = 0xD;
    D_8007F5B2 = 4;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(4);
}

int func_8004D17C(void) {
    D_8007F5A6 = 0xE;
    D_8007F5B2 = 8;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
        if (D_8007F320 & 0x80) {
            func_8003AD78(0x14);
            func_8004C958(8);
            return 0;
        }
    } while (!(D_8007F320 & 0x40));
    func_8004C958(8);
    return -1;
}

int func_8004D1FC(void) {
    D_8007F5A6 = 0x11;
    D_8007F5B2 = 8;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
        if (D_8007F320 & 0x80) {
            func_8003AD78(0x14);
            func_8004C958(8);
            return 0;
        }
    } while (!(D_8007F320 & 0x40));
    func_8004C958(8);
    return -1;
}

int func_8004D27C(void) {
    D_8007F5A6 = 0x12;
    D_8007F5B2 = 8;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
        if (D_8007F320 & 0x80) {
            func_8003AD78(0x14);
            func_8004C958(8);
            return 0;
        }
    } while (!(D_8007F320 & 0x40));
    func_8004C958(8);
    return -1;
}

void func_8004D2FC(short val, short sel) {
    int done;

    if (sel == 0) {
        D_8007F5AA = 0;
    } else {
        D_8007F5AC = 0;
    }
    done = 0;
    do {
        func_8004C034();
        if (sel == 0) {
            if (D_8007F5AA != 8) {
                D_8007F5AA++;
            } else {
                done = 1;
            }
            D_8007F598 = val;
        } else {
            if (D_8007F5AC != 8) {
                D_8007F5AC++;
            } else {
                done = 1;
            }
            D_8007F59A = val;
        }
        func_8004B54C();
    } while (done != 1);
}

void func_8004D3D4(short val, short sel) {
    int done;

    if (sel == 0) {
        D_8007F5AA = 7;
    } else {
        D_8007F5AC = 7;
    }
    done = 0;
    do {
        func_8004C034();
        if (sel == 0) {
            if (D_8007F5AA != 0) {
                D_8007F5AA--;
            } else {
                done = 1;
            }
            D_8007F598 = val;
        } else {
            if (D_8007F5AC != 0) {
                D_8007F5AC--;
            } else {
                done = 1;
            }
            D_8007F59A = val;
        }
        func_8004B54C();
    } while (done != 1);
}

short func_8004D4A8(short idx) {
    if (idx == 0) {
        return -3;
    }
    if (idx >= func_8003ECCC() + 1) {
        return -2;
    }
    return *func_8003EAD8(idx - 1);
}

short *func_8004D520(short idx) {
    return func_8003EAD8(idx - 1);
}

short func_8004D548(void) {
    short n = func_8003ECCC();
    short i;
    short cnt;

    i = 0;
    cnt = 0;
    for (; i != n; i++) {
        if (*func_8003EAD8(i) != -1) {
            cnt++;
        }
    }
    return cnt;
}

short func_8004D5D8(void) {
    return func_8003ECCC() + 1;
}

int func_8004D600(short a0) {
    switch (func_8003D768()) {
    case 0:
        if (!func_8003C790(D_800B75B0, a0)) {
            return 0;
        }
    case 3:
        if (!func_8003C790(D_800B75B0, a0)) {
            return 0;
        }
        break;
    }
    func_8004D6A0();
    return -1;
}
