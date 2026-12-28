#include <stdlib.h>
#include <assert.h>
#include "../src/MineSynth/module.c"

static unsigned frames;
static uint32_t ms(void) { return 100; }
static void blit(int32_t x,int32_t y,int32_t w,int32_t h,const uint16_t *px)
{
    assert(!x && !y && w==240 && h==240 && px[0]==0x8510);
    frames++;
}

int main(void)
{
    hb_host_t h={.ms=ms,.blit=blit};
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
    hb_module.ui(HB_EV_ENC|HB_ENC_KNOB4,20);
    assert(workers==8 && preset==STONES-1);
    hb_module.draw(1);
    assert(frames==2);
    hb_module.ui(HB_EV_ENC|HB_ENC_KNOB3,-20);
    hb_module.ui(HB_EV_ENC|HB_ENC_KNOB4,-20);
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
                    pick(&ref,62+a,127,0,speed);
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
    hb_module.release();
    return 0;
}
