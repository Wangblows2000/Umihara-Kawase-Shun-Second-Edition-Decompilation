#ifndef PSYQ_SETJMP_H
#define PSYQ_SETJMP_H

/* Saved registers: ra, sp, fp, s0-s7, gp. The compiler knows the name setjmp
   and expects the call to return twice. */
typedef int jmp_buf[12];

int setjmp(int *buf);
void longjmp(int *buf, int val);

#endif /* PSYQ_SETJMP_H */
