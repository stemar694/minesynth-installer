#include "sound.h"

/* Parabolic oscillator, phase in [-1,1). */
static float wave(float *phase,float step)
{
    float x=*phase+step;
    if (x>=1.f) x-=2.f;
    *phase=x;
    return 4.f*x*(1.f-(x<0 ? -x : x));
}

int16_t next_sample(Engine *e,int speed,int pitch)
{
    int before=e->pos/TICKS;
    e->pos+=speed;
    if (e->pos<0) e->pos+=(HITS+1)*TICKS;
    if (e->pos>=(HITS+1)*TICKS) e->pos-=(HITS+1)*TICKS;
    int after=e->pos/TICKS;
    int hit=speed<0 ? before : after;
    if (before!=after && hit) {
        ++e->hits;
        e->phase=e->overtone=0.f;
        e->step=(110.f+hit*hit*5.f)*pitch*(.02f/RATE);
        e->body=.38f;
        e->ring=.23f;
        e->grit=hit==HITS ? .34f : .19f;
        e->decay=.99988f-.000029f*hit;
        e->dust=hit==HITS ? .99979f : .996f;
    }
    if (e->body+e->grit<.00002f) return 0;
    e->noise=e->noise*1664525u+1013904223u;
    float n=(int)(e->noise>>16)*(1.f/32768.f)-1.f;
    float y=e->body*wave(&e->phase,e->step)
           +e->ring*wave(&e->overtone,e->step*2.71f)+e->grit*n;
    e->body*=e->decay;
    e->ring*=.99931f;
    e->grit*=e->dust;
    return (int16_t)(y*24000.f);
}
