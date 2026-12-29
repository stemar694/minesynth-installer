#include "hb_module.h"
#include "sound.h"

static const hb_host_t *host;
static Engine engine;
static Gear gear;
static Editor editor;
static volatile Patch patches[2];
static volatile unsigned active_patch, played;
static uint32_t saved_at;
static void publish_patch(void)
{
    unsigned next=active_patch^1u;
    patches[next]=editor.panel.patch;
    active_patch=next;
}
/* One byte per slot, published by the main loop for the interrupt. */
static volatile uint8_t loadout[MAX_WORKERS];
static uint16_t screen[SIDE*SIDE];
static volatile int speed=20, pitch=100, workers=1, preset, playhead;
static volatile int life=HITS, drawn_life=HITS, manual_age;
static uint32_t last;
static volatile int roll_request,roll_age;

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
    int loaded=h->bank_load && !h->bank_load(&editor.bank,sizeof editor.bank);
    if (!loaded && h->bank_load)
        loaded=!h->bank_load(&editor.bank,V3_SIZE) && editor.bank.format==3;
    if (!loaded && h->bank_load)
        loaded=!h->bank_load(&editor.bank,V2_SIZE) && editor.bank.format==2;
    if (!loaded && h->bank_load)
        loaded=!h->bank_load(&editor.bank,LEGACY_SIZE) && editor.bank.format==1;
    open_bank(&editor,loaded);
    for (int i=0;i<MAX_WORKERS;i++) gear.xp[i]=engine.xp[i]=editor.bank.xp[i];
    for (int i=0;i<MAX_WORKERS;i++) loadout[i]=gear.tool[i]=editor.bank.tool[i];
    publish_patch();
    prepare_audio();
    return 0;
}

static void audio(int32_t *out,uint32_t frames)
{
    int s=speed, p=pitch, count=workers, stone=preset;
    if (roll_request) {
        engine.roll=(Roll){.age=1};
        roll_request=0;
    }
    set_life(&engine,life);
    sync_patch(&engine.seq,patches[active_patch]);
    wet=engine.seq.patch.hall;
    if (wet) hall_select(&hall,engine.seq.patch.biome);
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
        reward(&engine,hit,count);
        int material=sequence_hit(&engine.seq,stone,0);
        trigger(slot++%KEY_VOICES,increments[engine.seq.patch.stone_tune ? stone_key(event>>8,material) : event>>8],
                event&255,material,hit,loadout[(hit-1)%count]);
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
                if (delta>0) reward(&engine,struck,count);
                int material=sequence_hit(&engine.seq,stone,delta<0);
                if (delta>0) trigger(AUTO,rock_step(struck,material,p),112,material,
                                     struck,loadout[(struck-1)%count]);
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
                int force=engine.seq.patch.motion[(hit-1)%count].force;
                rise=((2400+1200*force)*256)/length;
                gain=start*rise;
                step=(rock_step(hit,sequence_stone(&engine.seq,stone,1),p)/256)*(120+136*start/length);
            }
        }
        int reverse_tool=hit && delta<0 ? loadout[(hit-1)%count] : PICKAXE;
        HB_FAR(mix_frames)(out,n,delta<0,step,gain,rise,reverse_tool);
        if (engine.manual_age) {
            engine.manual_age+=n;
            if (engine.manual_age>=RATE/3) engine.manual_age=s ? 0 : RATE/3;
        }
        out+=2*n;
        frames-=n;
    }
    roll_age=engine.roll.age;
    played=engine.seq.last;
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
    Panel *u=&editor.panel;
    if (HB_EV_KIND(ev)==HB_EV_BTN_DOWN) {
        unsigned id=HB_EV_ID(ev);
        int page=id==HB_BTN_REC ? ROAM : id==HB_BTN_GLO ? WORLD : id==HB_BTN_SEQ ? SEQ : id==HB_BTN_FX ? FX :
                 id==HB_BTN_ENV ? ENV : id==HB_BTN_LFO ? LFO : 0;
        if (page) { gear.open=0; u->page=u->page==page ? 0 : page; }
        if (id==HB_BTN_EDIT) { gear.open=!gear.open; u->page=0; }
        if (id==HB_BTN_ARP) { gear.open=u->page=0; roll_request=1; }
        if (id==HB_BTN_PLAY) edit_pattern(&editor,PLAY,0);
        if (id==HB_BTN_SAVE) {
            for (int i=0;i<MAX_WORKERS;i++) {
                editor.bank.tool[i]=gear.tool[i];
                editor.bank.xp[i]=engine.xp[i];
            }
            u->saved=host->bank_save && !host->bank_save(&editor.bank,sizeof editor.bank) ? 1 : -1;
            saved_at=host->ms();
        }
        publish_patch();
        return;
    }
    if (HB_EV_KIND(ev)!=HB_EV_ENC) return;
    if (u->page) {
        unsigned id=HB_EV_ID(ev);
        if (u->page==WORLD && (id==HB_ENC_SELECT || id==HB_ENC_PRESETS)) {
            edit_pattern(&editor,id==HB_ENC_SELECT ? CURSOR : VALUE,delta);
            publish_patch();
            return;
        }
        if (u->page==ROAM) {
            int ctl=id==HB_ENC_SELECT ? CURSOR : id==HB_ENC_KNOB1 ? RANGE :
                id==HB_ENC_KNOB2 ? PACE : id==HB_ENC_KNOB3 ? FORCE : -1;
            if (ctl>=0) edit_pattern(&editor,ctl,delta);
            publish_patch();
            return;
        }
        int control=u->page==FX && id==HB_ENC_KNOB1 ? VOICE :
            u->page==FX && id==HB_ENC_KNOB2 ? RING :
            u->page==FX && id==HB_ENC_KNOB3 ? VALUE :
            u->page==ENV && id==HB_ENC_KNOB1 ? ATTACK :
            u->page==ENV && id==HB_ENC_KNOB2 ? TUNING :
            id==HB_ENC_PRESETS ? SLOT :
            id==HB_ENC_SELECT ? (u->page==SEQ ? CURSOR : VALUE) :
            id==HB_ENC_ALGORITHM && u->page==SEQ ? LENGTH :
            id==HB_ENC_KNOB4 ? VALUE : -1;
        if (control>=0) {
            edit_pattern(&editor,control,delta);
            publish_patch();
            return;
        }
    }
    if (gear.open) {
        progress(&gear,engine.xp,host->ms());
        if (HB_EV_ID(ev)==HB_ENC_SELECT) equip(&gear,workers,delta,0);
        if (HB_EV_ID(ev)==HB_ENC_PRESETS) {
            equip(&gear,workers,0,delta);
            u->saved=0;
            loadout[gear.selected]=gear.tool[gear.selected];
        }
    }
    if (HB_EV_ID(ev)==HB_ENC_ALGORITHM) life=limit(life+delta,1,MAX_LIFE);
    if (HB_EV_ID(ev)==HB_ENC_KNOB1) speed=limit(speed+delta,-80,80);
    if (HB_EV_ID(ev)==HB_ENC_KNOB2) pitch=limit(pitch+delta*5,50,200);
    if (HB_EV_ID(ev)==HB_ENC_KNOB3) {
        workers=limit(workers+delta,1,MAX_WORKERS);
        equip(&gear,workers,0,0);
    }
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
    progress(&gear,engine.xp,now);
    scene.gear=gear;
    scene.roll=roll_age;
    if (now-saved_at>2000) editor.panel.saved=0;
    scene.panel=editor.panel;
    scene.panel.playing=played;
    if (scene.panel.patch.enabled)
        scene.preset=scene.panel.patch.pattern.stone[scene.panel.playing];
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
