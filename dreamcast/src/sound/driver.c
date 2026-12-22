/* Start of the sound driver of KallistiOS, the program of the sound processor.

   The driver enables its timer interrupt with "msr CPSR_c, r0", which writes the lowest byte of the status register only.
   Flycast up to version 2.5 knows this instruction just in the form that writes the flags as well. There the interrupt
   stayed off: time stood still for the driver, so streams never went on. The flags do not matter at this place, so the
   form that all emulators and the console know is put into the program before it is sent. */
#include <dc/sound/stream.h>
#include <string.h>

#include "sound_dc.h"

#define MSR_CONTROL 0xE121F000       /* msr CPSR_c, register */
#define MSR_CONTROL_FLAGS 0xE129F000 /* msr CPSR_fc, register */
#define REGISTER_MASK 0xF

/* snd_stream_drv.c of KallistiOS; in main memory, so it can be written */
extern const int snd_stream_drv_size;
extern unsigned char snd_stream_drv_data[];

void SoundDriverStart(void) {
    unsigned int code;
    int i;

    for (i = 0; i + (int)sizeof(code) <= snd_stream_drv_size; i += sizeof(code)) {
        memcpy(&code, &snd_stream_drv_data[i], sizeof(code));
        if ((code & ~REGISTER_MASK) == MSR_CONTROL) {
            code = MSR_CONTROL_FLAGS | (code & REGISTER_MASK);
            memcpy(&snd_stream_drv_data[i], &code, sizeof(code));
        }
    }
    snd_stream_init();
}
