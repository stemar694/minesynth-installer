#ifndef SOUND_H
#define SOUND_H
#include "mine.h"
enum { RATE=44100, TICKS=RATE*20 };
typedef struct {
    int pos, age, direction;
    uint32_t hits, noise;
    float phase, overtone, step, body, ring, grit, decay, dust;
    float ratio, tail, rebound, scrape, low;
} Engine;
/* Speed in twentieths, pitch in percent. Zero-initialize before playback. */
int16_t next_sample(Engine *e, int speed, int pitch, int workers, int preset);
#endif
