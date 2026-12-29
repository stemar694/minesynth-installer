#ifndef SOUND_H
#define SOUND_H
#include "mine.h"
#include "contact.h"
enum { RATE=44100, TICKS=RATE*20, KEY_VOICES=4 };
/* Q24 linear gain. Compute the slope once at note-on. */
typedef struct { int gain, delta; } Ramp;
#define FULL_GAIN (1<<24)
static inline Ramp onset(int ms)
{
    int frames=(ms*441+5)/10;
    return frames ? (Ramp){0,FULL_GAIN/frames} : (Ramp){FULL_GAIN,0};
}
static inline __attribute__((always_inline)) int ramp_gain(Ramp *r)
{
    int g=r->gain;
    if (g<FULL_GAIN) {
        r->gain+=r->delta;
        if (r->gain>=FULL_GAIN) r->gain=FULL_GAIN;
    }
    return g>>10;
}
typedef struct {
    Ramp ramp;
    int shape;
    float step, phase, level, decay;
} KeyVoice;
typedef struct {
    unsigned age, next, chips;
    float grit, mass, metal, a, b, low, amp, mode;
} Impact;
typedef struct {
    Ramp body_ramp, surface_ramp;
    Impact impact;
    Contact contact;
    Roll roll;
    Sequence seq;
    uint8_t tools[MAX_WORKERS];
    volatile uint8_t xp[MAX_WORKERS];
    int shape;
    int pos, age, direction, life, manual_age;
    KeyVoice voices[KEY_VOICES];
    unsigned next_voice;
    uint32_t hits, noise;
    float phase, overtone, step, body, ring, grit, decay, dust;
    float ratio, tail, rebound, scrape, low;
} Engine;
/* Voice zero follows material. The other choices lock the resonator. */
static inline int resonator(const Patch *p,int stone)
{
    if (!p->pattern.length) return 0;
    return p->tone.voice ? p->tone.voice-1 : (stone+stone/4)%4;
}
static inline int strength(const Patch *p,int worker)
{
    return p->pattern.length ? 2+p->motion[worker].force : 8;
}
float timbre(float wave,int shape);
void reward(Engine *e,int hit,int workers);
void set_life(Engine *e,int life);
float key_step(int key);
int advance_pick(Engine *e,int speed);
void pick(Engine *e,int key,int velocity,int preset,int speed,int workers);
Scene engine_scene(int pos,int life,int manual_age);
/* Speed in twentieths, pitch in percent. Zero-initialize before playback. */
int16_t next_sample(Engine *e, int speed, int pitch, int workers, int preset);
#endif
