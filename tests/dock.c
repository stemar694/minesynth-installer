#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../src/MineSynth/module.c"

static Bank stored;
static int fail_save, legacy;
static int save(const void *src,uint32_t n)
{
    assert(n==sizeof stored);
    if (fail_save) return -1;
    memcpy(&stored,src,n);
    return 0;
}
static int load(void *dst,uint32_t n)
{
    if (legacy && n!=(legacy==3 ? V3_SIZE : legacy==2 ? V2_SIZE : LEGACY_SIZE)) return -1;
    assert(legacy || n==sizeof stored);
    memcpy(dst,&stored,n);
    return 0;
}
static unsigned frames;
static uint32_t ms(void) { return 100; }
static void blit(int32_t x,int32_t y,int32_t w,int32_t h,const uint16_t *px)
{
    assert(!x && !y && w==240 && h==240 && px[0]==(editor.panel.patch.biome==5 ? 0xca08 : 0x8510));
    frames++;
}

int main(void)
{
    hb_host_t h={.ms=ms,.blit=blit,.bank_save=save,.bank_load=load};
    int total=0;
    for (int t=0;t<TOOLS;t++) total+=lengths[t];
    assert(total==(int)(sizeof samples/sizeof samples[0]));
    assert(hb_module.init(&h)==0);
    hb_module.draw(1);
    assert(frames==1);
    hb_module.ui(HB_EV_ENC|HB_ENC_KNOB2,25);
    assert(pitch==200);
    for (int dir=1;dir>=-1;dir-=2) {
        hb_module.ui(HB_EV_ENC|HB_ENC_KNOB1,dir*200);
        assert(speed==80*dir);
        int peak=0;
        for (int i=0;i<RATE*11/4;i+=25) {
            int32_t buf[50]={0};
            hb_module.render(buf,25);
            for (int j=0;j<50;j+=2) {
                assert(buf[j]==buf[j+1] && buf[j]>-24000 && buf[j]<24000);
                if (buf[j]>peak) peak=buf[j];
            }
        }
        assert(peak>2000 && engine.pos==0);
        assert(engine.hits==(dir==1 ? 10 : 20));
    }
    hb_module.ui(HB_EV_ENC|HB_ENC_KNOB3,20);
    hb_module.ui(HB_EV_ENC|HB_ENC_KNOB4,STONES);
    assert(workers==8 && preset==STONES-1);
    hb_module.draw(1);
    assert(frames==2);
    hb_module.ui(HB_EV_ENC|HB_ENC_KNOB3,-20);
    hb_module.ui(HB_EV_ENC|HB_ENC_KNOB4,-STONES);
    assert(workers==1 && preset==0);
    hb_module.ui(HB_EV_ENC|HB_ENC_KNOB1,80);
    hb_module.ui(HB_EV_ENC|HB_ENC_ALGORITHM,-100);
    note(0,69,100);
    note(0,69,0);
    int32_t audio_block[64]={0};
    hb_module.render(audio_block,32);
    assert(engine.life==1 && engine.pos==TICKS && engine.hits==21);
    assert(audio_block[2]!=0);
    hb_module.ui(HB_EV_ENC|HB_ENC_ALGORITHM,23);
    hb_module.ui(HB_EV_ENC|HB_ENC_KNOB3,7);
    for (int i=0;i<256;i++) {
        unsigned before=engine.hits;
        int32_t buffer[256]={0};
        int keys[]={79,62,60,67};
        for (int k=0;k<4;k++) {
            hb_module.note(0,keys[k],127);
            hb_module.note(0,keys[k],0);
        }
        hb_module.render(buffer,128);
        assert(engine.hits==before+4 && engine.life==24);
        for (int j=0;j<256;j++) assert(abs(buffer[j])<=24000);
        hb_module.draw(1);
    }
    assert(frames==258);
    assert(increments[69]>42852200 && increments[69]<42852400);
    /* Compare block scheduling to the reference one sample at a time,
       including direction changes, chord bursts and all lifetimes. */
    Engine ref=engine;
    for (int j=0;j<24;j++) {
        life=j+1;
        set_life(&ref,life);
        for (int k=0;k<128;k++) {
            int32_t buffer[512]={0};
            int n=k%3 ? 256 : 97;
            speed=k<64 ? 80-j : -80+j;
            workers=8-j%8;
            if (k==0 || k==64) {
                for (int a=0;a<4;a++) {
                    note(0,62+a,127);
                    pick(&ref,62+a,127,0,speed,1);
                }
            }
            hb_module.render(buffer,n);
            for (int a=0;a<n;a++) {
                next_sample(&ref,speed,pitch,workers,0);
                assert(buffer[a*2]==buffer[a*2+1] && abs(buffer[a*2])<=24000);
            }
            assert(ref.pos==engine.pos && ref.hits==engine.hits);
        }
    }
    for (int i=0;i<12;i++) note(0,60+i,127);
    for (int i=0;i<3;i++) {
        int32_t block[512]={0};
        unsigned before=engine.hits;
        speed=0;
        hb_module.render(block,256);
        assert(engine.hits==before+4);
    }
    assert(head==tail);
    workers=8;
    ui(HB_EV_BTN_DOWN|HB_BTN_EDIT,0);
    for (int i=0;i<8;i++) {
        ui(HB_EV_ENC|HB_ENC_PRESETS,i%4);
        assert(gear.selected==i && loadout[i]==i%4);
        hb_module.draw(1);
        ui(HB_EV_ENC|HB_ENC_SELECT,1);
    }
    assert(gear.selected==0);
    ui(HB_EV_ENC|HB_ENC_SELECT,-1);
    ui(HB_EV_ENC|HB_ENC_KNOB3,-7);
    assert(gear.selected==0 && gear.tool[7]==SWORD);
    ui(HB_EV_ENC|HB_ENC_KNOB3,7);
    ui(HB_EV_BTN_DOWN|HB_BTN_EDIT,0);
    assert(!gear.open);
    for (int i=0;i<STONES;i++) {
        int32_t buf[512]={0};
        unsigned next=slot%KEY_VOICES;
        preset=i;
        note(0,69,127);
        audio(buf,256);
        assert(osc[next].step==increments[69]);
    }
    ui(HB_EV_BTN_DOWN|HB_BTN_ENV,0);
    ui(HB_EV_ENC|HB_ENC_KNOB2,1);
    ui(HB_EV_BTN_DOWN|HB_BTN_SEQ,0);
    ui(HB_EV_ENC|HB_ENC_ALGORITHM,-6);
    ui(HB_EV_ENC|HB_ENC_KNOB4,31);
    ui(HB_EV_ENC|HB_ENC_SELECT,1);
    ui(HB_EV_ENC|HB_ENC_KNOB4,1);
    ui(HB_EV_BTN_DOWN|HB_BTN_PLAY,0);
    for (int j=0;j<4;j++) {
        unsigned next=slot%KEY_VOICES;
        note(0,69,127);
        audio(audio_block,32);
        assert(osc[next].step==increments[69+rock[j%2 ? 2 : 31].shift]);
    }
    ui(HB_EV_ENC|HB_ENC_PRESETS,1);
    ui(HB_EV_BTN_DOWN|HB_BTN_FX,0);
    ui(HB_EV_ENC|HB_ENC_SELECT,3);
    ui(HB_EV_BTN_DOWN|HB_BTN_LFO,0);
    ui(HB_EV_ENC|HB_ENC_SELECT,5);
    ui(HB_EV_BTN_DOWN|HB_BTN_ENV,0);
    ui(HB_EV_ENC|HB_ENC_KNOB1,100);
    assert(editor.panel.patch.attack==100);
    ui(HB_EV_ENC|HB_ENC_SELECT,-1);
    ui(HB_EV_BTN_DOWN|HB_BTN_GLO,0);
    ui(HB_EV_ENC|HB_ENC_SELECT,-1);
    ui(HB_EV_ENC|HB_ENC_PRESETS,9);
    assert(editor.panel.page==WORLD && editor.panel.patch.biome==5 && editor.panel.patch.hall==8);
    engine.xp[0]=MAX_XP;
    ui(HB_EV_BTN_DOWN|HB_BTN_SAVE,0);
    assert(editor.panel.saved==1 && stored.xp[0]==MAX_XP);
    fail_save=1;
    ui(HB_EV_BTN_DOWN|HB_BTN_SAVE,0);
    assert(editor.panel.saved==-1);
    fail_save=0;
    memset(&editor,0,sizeof editor);
    init(&h);
    assert(engine.xp[0]==MAX_XP && editor.bank.biome==5 && editor.bank.hall==8);
    assert(editor.panel.slot==1 && stored.tool[7]==SWORD);
    assert(editor.panel.patch.pattern.grit==7 && editor.panel.patch.pattern.depth==5);
    assert(editor.panel.patch.attack==100 && editor.panel.patch.stone_tune);
    assert(editor.panel.patch.pattern.decay==3);
    assert(editor.bank.patterns[0].length==2 && editor.bank.patterns[0].stone[0]==31);
    speed=0;
    workers=1;
    for (unsigned tool=0;tool<TOOLS;tool++) {
        loadout[0]=tool;
        note(0,69,127);
        audio(audio_block,32);
        assert(contact_pcm==texture[tool]);
        for (unsigned other=0;other<tool;other++)
            assert(memcmp(texture[tool],texture[other],1024*sizeof(int16_t))!=0);
    }
    unsigned hits=engine.hits;
    int pos=engine.pos;
    ui(HB_EV_BTN_DOWN|HB_BTN_ARP,0);
    for (int j=0;j<ROLL_FRAMES;j+=256) {
        int32_t buf[512]={0};
        audio(buf,256);
        for (int k=0;k<512;k++) assert(abs(buf[k])<=24000);
        if (!j) assert(roll_age>0);
        hb_module.draw(1);
    }
    assert(!roll_age && engine.hits==hits && engine.pos==pos);
    legacy=3;
    stored.format=3;
    init(&h);
    assert(editor.bank.format==4 && editor.panel.patch.attack==100);
    assert(editor.panel.patch.tone.ring==4);
    ui(HB_EV_BTN_DOWN|HB_BTN_REC,0);
    ui(HB_EV_ENC|HB_ENC_KNOB1,-8);
    ui(HB_EV_ENC|HB_ENC_KNOB2,8);
    ui(HB_EV_ENC|HB_ENC_KNOB3,-8);
    ui(HB_EV_ENC|HB_ENC_SELECT,1);
    ui(HB_EV_ENC|HB_ENC_KNOB3,8);
    assert(editor.panel.miner==1 && editor.bank.motion[0].range==0);
    assert(editor.bank.motion[0].pace==8 && editor.bank.motion[1].pace==3);
    assert(editor.bank.motion[0].force==0 && editor.bank.motion[1].force==8);
    hb_module.draw(1);
    ui(HB_EV_BTN_DOWN|HB_BTN_FX,0);
    ui(HB_EV_ENC|HB_ENC_KNOB3,-8);
    ui(HB_EV_ENC|HB_ENC_KNOB2,-8);
    workers=2;
    int32_t pcm[4][512]={0};
    for (int j=0;j<4;j++) {
        ui(HB_EV_ENC|HB_ENC_KNOB1,1);
        sync_patch(&engine.seq,patches[active_patch]);
        engine.seq.patch.attack=0;
        engine.seq.patch.pattern.depth=0;
        memset(osc,0,sizeof osc);
        wet=0;
        trigger(0,increments[69],100,0,1,PICKAXE);
        int soft=osc[0].amp;
        trigger(0,increments[69],100,0,2,PICKAXE);
        assert(osc[0].amp==5*soft && !tex_gain);
        assert(osc[0].step==increments[69]);
        mix_frames(pcm[j],256,0,0,0,0,0);
        for (int k=0;k<j;k++) assert(memcmp(pcm[j],pcm[k],sizeof pcm[j]));
    }
    int short_loss=osc[0].loss;
    ui(HB_EV_ENC|HB_ENC_KNOB2,8);
    ui(HB_EV_ENC|HB_ENC_KNOB3,8);
    sync_patch(&engine.seq,patches[active_patch]);
    trigger(0,increments[69],100,0,1,PICKAXE);
    assert(osc[0].loss<short_loss && !osc[0].amp && tex_gain);
    ui(HB_EV_BTN_DOWN|HB_BTN_SAVE,0);
    legacy=0;
    init(&h);
    assert(editor.panel.patch.tone.voice==4 && editor.bank.motion[1].force==8);
    stored.patterns[stored.slot].grit=4;
    legacy=2;
    stored.format=2;
    init(&h);
    assert(editor.bank.format==4 && editor.bank.hall==8);
    assert(!editor.panel.patch.stone_tune && !editor.panel.patch.attack);
    speed=0;
    for (int k=53;k<=79;k++) {
        unsigned next=slot%KEY_VOICES;
        note(0,k,110);
        int32_t block[512]={0};
        audio(block,256);
        assert(osc[next].step==increments[k]);
    }
    ui(HB_EV_BTN_DOWN|HB_BTN_ENV,0);
    ui(HB_EV_ENC|HB_ENC_KNOB1,250);
    assert(editor.panel.patch.attack==250 && speed==0);
    ui(HB_EV_ENC|HB_ENC_PRESETS,1);
    assert(!editor.panel.patch.attack);
    ui(HB_EV_ENC|HB_ENC_PRESETS,-1);
    unsigned voice=slot%KEY_VOICES;
    note(0,69,115);
    for (int j=0;j<44;j++) {
        int32_t block[512]={0};
        audio(block,256);
        assert((osc[voice].ramp.gain==FULL_GAIN)==(j==43));
    }
    legacy=1;
    stored.format=1;
    init(&h);
    assert(editor.bank.format==4 && !engine.xp[0] && editor.bank.tool[7]==SWORD);
    assert(editor.bank.patterns[0].stone[0]==31);
    hb_module.release();
    return 0;
}
