#include "hb_module.h"
#include "sound.h"

static const hb_host_t *host;
static Engine engine;
static uint16_t screen[SIDE*SIDE];
static volatile int speed=20, pitch=100, workers=1, preset, playhead;
static volatile int life=HITS, drawn_life=HITS, manual_age;
static uint32_t last;

/* The main loop produces notes, the audio interrupt owns the engine. */
enum { QUEUE_SIZE=32 };
static volatile unsigned notes[QUEUE_SIZE], head, tail;

static void note(uint32_t channel,uint32_t key,uint32_t velocity)
{
    (void)channel;
    if (!velocity || velocity>127 || key>127) return;
    unsigned next=(head+1)%QUEUE_SIZE;
    if (next==tail) return;
    notes[head]=(key<<8)|velocity;
    head=next;
}

static int init(const hb_host_t *h)
{
    host=h;
    return 0;
}

static void audio(int32_t *out,uint32_t frames)
{
    int s=speed, p=pitch, count=workers, stone=preset;
    set_life(&engine,life);
    while (tail!=head) {
        unsigned event=notes[tail];
        tail=(tail+1)%QUEUE_SIZE;
        pick(&engine,event>>8,event&255,stone,s);
    }
    while (frames--) {
        int sample=next_sample(&engine,s,p,count,stone);
        *out+++=sample;
        *out+++=sample;
    }
    playhead=engine.pos;
    drawn_life=engine.life;
    manual_age=engine.manual_age;
}

static int limit(int x,int lo,int hi)
{
    return x<lo ? lo : x>hi ? hi : x;
}

static void ui(uint32_t ev,int32_t delta)
{
    if (HB_EV_KIND(ev)!=HB_EV_ENC) return;
    if (HB_EV_ID(ev)==HB_ENC_ALGORITHM) life=limit(life+delta,1,MAX_LIFE);
    if (HB_EV_ID(ev)==HB_ENC_KNOB1) speed=limit(speed+delta,-80,80);
    if (HB_EV_ID(ev)==HB_ENC_KNOB2) pitch=limit(pitch+delta*5,50,200);
    if (HB_EV_ID(ev)==HB_ENC_KNOB3) workers=limit(workers+delta,1,MAX_WORKERS);
    if (HB_EV_ID(ev)==HB_ENC_KNOB4) preset=limit(preset+delta,0,STONES-1);
}

static void draw(uint32_t full)
{
    uint32_t now=host->ms();
    if (!full && now-last<50) return;
    last=now;
    int l=drawn_life;
    Scene scene=engine_scene(playhead%((l+1)*TICKS),l,manual_age);
    scene.workers=workers;
    scene.preset=preset;
    render(screen,scene,speed*.05f);
    for (int i=0;i<SIDE*SIDE;i++)
        screen[i]=(uint16_t)((screen[i]<<8)|(screen[i]>>8));
    host->blit(0,0,SIDE,SIDE,screen);
}

static void release(void)
{
    tail=head;
    engine.body=engine.grit=engine.ring=engine.scrape=0.f;
    for (int i=0;i<KEY_VOICES;i++) engine.voices[i].level=0.f;
}
static void ignore(uint32_t ch,uint32_t key,uint32_t val)
{
    (void)ch; (void)key; (void)val;
}

HB_DESC = {HB_ABI,"MineSynth",init,release,note,ignore,audio,ui,draw,0,0,HB_F_SCREEN,0};
