#include "sound.h"

/* Parabolic oscillator, phase in [-1,1). */
static float wave(float *phase,float step)
{
    float x=*phase+step;
    if (x>=1.f) x-=2.f;
    *phase=x;
    return 4.f*x*(1.f-(x<0 ? -x : x));
}

/* Odd and even harmonics of the parabolic fundamental. */
float timbre(float x,int shape)
{
    float square=x*x;
    if (shape==1) return x*(2.5f-2.f*square);
    if (shape==2) return .6f*x+.75f*(square-.533333f);
    if (shape==3) return x*(4.f-4.f*square*(2.f-square));
    return x;
}

static float tone(const Material *m,float hit,int pitch)
{
    return m->base*(1.f+.014f*hit*hit)*pitch*(.02f/RATE);
}

static int lifespan(const Engine *e) { return e->life ? e->life : HITS; }

void reward(Engine *e,int hit,int workers)
{
    int worker=(hit-1)%workers;
    int total=e->xp[worker]+(hit==lifespan(e) ? 4 : 1);
    e->xp[worker]=total>MAX_XP ? MAX_XP : total;
}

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
float key_step(int key)
{
    static const float hz[12]={
        8.175799f,8.661957f,9.177024f,9.722718f,10.300861f,10.913382f,
        11.562326f,12.249857f,12.978272f,13.75f,14.567618f,15.433853f
    };
    return hz[key%12]*(1u<<(key/12))*(2.f/RATE);
}

/* One contact surface shared by the pitched voices. A short hard tap
   excites a damped metal mode. Scattered chips re-excite it more softly. */
static void strike(Engine *e,int preset,int final,float gain,int tool)
{
    const Material *m=&rock[preset];
    if (e->seq.patch.pattern.length) gain*=e->seq.patch.pattern.grit*.25f;
    e->surface_ramp=onset(e->seq.patch.attack);
    start_contact(&e->contact,tool,e->noise);
    unsigned seed=e->noise>>16;
    e->impact=(Impact){
        .grit=.85f,.metal=.24f,.amp=gain*(.52f+m->noise),
        .mass=final ? .75f : .45f,.chips=final ? 11u : 3u,
        .next=340u+seed%380u,.mode=m->mode+(seed%19)*.001f
    };
}

static float surface(Engine *e)
{
    Impact *s=&e->impact;
    if (!s->chips && s->age>s->next+3200u && e->contact.age>=CONTACT_FRAMES) return 0.f;
    if (!s->amp) return 0.f;
    e->noise=e->noise*1664525u+1013904223u;
    float n=(int)(e->noise>>16)*(1.f/32768.f)-1.f;
    if (++s->age==s->next && s->chips) {
        s->chips--;
        s->grit=s->mass;
        s->metal=.15f*s->mass;
        s->mass*=.82f;
        if (s->chips) s->next+=510u+((e->noise>>16)%1960u);
    }
    s->low+=.21f*(n-s->low);
    float ring=s->mode*s->a-.995f*s->b+s->metal;
    s->b=s->a;
    s->a=ring;
    s->metal=0.f;
    float out=s->grit*(n+1.4f*s->low)+.48f*ring;
    s->grit*=.988f;
    float tool=contact_frame(&e->contact)*(1.f/12500.f);
    return s->amp*(.48f*out+tool);
}

int advance_pick(Engine *e,int speed)
{
    int life=lifespan(e);
    int hit=e->pos/TICKS+1;
    if (hit>life) hit=1;
    /* In reverse, leave room before the next automatic undo. */
    e->pos=hit*TICKS+(speed<0 ? TICKS/2 : 0);
    e->manual_age=1;
    e->hits++;
    return hit;
}

void pick(Engine *e,int key,int velocity,int preset,int speed,int workers)
{
    if (velocity<=0 || velocity>127 || key<0 || key>127) return;
    int life=lifespan(e);
    int hit=advance_pick(e,speed);
    reward(e,hit,workers);
    preset=sequence_hit(&e->seq,preset,0);
    const Material *m=&rock[preset];
    KeyVoice *v=&e->voices[e->next_voice++%KEY_VOICES];
    float gain=velocity*accent(&e->seq)*(1.f/(64*127));
    gain*=strength(&e->seq.patch,(hit-1)%workers)*.125f;
    *v=(KeyVoice){.shape=resonator(&e->seq.patch,preset),.ramp=onset(e->seq.patch.attack),
        .step=key_step(e->seq.patch.stone_tune ? stone_key(key,preset) : key),.level=gain,
        .decay=m->decay-.00014f*hit/life};
    int tool=e->tools[(hit-1)%workers];
    if (tool==HAMMER) v->decay-=.0006f;
    if (tool==AXE) v->decay-=.00025f;
    if (tool==SWORD) v->decay=(v->decay+1.f)*.5f;
    if (e->seq.patch.pattern.length)
        v->decay=1.f-(1.f-v->decay)*(12-e->seq.patch.pattern.decay)*.125f;
    if (e->seq.patch.pattern.length) {
        v->decay=1.f-(1.f-v->decay)*(1u<<(8-e->seq.patch.tone.ring))/16.f;
        v->level*=(8-e->seq.patch.pattern.grit)*.25f;
    }
    strike(e,preset,hit==life,gain,tool);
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
    if (impact) {
        ++e->hits;
        preset=sequence_hit(&e->seq,preset,delta<0);
        m=&rock[preset];
    }

    if (delta && (delta<0 ? -1 : 1)!=e->direction) {
        e->direction=delta<0 ? -1 : 1;
        if (delta<0 && !e->manual_age) e->impact.amp=0.f;
        e->body=e->ring=e->grit=e->scrape=0.f;
    }
    if (delta<0) {
        /* Distance to the next reverse crossing. At high rates shorten the
           swell to one strike interval so it never spans two workers. */
        int distance=e->pos-after*TICKS;
        int span=-delta*(RATE/4);
        if (span>TICKS) span=TICKS;
        if (!after || distance>=span) return 0;
        m=&rock[sequence_stone(&e->seq,preset,1)];
        float t=1.f-(float)distance/span;
        float step=tone(m,after*(10.f/life),pitch)*(.45f+.55f*t*t);
        e->noise=e->noise*1664525u+1013904223u;
        float wind=(int)(e->noise>>16)*(1.f/32768.f)-1.f;
        float y=.43f*wave(&e->phase,step)+.19f*wave(&e->overtone,step*m->ratio)
                +wind*t*(after==life ? .31f : m->noise*.55f);
        return (int16_t)(y*t*t*21000.f*strength(&e->seq.patch,(after-1)%workers)*.125f);
    }
    if (impact) {
        reward(e,hit,workers);
        int tool=e->tools[(hit-1)%workers];
        float level=accent(&e->seq)*(1.f/64.f);
        level*=strength(&e->seq.patch,(hit-1)%workers)*.125f;
        e->shape=resonator(&e->seq.patch,preset);
        strike(e,preset,hit==life,level,tool);
        e->phase=e->overtone=0.f;
        e->step=tone(m,hit*(10.f/life),pitch);
        e->ratio=m->ratio;
        e->body_ramp=onset(e->seq.patch.attack);
        e->body=.25f;
        e->ring=.14f;
        e->grit=hit==life ? .25f : m->noise*.65f;
        e->decay=m->decay-.00014f*hit/life;
        if (tool==HAMMER) { e->body*=1.4f; e->decay-=.0006f; }
        if (tool==AXE) e->decay-=.00025f;
        if (tool==SWORD) { e->ring*=1.7f; e->decay=(1.f+e->decay)*.5f; }
        if (e->seq.patch.pattern.length)
            e->decay=1.f-(1.f-e->decay)*(12-e->seq.patch.pattern.decay)*.125f;
        if (e->seq.patch.pattern.length) {
            level*=(8-e->seq.patch.pattern.grit)*.25f;
            e->decay=1.f-(1.f-e->decay)*(1u<<(8-e->seq.patch.tone.ring))/16.f;
        }
        e->ring*=level;
        e->body*=level;
        e->grit*=level;
        e->tail=m->tail;
        e->dust=hit==life ? .99979f : preset==4 ? .99925f : .995f;
        e->rebound=m->rebound*level;
        e->age=0;
        e->scrape=0.f;
    }
    if (e->body+e->grit+e->ring+e->scrape<.00002f) return 0;
    /* A second, quieter chip follows the initial tool impact by 24 ms. */
    if (++e->age==1058) e->scrape=e->rebound;
    e->noise=e->noise*1664525u+1013904223u;
    float n=(int)(e->noise>>16)*(1.f/32768.f)-1.f;
    e->low+=.36f*(n-e->low);
    float y=e->body*timbre(wave(&e->phase,e->step*(1.f+e->grit)),e->shape)
           +e->ring*wave(&e->overtone,e->step*e->ratio)
           +e->grit*n+e->scrape*e->low;
    if (e->body_ramp.gain<FULL_GAIN) y*=ramp_gain(&e->body_ramp)/16384.f;
    else e->body*=e->decay;
    e->ring*=e->tail;
    e->grit*=e->dust;
    e->scrape*=.998f;
    return (int16_t)(y>1.f ? 24000 : y< -1.f ? -24000 : y*24000.f);
}

int16_t next_sample(Engine *e,int speed,int pitch,int workers,int preset)
{
    if (e->manual_age && e->manual_age<RATE/3) ++e->manual_age;
    if (speed && e->manual_age>=RATE/3) e->manual_age=0;
    int mixed=automatic(e,speed,pitch,workers,preset);
    for (int i=0;i<KEY_VOICES;i++) {
        KeyVoice *v=&e->voices[i];
        if (v->level<.00005f) continue;
        float level=v->level;
        if (v->ramp.gain<FULL_GAIN) level*=ramp_gain(&v->ramp)/16384.f;
        else v->level*=v->decay;
        mixed+=(int)(level*timbre(wave(&v->phase,v->step),v->shape)*9400.f);
    }
    mixed+=(int)(surface(e)*12500.f*(ramp_gain(&e->surface_ramp)/16384.f))+roll_frame(&e->roll);
    return (int16_t)(mixed>24000 ? 24000 : mixed< -24000 ? -24000 : mixed);
}
