#include "snd_int.h"

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_8005E124", func_8005E124);

int func_8005A4D4(void);
void func_8005E204(void);
void func_8005E224(long mode);

/* SsInit */
void func_8005E1C4(void)
{
    func_8005A4D4();
    func_8005E204();
    func_8005E224(7);
    func_8005E124();
}
