#include "mine.h"
#include "contact.h"

/* Inharmonic tool modes. Frequencies in Hz, amplitude loss in Q16.
   A separate noise burst models the fracture and the material landing. */
typedef struct { int fundamental, partial, loss, tail, roughness; } Head;
static const Head heads[TOOLS]={
    {2170, 3781, 154, 87, 9300},   /* hard steel point */
    { 109,  359,  62,105, 5300},   /* weight and handle */
    { 492, 1439, 133,137,10500},   /* chopping edge */
    {1279, 2917,  21, 14, 3900},   /* sustained blade */
    {3437, 5971, 202,121, 7200},   /* narrow chisel */
    {  72,  191,  38, 63, 7300},   /* deep maul */
    { 684, 2213,  95,102, 9700},   /* ratcheting drill */
    { 832,  838,  14, 15, 2900},   /* beating tuning fork */
    { 151,  612,  76, 80, 8900},   /* flanged mace */
    {1861, 2871, 105, 92, 9400},   /* saw teeth */
    { 523, 1358,  10, 17, 2000},   /* bronze bell */
    {3140, 4590, 188,139,11200}    /* spear point */
};

void start_contact(Contact *c,int tool,uint32_t seed)
{
    *c=(Contact){.tool=tool,.random=seed,.metal=6100,.body=3900,
                 .grit=heads[tool].roughness};
}

/* Bipolar parabolic oscillator. Phase wraps after 2^32. */
static int mode(uint32_t *phase,unsigned hz,int amplitude)
{
    *phase+=hz*97392u;
    int x=(int)(*phase>>17)-16384;
    int y=x*(16384-(x<0 ? -x : x))/4096;
    return y*amplitude/16384;
}

int16_t contact_frame(Contact *c)
{
    if (c->age>=CONTACT_FRAMES) return 0;
    const Head *h=&heads[c->tool];
    int i=c->age++;
    c->random=c->random*1664525u+1013904223u;
    int n=(int)(c->random>>16)-32768;
    c->low+=(n-c->low)/6;
    /* A split edge bites twice. The hammer rebounds after 33 ms. */
    if ((c->tool==AXE && i==304) || (c->tool==HAMMER && i==1451)) {
        c->grit+=h->roughness/2;
        c->metal+=2600;
    }
    if (c->tool==DRILL && i<4800 && i%521==480) {
        c->grit=7200;
        c->metal=3900;
    }
    if (c->tool==MACE && (i==479 || i==962)) {
        c->grit=3900;
        c->metal+=2300;
    }
    if (c->tool==SAW && i<4100 && i%163==162) {
        c->grit=5500-i;
        c->metal=1800;
    }
    if (i==672 || i==1935 || i==3722 || i==5821 || i==9019)
        c->chip=4800-i/2;
    int bend=c->tool==HAMMER && i<900 ? (900-i)/12 : 0;
    int y=mode(&c->p,h->fundamental+bend,c->metal)
         +mode(&c->q,h->partial,c->body);
    int brittle=n-c->low;
    int crack=(c->tool==HAMMER || c->tool==MAUL) ? c->low*2 : brittle;
    y+=(crack*c->grit+brittle*c->chip)/32768;
    if (c->tool==AXE && i<2600)
        y+=c->low*(2600-i)/6500;
    c->grit-=(c->grit+(c->tool==AXE ? 255 : 63))/(c->tool==AXE ? 256 : 64);
    c->chip-=(c->chip+127)/128;
    c->metal-=(c->metal*h->loss+65535)/65536;
    c->body-=(c->body*h->tail+65535)/65536;
    if (i>CONTACT_FRAMES-512) y=y*(CONTACT_FRAMES-i)/512;
    return (int16_t)(y>22000 ? 22000 : y< -22000 ? -22000 : y);
}
