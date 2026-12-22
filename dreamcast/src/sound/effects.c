/* Sound effects, on the two voices behind those of the music. They are started by the game thread, which the
   sequencer can interrupt, so here the voices are only touched with interrupts off. */
#include <kos/irq.h>
#include <stddef.h>
#include "sample.h"
#include "sound_dc.h"
#include "voice.h"

/* results of SpuGetKeyStatus as in include/psyq/libspu.h */
#define STATUS_OFF 0
#define STATUS_ON 1
#define STATUS_RELEASE 2
#define STATUS_ENDED 3

/* envelope of all sound effects: full volume at once, then a linear release of 12 ms */
#define EFFECT_ADSR1 0x000F
#define EFFECT_ADSR2 0x0008

#define NOTE_CENTER 0x40 /* note for the pitch 0x1000 */

unsigned short _spu_note2pitch(short centerNote, short centerFine, short note, short fine);
void SpuSetKey(long isOn, unsigned long voices);
long SpuGetKeyStatus(unsigned long voice);

static Sample gEffectSamples[SOUND_EFFECT_MAX];

void SoundEffectLoad(short index, const void *data, int size) {
    SampleLoad(&gEffectSamples[index], data, size);
}

/* note: number of the note in the high byte, 1/128 in the low one */
void SoundEffectPlay(short voice, short sample, short note, short volume) {
    irq_disable_scoped();

    VoiceSetSample(voice, &gEffectSamples[sample]);
    VoiceSetEnvelope(voice, EFFECT_ADSR1, EFFECT_ADSR2);
    VoiceSetVolume(voice, volume, volume);
    VoiceSetPitch(voice, _spu_note2pitch(NOTE_CENTER, 0, note >> 8, note & 0xFF));
    VoiceKeyOn(1 << voice);
}

/* The game only uses it for key off. */
void SpuSetKey(long isOn, unsigned long voices) {
    irq_disable_scoped();

    if (isOn) {
        VoiceKeyOn(voices);
    } else {
        VoiceKeyOff(voices);
    }
}

/* State of one voice, up to date also if the sequencer does not run. */
long SpuGetKeyStatus(unsigned long voice) {
    int index = __builtin_ctz(voice);
    irq_disable_scoped();

    VoiceUpdate();
    if (VoiceIsKeyed(index)) {
        return VoiceGetEnvelope(index) != 0 ? STATUS_ON : STATUS_ENDED;
    }
    return VoiceGetEnvelope(index) != 0 ? STATUS_RELEASE : STATUS_OFF;
}
