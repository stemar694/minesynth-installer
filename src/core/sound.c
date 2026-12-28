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

static float tone(const Material *m,float hit,int pitch)
{
    return m->base*(1.f+.014f*hit*hit)*pitch*(.02f/RATE);
}

static int lifespan(const Engine *e) { return e->life ? e->life : HITS; }

void set_life(Engine *e,int life)
{
    life=life<1 ? 1 : life>MAX_LIFE ? MAX_LIFE : life;
    int old=lifespan(e);
    if (life!=old) {
        /* Retain fractional timing and proportion of damage without a strike. */
        int hits=e->pos/TICKS;
        e->pos=(hits*life/old)*TICKS+e->pos%TICKS;
        e->manual_age=0;
    }
    e->life=life;
}

/* Twelve equal-tempered notes at octave -1, scaled once per key press. */
static float key_step(int key)
{
    static const float hz[12]={
        8.175799f,8.661957f,9.177024f,9.722718f,10.300861f,10.913382f,
        11.562326f,12.249857f,12.978272f,13.75f,14.567618f,15.433853f
    };
    return hz[key%12]*(1u<<(key/12))*(2.f/RATE);
}

void pick(Engine *e,int key,int velocity,int preset,int speed)
{
    if (velocity<=0 || velocity>127 || key<0 || key>127) return;
    int life=lifespan(e);
    int hit=e->pos/TICKS+1;
    if (hit>life) hit=1;
    /* In reverse, leave room before the next automatic undo. */
    e->pos=hit*TICKS+(speed<0 ? TICKS/2 : 0);
    e->manual_age=1;
    e->hits++;
    const Material *m=&rock[preset];
    KeyVoice *v=&e->voices[e->next_voice++%KEY_VOICES];
    float gain=velocity*(1.f/127.f);
    *v=(KeyVoice){.step=key_step(key),.level=gain,
        .decay=m->decay-.00014f*hit/life,.ratio=m->ratio,
        .click=gain*(hit==life ? .44f : m->noise)};
    /* Keep bright upper partials below Nyquist. */
    while (v->ratio*v->step>=.98f) v->ratio*=.5f;
}

Scene engine_scene(int pos,int life,int manual_age)
{
    Scene s=rock_scene((float)(pos/TICKS),life);
    s.phase=(float)(pos%TICKS)/TICKS;
    if (s.hits==life) s.debris=s.phase;
    if (manual_age && s.hits) {
        float t=(manual_age-1)*(1.f/(RATE/3));
        s.phase=t*.6f;
        s.debris=t;
    }
    return s;
}

static int16_t automatic(Engine *e,int speed,int pitch,int workers,int preset)
{
    const Material *m=&rock[preset];
    int life=lifespan(e);
    int delta=speed*workers;
    int before=e->pos/TICKS;
    e->pos+=delta;
    if (e->pos<0) e->pos+=(life+1)*TICKS;
    if (e->pos>=(life+1)*TICKS) e->pos-=(life+1)*TICKS;
    int after=e->pos/TICKS;
    int hit=delta<0 ? before : after;
    int impact=before!=after && hit;
    if (before!=after) e->manual_age=0;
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
        float step=tone(m,after*(10.f/life),pitch)*(.45f+.55f*t*t);
        e->noise=e->noise*1664525u+1013904223u;
        float wind=(int)(e->noise>>16)*(1.f/32768.f)-1.f;
        float y=.43f*wave(&e->phase,step)+.19f*wave(&e->overtone,step*m->ratio)
                +wind*t*(after==life ? .31f : m->noise*.55f);
        return (int16_t)(y*t*t*24000.f);
    }
    if (impact) {
        e->phase=e->overtone=0.f;
        e->step=tone(m,hit*(10.f/life),pitch);
        e->ratio=m->ratio;
        e->body=.33f;
        e->ring=.23f;
        e->grit=hit==life ? .39f : m->noise;
        e->decay=m->decay-.00014f*hit/life;
        e->tail=m->tail;
        e->dust=hit==life ? .99979f : preset==4 ? .99925f : .995f;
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

int16_t next_sample(Engine *e,int speed,int pitch,int workers,int preset)
{
    if (e->manual_age && e->manual_age<RATE/3) ++e->manual_age;
    if (speed && e->manual_age>=RATE/3) e->manual_age=0;
    int mixed=automatic(e,speed,pitch,workers,preset);
    for (int i=0;i<KEY_VOICES;i++) {
        KeyVoice *v=&e->voices[i];
        if (v->level<.00005f) continue;
        e->noise=e->noise*1664525u+1013904223u;
        float noise=(int)(e->noise>>16)*(1.f/32768.f)-1.f;
        float y=v->level*(.65f*wave(&v->phase,v->step)
                         +.18f*wave(&v->partial,v->step*v->ratio))
                +v->click*noise;
        v->level*=v->decay;
        v->click*=.994f;
        mixed+=(int)(y*12000.f);
    }
    return (int16_t)(mixed>30000 ? 30000 : mixed< -30000 ? -30000 : mixed);
}
