/* Voices of the music and of the sound effects on channels of the AICA. The arguments have the units of the
   music data: volumes 0-0x3FFF, pitch 0x1000 = 44.1 kHz, envelopes in the packed form of the instrument banks. */
#ifndef DC_VOICE_H
#define DC_VOICE_H

#define VOICE_COUNT 24

/* 16 bit samples in the sound memory */
typedef struct {
    unsigned int address;
    int length;    /* the loop ends here too */
    int loopStart; /* -1 = no loop */
} Sample;

void VoiceInit(void);
void VoiceSetSample(int voice, const Sample *sample);
void VoiceSetVolume(int voice, int left, int right);
void VoiceSetPitch(int voice, int pitch);
void VoiceSetEnvelope(int voice, int adsr1, int adsr2);
void VoiceSetReverb(unsigned int voices);

/* Starts voices, all at the same sample; the values above count from here on, except volume and pitch, which
   can change at any time. */
void VoiceKeyOn(unsigned int voices);
void VoiceKeyOff(unsigned int voices);
/* without the release phase */
void VoiceStop(unsigned int voices);

/* Moves all envelopes on to the present time. To be called in each frame. None of these functions may interrupt
   another one. */
void VoiceUpdate(void);

/* Envelope 0-0x7FFF; 0 = the voice is silent. */
int VoiceGetEnvelope(int voice);

/* The voice was started, and neither has VoiceKeyOff followed nor has it ended by itself. */
int VoiceIsKeyed(int voice);

#endif /* DC_VOICE_H */
