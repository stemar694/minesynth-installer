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

#include "mixer.h"

static int init(const hb_host_t *h)
{
    host=h;
    prepare_audio();
    return 0;
}

static void audio(int32_t *out,uint32_t frames)
{
    int s=speed, p=pitch, count=workers, stone=preset;
    set_life(&engine,life);
    int delta=s*count, l=engine.life;
    if (s && (s<0 ? -1 : 1)!=engine.direction) {
        engine.direction=s<0 ? -1 : 1;
        osc[AUTO].amp=0;
        tex_end=0;
    }
    /* Bound burst cost. Additional notes wait for the following block. */
    for (int i=0;i<KEY_VOICES && tail!=head;i++) {
        unsigned event=notes[tail];
        tail=(tail+1)%QUEUE_SIZE;
        int hit=advance_pick(&engine,s);
        trigger(slot++%KEY_VOICES,increments[event>>8],event&255,stone,hit);
    }
    while (frames) {
        int hit=engine.pos/TICKS, offset=engine.pos-hit*TICKS;
        unsigned n=frames>256 ? 256 : frames;
        /* Split at the exact sample that crosses an impact boundary. */
        int distance=delta<0 ? offset : TICKS-1-offset;
        int rate=delta<0 ? -delta : delta;
        if (rate && distance<(int)n*rate) n=distance/rate;
        if (!n) {
            engine.pos+=delta;
            if (engine.pos<0) engine.pos+=(l+1)*TICKS;
            if (engine.pos>=(l+1)*TICKS) engine.pos-=(l+1)*TICKS;
            int struck=delta<0 ? hit : engine.pos/TICKS;
            engine.manual_age=0;
            if (struck) {
                engine.hits++;
                if (delta>0) trigger(AUTO,rock_step(struck,stone,p),112,stone,struck);
            }
            n=1;
        } else {
            engine.pos+=delta*(int)n;
        }
        int gain=0,rise=0;
        uint32_t step=0;
        if (delta<0 && hit && offset>=rate) {
            int span=rate*(RATE/4);
            if (span>TICKS) span=TICKS;
            int length=span/rate, start=length-offset/rate;
            if (start<0 && -start<(int)n) {
                engine.pos-=delta*((int)n+start);
                n=-start;
            } else if (start>=0) {
                rise=(12000*256)/length;
                gain=start*rise;
                step=(rock_step(hit,stone,p)/256)*(120+136*start/length);
            }
        }
        HB_FAR(mix_frames)(out,n,delta<0,step,gain,rise);
        if (engine.manual_age) {
            engine.manual_age+=n;
            if (engine.manual_age>=RATE/3) engine.manual_age=s ? 0 : RATE/3;
        }
        out+=2*n;
        frames-=n;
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
    tex_end=0;
    for (int i=0;i<=AUTO;i++) osc[i].amp=0;
}
static void ignore(uint32_t ch,uint32_t key,uint32_t val)
{
    (void)ch; (void)key; (void)val;
}

HB_DESC = {HB_ABI,"MineSynth",init,release,note,ignore,audio,ui,draw,0,0,HB_F_SCREEN,0};
