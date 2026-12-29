#ifndef SOUND_H
#define SOUND_H
#include "mine.h"
#include "contact.h"
enum { RATE=44100, TICKS=RATE*20, KEY_VOICES=4 };
typedef struct {
    float step, phase, level, decay;
} KeyVoice;
typedef struct {
    unsigned age, next, chips;
    float grit, mass, metal, a, b, low, amp, mode;
} Impact;
typedef struct {
    Impact impact;
    Contact contact;
    Roll roll;
    Sequence seq;
    uint8_t tools[MAX_WORKERS];
    volatile uint8_t xp[MAX_WORKERS];
    int pos, age, direction, life, manual_age;
    KeyVoice voices[KEY_VOICES];
    unsigned next_voice;
    uint32_t hits, noise;
    float phase, overtone, step, body, ring, grit, decay, dust;
    float ratio, tail, rebound, scrape, low;
} Engine;
void reward(Engine *e,int hit,int workers);
void set_life(Engine *e,int life);
float key_step(int key);
int advance_pick(Engine *e,int speed);
void pick(Engine *e,int key,int velocity,int preset,int speed,int workers);
Scene engine_scene(int pos,int life,int manual_age);
/* Speed in twentieths, pitch in percent. Zero-initialize before playback. */
int16_t next_sample(Engine *e, int speed, int pitch, int workers, int preset);
#endif
