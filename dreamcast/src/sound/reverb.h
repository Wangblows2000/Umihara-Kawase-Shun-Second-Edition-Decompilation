/* Reverb of the music, a program of the DSP of the AICA. */
#ifndef DC_REVERB_H
#define DC_REVERB_H

typedef enum { REVERB_STUDIO, REVERB_HALL } ReverbType;

void ReverbInit(void);
void ReverbSetType(ReverbType type);
void ReverbSetVolume(int volume);

/* AICA_DSP_SEND for a voice with this AICA_DIRECT_SEND */
unsigned int ReverbSend(unsigned int directSend);

#endif /* DC_REVERB_H */
