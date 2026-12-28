#ifndef SOUND_H
#define SOUND_H
#include "mine.h"
enum { RATE=44100, TICKS=RATE*20, KEY_VOICES=4 };
typedef struct {
    float step, phase, partial, ratio, level, decay, click;
} KeyVoice;
typedef struct {
    int pos, age, direction, life, manual_age;
    KeyVoice voices[KEY_VOICES];
    unsigned next_voice;
    uint32_t hits, noise;
    float phase, overtone, step, body, ring, grit, decay, dust;
    float ratio, tail, rebound, scrape, low;
} Engine;
void set_life(Engine *e,int life);
void pick(Engine *e,int key,int velocity,int preset,int speed);
Scene engine_scene(int pos,int life,int manual_age);
/* Speed in twentieths, pitch in percent. Zero-initialize before playback. */
int16_t next_sample(Engine *e, int speed, int pitch, int workers, int preset);
#endif
