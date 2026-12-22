/* Start and system functions of the Dreamcast version. This header needs no other one, so files with the headers of
   KallistiOS and files with those of the game can both use it. */
#ifndef PLATFORM_DC_H
#define PLATFORM_DC_H

/* timer.c: starts the thread that runs the VSync callback of the game */
void TimerInit(void);
/* waits until this callback has run again */
void TimerWaitBlank(void);

/* warmup.c: in an emulator, lets it translate the code of the game before that is needed */
void WarmupInit(void);

/* input.c */
unsigned long InputReadPad(void);

/* gfx.c: called after the VSync callback; clears the screen or draws the last frame again if the game has sent none */
void GfxVBlank(void);
/* gfx.c: called in the interrupt at the start of the vertical blank */
void GfxBlankBegin(void);

/* main_dc.c: stops the program after an error that the game cannot handle; a red screen as on the original */
void PlatformFatalError(void);

#endif /* PLATFORM_DC_H */
