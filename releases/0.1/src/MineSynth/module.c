#include "hb_module.h"
#include "sound.h"

static const hb_host_t *host;
static Engine engine;
static uint16_t screen[SIDE*SIDE];
static volatile int speed=20, pitch=100, playhead;
static uint32_t last;

static int init(const hb_host_t *h)
{
    host=h;
    return 0;
}

static void audio(int32_t *out,uint32_t frames)
{
    int s=speed, p=pitch;
    while (frames--) {
        int sample=next_sample(&engine,s,p);
        *out+++=sample;
        *out+++=sample;
    }
    playhead=engine.pos;
}

static int limit(int x,int lo,int hi)
{
    return x<lo ? lo : x>hi ? hi : x;
}

static void ui(uint32_t ev,int32_t delta)
{
    if (HB_EV_KIND(ev)!=HB_EV_ENC) return;
    if (HB_EV_ID(ev)==HB_ENC_KNOB1) speed=limit(speed+delta,-80,80);
    if (HB_EV_ID(ev)==HB_ENC_KNOB2) pitch=limit(pitch+delta*5,50,200);
}

static void draw(uint32_t full)
{
    uint32_t now=host->ms();
    if (!full && now-last<50) return;
    last=now;
    render(screen,sample_scene((float)playhead/TICKS),speed*.05f);
    for (int i=0;i<SIDE*SIDE;i++)
        screen[i]=(uint16_t)((screen[i]<<8)|(screen[i]>>8));
    host->blit(0,0,SIDE,SIDE,screen);
}

static void release(void) { engine.body=engine.grit=engine.ring=0.f; }
static void ignore(uint32_t ch,uint32_t key,uint32_t val)
{
    (void)ch; (void)key; (void)val;
}

HB_DESC = {HB_ABI,"MineSynth",init,release,ignore,ignore,audio,ui,draw,0,0,HB_F_SCREEN,0};
