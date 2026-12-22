/* Waveforms of the instrument banks and sound effects in the sound memory. */
#ifndef DC_SAMPLE_H
#define DC_SAMPLE_H

#include "voice.h"

/* Loads a waveform of size bytes in the ADPCM format of the banks. Size 0 gives a sample without sound. */
void SampleLoad(Sample *sample, const unsigned char *data, int size);
void SampleFree(Sample *sample);

/* Reads a file of the disc; the name has the form of the original. Tries again until it succeeds. The caller
   frees the memory. */
unsigned char *SampleReadFile(const char *name, int *size);

#endif /* DC_SAMPLE_H */
