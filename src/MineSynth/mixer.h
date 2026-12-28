/* FM-1 only. Build the waveform and impact caches before audio starts.
   Phases wrap at 2^32, amplitudes are Q15 with 8 extra decay bits. */
enum { TEXTURE=16384, WAVE=1024, AUTO=KEY_VOICES };
static int16_t texture[TEXTURE], table[WAVE];
static uint32_t increments[128], base_step[STONES];
static int damping[STONES], brightness[STONES];
typedef struct { uint32_t phase, step; int amp, loss; } Osc;
static Osc osc[KEY_VOICES+1];
static int tex_at, tex_end, tex_gain;
static unsigned slot;

static void prepare_audio(void)
{
    Engine seed={.life=1};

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
        table[i]=(int16_t)(32767.f*4.f*x*(1.f-(x<0 ? -x : x)));
    }
    /* Only the shared metal and chip response, no pitched key tails. */
    pick(&seed,69,127,0,0,1);
    seed.voices[0].level=0.f;
    for (int i=0;i<TEXTURE;i++)
        texture[i]=next_sample(&seed,0,100,1,0);
}

static void trigger(int index,uint32_t step,int velocity,int stone,int hit,int tool)
{
    Osc *v=&osc[index];
    velocity=(velocity*accent(&engine.seq)+63)/64;
    v->phase=0;
    v->step=step;
    v->amp=velocity*72*256;
    v->loss=damping[stone]+9*hit/engine.life;
    tex_at=0;
    tex_end=hit==engine.life ? TEXTURE : 4608;
    tex_gain=velocity*brightness[stone]/127;
    /* Shape the attack and decay once per strike, outside the RAM loop. */
    if (tool==HAMMER) { v->amp+=v->amp/3; v->loss+=39; tex_gain=tex_gain*7/10; }
    if (tool==AXE) { v->loss+=16; tex_gain+=tex_gain/4; }
    if (tool==SWORD) { v->loss=(v->loss+1)/2; tex_gain=tex_gain*9/20; }
    const Pattern *pat=&engine.seq.patch.pattern;
    tex_gain=tex_gain*pat->grit/4;
    v->loss=(v->loss*(12-pat->decay)+7)/8;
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
mix_frames(int32_t *out,unsigned n,int reverse,uint32_t swell_step,int gain,int rise)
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
                mix[i]+=(table[phase>>22]*level)>>15;
                if (level) mix[i]+=(texture[12000-level]*level)>>16;
                gain+=rise;
            }
        } else {
            if (amp<256) continue;
            for (unsigned i=0;i<n;i++) {
                phase+=step;
                mix[i]+=(table[phase>>22]*(amp>>8))>>15;
                amp-=(amp*loss+65535)>>16;
            }
            v->amp=amp;
        }
        v->phase=phase;
    }
    for (unsigned i=0;i<n;i++) {
        int sample=mix[i];
        if (tex_at<tex_end) sample+=(texture[tex_at++]*tex_gain)>>7;
        sample=sample>23999 ? 23999 : sample< -23999 ? -23999 : sample;
        *out+++=sample;
        *out+++=sample;
    }
}
