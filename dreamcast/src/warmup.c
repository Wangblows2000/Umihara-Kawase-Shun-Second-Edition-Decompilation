/* Executes the code of the game before it is needed, only in an emulator.

   Emulators translate SH-4 code when it is executed for the first time. That takes about 0.15 ms for a block (up to the
   next branch), and the first throw of the line needs 280 new blocks: the picture would stand still exactly when the
   player does something for the first time. A console has no such cost, and nothing of this runs there.

   tools/warmup.py has found out for each block of the program how it can be executed without any effect (WARM.DAT):
   with registers that point into a scratch buffer, and with the variables that it uses saved before and restored after
   it. Interrupts are off meanwhile, so nobody else sees them. No function of the game is called, and nothing of its
   state changes. A checksum shows whether the file belongs to this program; with another one nothing is executed.

   Only one block at a time is executed. Recompilers look for interrupts between blocks, when the cycles of a time slice
   (448 in Flycast) are used up. An interrupt of timer 1 is pending all the time. The code below lets it happen, so that a
   new slice begins, waits until one cycle of the slice is left, and jumps to the block: the interrupt comes after it.
   How long to wait is measured with a row of the shortest possible blocks. An emulator in which that has not the expected
   result gets no preparation. */
#include <arch/arch.h>
#include <arch/timer.h>
#include <kos/fs.h>
#include <kos/irq.h>
#include <kos/thread.h>
#include <malloc.h>
#include <string.h>

#include "game/stage.h"
#include "disc_dc.h"
#include "platform_dc.h"

#define WARMUP_FILE "/cd/WARM.DAT"

/* Blocks before the logo movie, with a black screen, and then in each vertical blank. The file has the code of the
   stages first. */
#define BLOCKS_AT_START 6000
#define BLOCKS_PER_BLANK 24
#define BLOCKS_IN_PLAY 8
#define CHECK_INTERVAL 64 /* blocks between two tests whether the time is still right */

#define WARMUP_STACK 0x2000
#define WARMUP_PRIORITY (PRIO_DEFAULT + 2) /* below the game and the disc cache */

/* the same as in tools/warmup.py */
#define KIND_ZERO 0
#define KIND_CODE 1
#define KIND_MASK 3
#define SPACING 0x40
#define WINDOW_BELOW 0x100
#define WINDOW_ABOVE 0x400
#define PAGE 4096 /* alignment of the pointer in the scratch buffer */

#define HEADER_SIZE 20 /* of the file */
#define VARIABLES_MAX 255

#define TIMER_START (*(volatile uint8_t *)0xFFD80004)
#define TIMER1_CONSTANT (*(volatile uint32_t *)0xFFD80014)
#define TIMER1_COUNT (*(volatile uint32_t *)0xFFD80018)
#define TIMER1_CONTROL (*(volatile uint16_t *)0xFFD8001C)
#define TIMER1_BIT 2
#define TIMER_UNDERFLOW 0x100
#define TIMER_INTERRUPT 0x20
#define PRIORITY_A (*(volatile uint16_t *)0xFFD00004) /* of the interrupts of the timers */

/* What WarmupStep needs; the offsets are used in the code below. */
typedef struct {
    int wait1; /* 0x00: iterations of two loops */
    int wait2; /* 0x04 */
    uint32_t end; /* 0x08: result: address at which the interrupt came */
    uint32_t stack; /* 0x0C */
    uint32_t fpul, mach, macl; /* 0x10 */
    uint32_t start; /* 0x1C: address of the block */
    uint32_t registers[16]; /* 0x20: r1 to r14, r0, r15 */
} WarmupContext;

#define INDEX_OF_REGISTER(n) ((n) == 0 ? 14 : (n) == 15 ? 15 : (n) - 1)

/* Executes the block at context->start with these registers. Interrupts have to be off. */
void WarmupStep(WarmupContext *context);
void WarmupPlace(void); /* the harmless place for jumps */
extern const uint16_t kWarmupProbe[]; /* blocks of one instruction, one after the other */

/* The parts after an interrupt run in register bank 1 at first. The way from the second interrupt to the block has always
   the same length. bf and bt with the next address as target end a block. */
__asm__("	.text\n"
        "	.align 5\n"
        "_WarmupStep:\n"
        "	mov.l	r8,@-r15\n"
        "	mov.l	r9,@-r15\n"
        "	mov.l	r10,@-r15\n"
        "	mov.l	r11,@-r15\n"
        "	mov.l	r12,@-r15\n"
        "	mov.l	r13,@-r15\n"
        "	mov.l	r14,@-r15\n"
        "	sts.l	pr,@-r15\n"
        "	stc.l	gbr,@-r15\n"
        "	stc.l	vbr,@-r15\n"
        "	stc.l	sr,@-r15\n"
        "	fmov.s	fr12,@-r15\n"
        "	fmov.s	fr13,@-r15\n"
        "	fmov.s	fr14,@-r15\n"
        "	fmov.s	fr15,@-r15\n"
        "	mov.l	r15,@(12,r4)\n"
        "	mov.l	1f,r0\n"
        "	mov.l	r4,@r0\n"
        "	mov.l	2f,r0\n"
        "	ldc	r0,vbr\n"
        "	mov.l	3f,r0\n"
        "	ldc	r0,sr\n"
        "	mov.l	4f,r1\n"
        "	mov.w	5f,r0\n"
        "	mov.w	r0,@r1\n"
        "	clrt\n"
        "	bra	10f\n"
        "	nop\n"
        "	.align 2\n"
        "1:	.long	_gWarmupContext\n"
        "2:	.long	9f-0x600\n"
        "3:	.long	0x400000E0\n" /* only priority 15 */
        "4:	.long	0xFFD00004\n"
        "5:	.word	0x0F00\n"
        /* First interrupt: wait for the next one. This one can come some cycles late, after one of the longer blocks above;
           between the two there is only the loop. */
        "	.align 5\n"
        "9:	mov.l	1f,r1\n"
        "	mov	#0,r0\n"
        "	mov.w	r0,@r1\n"
        "	mov.l	2f,r0\n"
        "	ldc	r0,vbr\n"
        "	mov.l	3f,r0\n"
        "	ldc	r0,sr\n"
        "	mov.l	1f,r1\n"
        "	mov.w	4f,r0\n"
        "	mov.w	r0,@r1\n"
        "	clrt\n"
        "10:	bf	10b\n" /* until the interrupt comes: the shortest block */
        "	nop\n"
        "	.align 2\n"
        "1:	.long	0xFFD00004\n"
        "2:	.long	11f-0x600\n"
        "3:	.long	0x400000E0\n"
        "4:	.word	0x0F00\n"
        /* second interrupt: a time slice has just begun */
        "	.align 5\n"
        "11:	mov.l	20f,r1\n"
        "	mov	#0,r0\n"
        "	mov.w	r0,@r1\n"
        "	mov.l	6f,r0\n"
        "	ldc	r0,vbr\n"
        "	mov.l	21f,r0\n"
        "	ldc	r0,sr\n"
        "	mov.l	20f,r1\n"
        "	mov.w	22f,r0\n"
        "	mov.w	r0,@r1\n"
        "	fldi1	fr0\n	fldi1	fr1\n	fldi1	fr2\n	fldi1	fr3\n"
        "	fldi1	fr4\n	fldi1	fr5\n	fldi1	fr6\n	fldi1	fr7\n"
        "	fldi1	fr8\n	fldi1	fr9\n	fldi1	fr10\n	fldi1	fr11\n"
        "	fldi1	fr12\n	fldi1	fr13\n	fldi1	fr14\n	fldi1	fr15\n"
        "	mov.l	@(0,r4),r0\n"
        "	mov.l	@(4,r4),r1\n"
        "12:	dt	r0\n"
        "	bf	12b\n"
        "13:	dt	r1\n"
        "	nop\n"
        "	bf	13b\n"
        "	mov	r4,r15\n"
        "	add	#0x10,r15\n"
        "	lds.l	@r15+,fpul\n"
        "	lds.l	@r15+,mach\n"
        "	lds.l	@r15+,macl\n"
        "	lds.l	@r15+,pr\n"
        "	mov.l	@r15+,r1\n"
        "	mov.l	@r15+,r2\n"
        "	mov.l	@r15+,r3\n"
        "	mov.l	@r15+,r4\n"
        "	mov.l	@r15+,r5\n"
        "	mov.l	@r15+,r6\n"
        "	mov.l	@r15+,r7\n"
        "	mov.l	@r15+,r8\n"
        "	mov.l	@r15+,r9\n"
        "	mov.l	@r15+,r10\n"
        "	mov.l	@r15+,r11\n"
        "	mov.l	@r15+,r12\n"
        "	mov.l	@r15+,r13\n"
        "	mov.l	@r15+,r14\n"
        "	mov.l	@r15+,r0\n"
        "	mov.l	@r15,r15\n"
        "	rts\n"
        "	nop\n"
        "	.align 2\n"
        "6:	.long	14f-0x600\n"
        "20:	.long	0xFFD00004\n"
        "21:	.long	0x400000E0\n"
        "22:	.word	0x0F00\n"
        /* third interrupt: after the block */
        "	.align 5\n"
        "14:	mov.l	7f,r1\n"
        "	mov	#0,r0\n"
        "	mov.w	r0,@r1\n"
        "	mov.l	8f,r2\n"
        "	mov.l	@r2,r2\n"
        "	stc	spc,r0\n"
        "	mov.l	r0,@(8,r2)\n"
        "	mov.l	@(12,r2),r15\n"
        "	mov.l	9f,r0\n"
        "	ldc	r0,sr\n"
        "	fmov.s	@r15+,fr15\n"
        "	fmov.s	@r15+,fr14\n"
        "	fmov.s	@r15+,fr13\n"
        "	fmov.s	@r15+,fr12\n"
        "	mov.l	@r15+,r0\n"
        "	ldc.l	@r15+,vbr\n"
        "	ldc.l	@r15+,gbr\n"
        "	lds.l	@r15+,pr\n"
        "	mov.l	@r15+,r14\n"
        "	mov.l	@r15+,r13\n"
        "	mov.l	@r15+,r12\n"
        "	mov.l	@r15+,r11\n"
        "	mov.l	@r15+,r10\n"
        "	mov.l	@r15+,r9\n"
        "	mov.l	@r15+,r8\n"
        "	ldc	r0,sr\n"
        "	rts\n"
        "	nop\n"
        "	.align 2\n"
        "7:	.long	0xFFD00004\n"
        "8:	.long	_gWarmupContext\n"
        "9:	.long	0x400000F0\n"
        "_WarmupPlace:\n"
        "	rts\n"
        "	nop\n"
        "	.align 2\n"
        "_kWarmupProbe:\n"
        "	.rept	16\n"
        "	.word	0x8BFF\n"
        "	.endr\n"
        "15:	bra	15b\n"
        "	nop\n");

WarmupContext *gWarmupContext;

static int gWait1, gWait2;             /* the right values for WarmupContext */
static unsigned char *gWarmupFile;     /* NULL: nothing to do */
static const unsigned char *gWarmupPosition;
static uint32_t gWarmupAddress;        /* of the last block */
static unsigned char *gWarmupMemory;   /* the scratch buffer */
static uint32_t gWarmupPointer;        /* the address P in it */

/* A console reads much slower without its cache. Emulators do not make this difference. */
static int IsEmulator(void) {
    volatile uint32_t *cached = (volatile uint32_t *)&gWait1;
    volatile uint32_t *uncached = (volatile uint32_t *)((uintptr_t)cached | 0x20000000);
    uint64_t times[3];
    int i;
    irq_disable_scoped();

    times[0] = timer_ns_gettime64();
    for (i = 0; i < 4096; i++) {
        (void)*cached;
    }
    times[1] = timer_ns_gettime64();
    for (i = 0; i < 4096; i++) {
        (void)*uncached;
    }
    times[2] = timer_ns_gettime64();
    return (times[2] - times[1]) * 2 < (times[1] - times[0]) * 3;
}

/* Executes one block; interrupts have to be off. Returns the address behind it. */
static uint32_t Step(WarmupContext *context) {
    uint16_t priorities = PRIORITY_A;

    context->wait1 = gWait1;
    context->wait2 = gWait2;
    context->fpul = 0;
    context->mach = 0;
    context->macl = 0;
    gWarmupContext = context;
    PRIORITY_A = 0;
    WarmupStep(context);
    PRIORITY_A = priorities;
    return context->end;
}

/* 1 if exactly one block is executed, even if it is the shortest one */
static int IsTimeRight(void) {
    WarmupContext context;
    irq_disable_scoped();

    memset(&context, 0, sizeof(context));
    context.registers[15] = gWarmupPointer;
    context.start = (uint32_t)kWarmupProbe;
    return Step(&context) == (uint32_t)(kWarmupProbe + 1);
}

static int FindTime(void) {
    for (gWait2 = 1; gWait2 <= 3; gWait2++) {
        for (gWait1 = 448; gWait1 > 0; gWait1--) { /* the longest time that is not too long */
            if (IsTimeRight()) {
                return IsTimeRight() && IsTimeRight();
            }
        }
    }
    return 0;
}

static uint32_t Get16(const unsigned char *p) {
    return p[0] | p[1] << 8;
}

static uint32_t Get32(const unsigned char *p) {
    return Get16(p) | Get16(p + 2) << 16;
}

static uint32_t Content(uint32_t kind) {
    return kind == KIND_ZERO ? 0 : kind == KIND_CODE ? (uint32_t)WarmupPlace : gWarmupPointer;
}

/* Executes the next block of the file. Returns 0 at the end. */
static int NextBlock(void) {
    static uint32_t saved[VARIABLES_MAX];
    const unsigned char *p = gWarmupPosition;
    const unsigned char *words = NULL;
    const unsigned char *variables = NULL;
    WarmupContext context;
    int wordCount = 0;
    int variableCount = 0;
    uint32_t zero = 0;
    uint32_t *window;
    int flags;
    int state;
    int i;

    if (*p != 0) {
        gWarmupAddress += *p++ * 2;
    } else {
        gWarmupAddress = Get32(p + 1);
        p += 5;
        if (gWarmupAddress == 0) {
            return 0;
        }
    }
    flags = *p++;
    if (flags & 1) {
        zero = Get16(p);
        p += 2;
    }
    for (i = 0; i < 16; i++) {
        context.registers[INDEX_OF_REGISTER(i)] = zero >> i & 1 ? 0 : gWarmupPointer + i % 15 * SPACING;
    }
    if (flags & 2) {
        context.registers[INDEX_OF_REGISTER(*p)] = Content(KIND_CODE);
        p++;
    }
    if (flags & 4) {
        wordCount = *p++;
        words = p;
        p += wordCount * 2;
        for (i = 0; i < wordCount; i++) {
            int offset = (short)Get16(words + i * 2);

            *(uint32_t *)(gWarmupPointer + (offset & ~KIND_MASK)) = Content(offset & KIND_MASK);
        }
    }
    if (flags & 8) {
        variableCount = *p++;
        variables = p;
        p += variableCount * 4;
    }
    gWarmupPosition = p;
    context.start = gWarmupAddress;

    state = irq_disable();
    for (i = 0; i < variableCount; i++) {
        uint32_t address = Get32(variables + i * 4);
        uint32_t *variable = (uint32_t *)(address & ~KIND_MASK);

        saved[i] = *variable;
        *variable = Content(address & KIND_MASK);
    }
    Step(&context);
    for (i = 0; i < variableCount; i++) {
        *(uint32_t *)(Get32(variables + i * 4) & ~KIND_MASK) = saved[i];
    }
    irq_restore(state);

    for (i = 0; i < wordCount; i++) {
        *(uint32_t *)(gWarmupPointer + ((short)Get16(words + i * 2) & ~KIND_MASK)) = gWarmupPointer;
    }
    window = (uint32_t *)(gWarmupPointer - WINDOW_BELOW);
    for (i = 0; i < (WINDOW_BELOW + WINDOW_ABOVE) / 4; i += 4) {
        window[i] = gWarmupPointer;
        window[i + 1] = gWarmupPointer;
        window[i + 2] = gWarmupPointer;
        window[i + 3] = gWarmupPointer;
    }
    return 1;
}

static void Finish(void) {
    TIMER1_CONTROL = 0;
    free(gWarmupMemory);
    free(gWarmupFile);
    gWarmupFile = NULL;
}

static void ExecuteBlocks(int count) {
    static unsigned int done;

    for (; count > 0 && gWarmupFile != NULL; count--) {
        if ((done++ % CHECK_INTERVAL == 0 && !IsTimeRight()) || !NextBlock()) {
            Finish();
        }
    }
}

/* 1 if the file was made for this program */
static int IsProgramRight(void) {
    uint32_t start = Get32(gWarmupFile + 8);
    uint32_t count = Get32(gWarmupFile + 12);
    uint32_t sum = 0;
    uint32_t i;

    if (start < (uint32_t)&_executable_start || start > (uint32_t)&_etext
        || count > ((uint32_t)&_etext - start) / 4) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        sum = sum * 31 + ((const uint32_t *)start)[i];
    }
    return sum == Get32(gWarmupFile + 16);
}

static int LoadFile(void) {
    file_t file = fs_open(WARMUP_FILE, O_RDONLY);
    int size;
    int below;
    int above;
    int i;

    if (file == FILEHND_INVALID) {
        return 0;
    }
    size = fs_total(file);
    gWarmupFile = memalign(DISC_ALIGNMENT, (size + DISC_ALIGNMENT - 1) & ~(DISC_ALIGNMENT - 1));
    if (size <= HEADER_SIZE || gWarmupFile == NULL || DiscRead(file, gWarmupFile, size) != size) {
        fs_close(file);
        return 0;
    }
    fs_close(file);
    if (!IsProgramRight()) {
        return 0;
    }
    below = Get32(gWarmupFile);
    above = Get32(gWarmupFile + 4);
    gWarmupPosition = gWarmupFile + HEADER_SIZE;
    gWarmupMemory = memalign(PAGE, below + above);
    if (gWarmupMemory == NULL) {
        return 0;
    }
    gWarmupPointer = (uint32_t)gWarmupMemory + below;
    for (i = 0; i < (below + above) / 4; i++) {
        ((uint32_t *)gWarmupMemory)[i] = gWarmupPointer;
    }
    return 1;
}

/* lets timer 1 ask for an interrupt until Finish */
static void TimerStart(void) {
    irq_disable_scoped(); /* the scheduler uses the same register for its timer */

    TIMER_START &= ~TIMER1_BIT;
    TIMER1_CONSTANT = 1;
    TIMER1_COUNT = 1;
    TIMER1_CONTROL = TIMER_INTERRUPT;
    TIMER_START |= TIMER1_BIT;
    while (!(TIMER1_CONTROL & TIMER_UNDERFLOW)) {
    }
    TIMER_START &= ~TIMER1_BIT;
}

static void *WarmupThread(void *arg) {
    int frame = 0;

    (void)arg;
    while (gWarmupFile != NULL) {
        TimerWaitBlank();
        ExecuteBlocks(gStageFrameCount == frame ? BLOCKS_PER_BLANK : BLOCKS_IN_PLAY);
        frame = gStageFrameCount;
    }
    return NULL;
}

void WarmupInit(void) {
    kthread_attr_t attributes = {0};

    if (!IsEmulator()) {
        return;
    }
    if (!LoadFile()) {
        free(gWarmupFile);
        gWarmupFile = NULL;
        return;
    }
    TimerStart();
    if (!FindTime()) {
        Finish();
        return;
    }
    ExecuteBlocks(BLOCKS_AT_START);
    attributes.create_detached = true;
    attributes.stack_size = WARMUP_STACK;
    attributes.prio = WARMUP_PRIORITY;
    attributes.label = "warmup";
    thd_create_ex(&attributes, WarmupThread, NULL);
}
