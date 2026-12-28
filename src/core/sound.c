#include "sound.h"

/* Parabolic oscillator, phase in [-1,1). */
static float wave(float *phase,float step)
{
    float x=*phase+step;
    if (x>=1.f) x-=2.f;
    *phase=x;
    return 4.f*x*(1.f-(x<0 ? -x : x));
}

typedef struct {
    float base, ratio, decay, tail, noise, rebound;
} Material;

/* Fundamental, pick resonance, body/metal damping, grit and second chip. */
static const Material rock[STONES] = {
    {185.f, 4.19f, .99930f, .9987f, .31f, .21f},
    { 78.f, 2.37f, .99970f, .9991f, .14f, .06f},
    {305.f, 3.11f, .99989f, .9998f, .06f, .03f},
    {426.f, 4.56f, .99949f, .9996f, .20f, .12f},
    {118.f, 1.53f, .99978f, .9994f, .36f, .15f}
};

static float tone(const Material *m,int hit,int pitch)
{
    return m->base*(1.f+.014f*hit*hit)*pitch*(.02f/RATE);
}

int16_t next_sample(Engine *e,int speed,int pitch,int workers,int preset)
{
    const Material *m=&rock[preset];
    int delta=speed*workers;
    int before=e->pos/TICKS;
    e->pos+=delta;
    if (e->pos<0) e->pos+=(HITS+1)*TICKS;
    if (e->pos>=(HITS+1)*TICKS) e->pos-=(HITS+1)*TICKS;
    int after=e->pos/TICKS;
    int hit=delta<0 ? before : after;
    int impact=before!=after && hit;
    if (impact) ++e->hits;

    if (delta && (delta<0 ? -1 : 1)!=e->direction) {
        e->direction=delta<0 ? -1 : 1;
        e->body=e->ring=e->grit=e->scrape=0.f;
    }
    if (delta<0) {
        /* Distance to the next reverse crossing. At high rates shorten the
           swell to one strike interval so it never spans two workers. */
        int distance=e->pos-after*TICKS;
        int span=-delta*(RATE/4);
        if (span>TICKS) span=TICKS;
        if (!after || distance>=span) return 0;
        float t=1.f-(float)distance/span;
        float step=tone(m,after,pitch)*(.45f+.55f*t*t);
        e->noise=e->noise*1664525u+1013904223u;
        float wind=(int)(e->noise>>16)*(1.f/32768.f)-1.f;
        float y=.43f*wave(&e->phase,step)+.19f*wave(&e->overtone,step*m->ratio)
                +wind*t*(after==HITS ? .31f : m->noise*.55f);
        return (int16_t)(y*t*t*24000.f);
    }
    if (impact) {
        e->phase=e->overtone=0.f;
        e->step=tone(m,hit,pitch);
        e->ratio=m->ratio;
        e->body=.33f;
        e->ring=.23f;
        e->grit=hit==HITS ? .39f : m->noise;
        e->decay=m->decay-.000014f*hit;
        e->tail=m->tail;
        e->dust=hit==HITS ? .99979f : preset==4 ? .99925f : .995f;
        e->rebound=m->rebound;
        e->age=0;
        e->scrape=0.f;
    }
    if (e->body+e->grit+e->ring+e->scrape<.00002f) return 0;
    /* A second, quieter chip follows the initial tool impact by 24 ms. */
    if (++e->age==1058) e->scrape=e->rebound;
    e->noise=e->noise*1664525u+1013904223u;
    float n=(int)(e->noise>>16)*(1.f/32768.f)-1.f;
    e->low+=.36f*(n-e->low);
    float y=e->body*wave(&e->phase,e->step*(1.f+e->grit))
           +e->ring*wave(&e->overtone,e->step*e->ratio)
           +e->grit*n+e->scrape*e->low;
    e->body*=e->decay;
    e->ring*=e->tail;
    e->grit*=e->dust;
    e->scrape*=.998f;
    return (int16_t)(y*24000.f);
}
