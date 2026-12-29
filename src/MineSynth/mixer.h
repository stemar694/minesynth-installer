/* FM-1 only. Build the waveform and impact caches before audio starts.
   Phases wrap at 2^32, amplitudes are Q15 with 8 extra decay bits. */
#include "hall.h"
static Hall hall;
static int wet;
enum { WAVE=1024, AUTO=KEY_VOICES };
/* Keep the same 128 KiB PCM budget. Allocate long tails to ringing tools. */
static int16_t samples[65536], *texture[TOOLS], table[4][WAVE];
static int lengths[TOOLS]={5120,3840,5120,8192,3840,5120,5120,8192,3840,5120,8192,3840};
static uint32_t increments[128], base_step[STONES];
static int damping[STONES], brightness[STONES];
typedef struct { uint32_t phase, step; const int16_t *wave; int amp, loss; Ramp ramp; } Osc;
static Osc osc[KEY_VOICES+1];
static Ramp contact_ramp;
static int tex_at, tex_end, tex_gain, tex_rate;
static int16_t *contact_pcm;
static unsigned variation;
static unsigned slot;

static void prepare_audio(void)
{


    for (int k=0;k<128;k++)
        increments[k]=(uint32_t)(key_step(k)*2147483648.f);
    for (int i=0;i<STONES;i++) {
        Engine tap={.pos=TICKS-20};
        next_sample(&tap,20,100,1,i);
        base_step[i]=(uint32_t)(tap.step*(2147483648.f/1.014f));
        damping[i]=(int)((1.f-tap.decay)*65536.f);
        brightness[i]=(int)(72.f+tap.grit*200.f);
    }
    for (int i=0;i<WAVE;i++) {
        float x=(i<WAVE/2 ? i : i-WAVE)*(2.f/WAVE);
        float y=4.f*x*(1.f-(x<0 ? -x : x));
        for (int j=0;j<4;j++) table[j][i]=(int16_t)(28000.f*timbre(y,j));
    }
    int offset=0;
    for (int tool=0;tool<TOOLS;tool++) {
        int length=lengths[tool];
        texture[tool]=samples+offset;
        offset+=length;
        Contact c;
        start_contact(&c,tool,4389u+tool*3769u);
        for (int i=0;i<length;i++) {
            int sample=contact_frame(&c);
            if (i>length-512) sample=sample*(length-i)/512;
            texture[tool][i]=(int16_t)sample;
        }
    }
}

static void trigger(int index,uint32_t step,int velocity,int stone,int hit,int tool)
{
    Osc *v=&osc[index];
    velocity=(velocity*accent(&engine.seq)+63)/64;
    contact_ramp=v->ramp=onset(engine.seq.patch.attack);
    v->phase=0;
    v->step=step;
    const Patch *patch=&engine.seq.patch;
    int power=strength(patch,(hit-1)%workers);
    velocity=(velocity*power+4)/8;
    v->wave=table[resonator(patch,stone)];
    v->amp=velocity*54*256;
    v->loss=damping[stone]+9*hit/engine.life;
    tex_at=0;
    contact_pcm=texture[tool];
    variation=variation*1664525u+1013904223u;
    /* Q8 playback varies with rock hardness, damage and contact point. */
    tex_rate=229+(brightness[stone]-72)+12*hit/engine.life+(variation>>28);
    tex_end=lengths[tool]*256;
    tex_gain=velocity*brightness[stone]/127;
    if (hit==engine.life) tex_gain+=tex_gain/8;
    /* Shape the attack and decay once per strike, outside the RAM loop. */
    if (tool==HAMMER) { v->amp+=v->amp/3; v->loss+=39; tex_gain+=tex_gain/8; }
    if (tool==AXE) { v->loss+=16; tex_gain+=tex_gain/8; }
    if (tool==SWORD) { v->loss=(v->loss+1)/2; tex_gain=tex_gain*9/10; }
    if (tool==CHISEL) { v->loss+=25; tex_gain+=tex_gain/5; }
    if (tool==MAUL) { v->amp+=v->amp/2; tex_rate=tex_rate*3/4; }
    if (tool==DRILL) v->loss+=12;
    if (tool==FORK) v->loss=(v->loss+2)/3;
    if (tool==MACE) { v->amp+=v->amp/3; tex_rate=tex_rate*4/5; }
    if (tool==SAW) { v->loss+=24; tex_gain+=tex_gain/5; }
    if (tool==BELL) v->loss=(v->loss+3)/4;
    if (tool==SPEAR) { v->loss+=31; tex_rate+=27; }
    const Pattern *pat=&engine.seq.patch.pattern;
    tex_gain=tex_gain*pat->grit/(index==AUTO ? 7 : 5);
    tex_rate=tex_rate*(11+power)/19;
    v->amp=v->amp*(8-pat->grit)/4;
    v->loss=(v->loss*(12-pat->decay)+7)/8;
    v->loss=1+((v->loss-1)*(1<<(8-patch->tone.ring)))/16;
}

static uint32_t rock_step(int hit,int stone,int tuning)
{
    /* 1 + 1.4 * (hit/life)^2, with bounded 32-bit intermediates. */
    int size=hit*100/engine.life;
    return (base_step[stone]/10000u)*(100+14*size*size/1000)*tuning;
}

/* The only per-frame work. No flash calls, allocation or division in the
   inner loops. The host can render at most 256 frames per interrupt. */
static int32_t mix[256];
static __attribute__((noinline,section(".ram_text.mix"))) void
mix_frames(int32_t *out,unsigned n,int reverse,uint32_t swell_step,int gain,int rise,int reverse_tool)
{
    for (unsigned i=0;i<n;i++) mix[i]=0;
    for (int k=0;k<=AUTO;k++) {
        Osc *v=&osc[k];
        unsigned phase=v->phase, step=v->step;
        int amp=v->amp, loss=v->loss;
        if (k==AUTO && reverse) {
            for (unsigned i=0;i<n;i++) {
                phase+=swell_step;
                int level=gain>>8;
                mix[i]+=(table[0][phase>>22]*level)>>15;
                if (level) mix[i]+=(texture[reverse_tool][((12000-level)*lengths[reverse_tool])>>14]*level)>>16;
                gain+=rise;
            }
        } else {
            if (amp<256) continue;
            for (unsigned i=0;i<n;i++) {
                phase+=step;
                int level=amp>>8;
                if (v->ramp.gain<FULL_GAIN) level=level*ramp_gain(&v->ramp)>>14;
                else amp-=(((amp>>5)*loss+2047)>>11);
                mix[i]+=(v->wave[phase>>22]*level)>>15;
            }
            v->amp=amp;
        }
        v->phase=phase;
    }
    for (unsigned i=0;i<n;i++) {
        int sample=mix[i];
        if (tex_at<tex_end) {
            int volume=(tex_gain*ramp_gain(&contact_ramp))>>14;
            sample+=(contact_pcm[tex_at>>8]*volume)>>7;
            tex_at+=tex_rate;
        }
        if (engine.roll.age) sample+=roll_frame(&engine.roll);
        sample=sample>23999 ? 23999 : sample< -23999 ? -23999 : sample;
        sample=hall_sample(&hall,sample,wet);
        *out+++=sample;
        *out+++=sample;
    }
}
