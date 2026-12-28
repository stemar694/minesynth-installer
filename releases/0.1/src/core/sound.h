#ifndef SOUND_H
#define SOUND_H
#include "mine.h"
enum { RATE=44100, TICKS=RATE*20 };
typedef struct {
    int pos; uint32_t hits;
    uint32_t noise;
    float phase, overtone, step, body, ring, grit, decay, dust;
} Engine;
/* Zero-initialize before playback. Speed in twentieths, pitch in percent. */
int16_t next_sample(Engine *e, int speed, int pitch);
#endif
