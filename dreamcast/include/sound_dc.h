/* Sound functions of the Dreamcast version that shared files call. This header needs no other one. */
#ifndef SOUND_DC_H
#define SOUND_DC_H

#define SOUND_EFFECT_MAX 24

/* sound/driver.c: starts the program of the sound processor; nothing happens if it runs already. */
void SoundDriverStart(void);

/* sound/effects.c. data: a waveform as in U3SE.BIN, size in bytes; voice: SE_FIRST_VOICE + n */
void SoundEffectLoad(short index, const void *data, int size);
void SoundEffectPlay(short voice, short sample, short note, short volume);

/* sound/manager.c: opens the instrument bank with this header and loads its waveforms. name as in kMusicVabNames.
   Returns the number of the bank. */
short SoundBankLoad(const char *name, void *vabHeader);

#endif /* SOUND_DC_H */
