#include "mine.h"
#include <math.h>
#include <stdlib.h>

/* RGB565. All coordinates are in virtual pixels. */
enum { INK=0x1085, FAR=0x1928, WALL=0x21cb, EDGE=0x32ad,
       TEAL=0x45b4, ICE=0xaffb, GOLD=0xfe04, SUN=0xffb0,
       RUST=0xa206, SKIN=0xfc4a, BOOT=0x5168, BLUE=0x3371 };
typedef uint16_t Pixel;
typedef struct { Pixel *pixels; int shift, bottom; } Canvas;

static void box(Canvas p, int x, int y, int w, int h, Pixel c)
{
    y+=p.shift;
    for (int j=y; j<y+h && j<p.bottom; ++j)
        if (j>=0)
            for (int i=x; i<x+w && i<SIDE; ++i)
                if (i>=0) p.pixels[j*SIDE+i]=c;
}

static void line(Canvas p,int x,int y,int u,int v,int width,Pixel c)
{
    int dx=abs(u-x), dy=-abs(v-y), err=dx+dy;
    for (;;) {
        box(p,x-width/2,y-width/2,width,width,c);
        if (x==u && y==v) break;
        int e=2*err;
        if (e>=dy) { err+=dy; x+=x<u ? 1 : -1; }
        if (e<=dx) { err+=dx; y+=y<v ? 1 : -1; }
    }
}

static void cave(Canvas p)
{
    box(p,0,0,240,240,FAR);
    for (int i=0;i<60;i++) {
        int x=i*4, d=abs(x-120);
        box(p,x,0,4,36+d*d/150+(i*37%11)*2,WALL);
        box(p,x,0,4,15+d/3+i*7%19,INK);
        int y=150-d/4-i*11%13;
        box(p,x,y,4,190-y,WALL);
    }
    for (int i=0;i<55;i++)
        box(p,i*79%240,22+i*43%140,2,2,i%5 ? EDGE : TEAL);
    for (int i=0;i<7;i++) {
        int x=194+i*7, y=134+i*19%36;
        line(p,x,183,x+5,y,8,EDGE);
        line(p,x-2,182,x+3,y,2,TEAL);
        box(p,x+2,y-5,4,4,ICE);
    }
    box(p,0,182,240,58,INK);
    box(p,0,182,240,4,EDGE);
    for (int i=0;i<68;i++)
        box(p,i*53%240,187+i*17%28,3+i%9,3,i%4 ? FAR : WALL);
}

static const Pixel palette[STONES][4]={
    {ICE,TEAL,EDGE,BLUE}, {0xce9f,0x848f,0x4a2d,0x3149},
    {0xff9f,0xd4df,0x896f,0x6010}, {0xffff,0x86ff,0x347e,0x1256},
    {SUN,0xfbc5,0xc165,0x7805}
};

static void stone(Canvas p,Scene s)
{
    int r=s.radius, x=s.workers==1 ? 132 : 120, y=s.workers==1 ? 182-r : 126;
    const Pixel *c=palette[s.preset];
    if (r && s.hits && s.phase<.18f) {
        float kick=1.f-s.phase/.18f;
        x+=(int)(4.f*kick*cosf(s.phase*87.f))*(s.hits%2?1:-1);
    }
    if (r) {
        /* Chisel flat facets out of the stepped silhouette. */
        for (int j=-r;j<r;j++) {
            int w=r-(abs(j)>r/2 ? abs(j)-r/2 : 0);
            w-=w%2;
            box(p,x-w,y+j,2*w,1,INK);
            if (abs(j)>r-3) continue;
            int k=j<0 ? r/3-j/2 : r/3-j/3;
            if (k>w-2) k=w-2;
            box(p,x-w+2,y+j,2*w-4,1,c[2]);
            box(p,x-w+2,y+j,w+k-2,1,j < -r/2 ? c[0] : c[1]);
            if (j>0) box(p,x-w+2,y+j,w-j/2,1,c[3]);
        }
        for (int i=0;i<s.hits;i++) {
            float a=i*2.4f;
            int u=x+(int)(cosf(a)*r*.42f), v=y+(int)(sinf(a)*r*.42f);
            line(p,x,y,u,v,2,INK);
            line(p,u,v,x+(int)(cosf(a+.32f)*r*.87f),
                 y+(int)(sinf(a+.32f)*r*.87f),2,INK);
        }
    }
    if (!s.hits) return;
    float t=r ? s.phase*4.f : s.debris;
    if (t>=1.f) return;
    for (int i=0;i<(r ? 8 : 40);i++) {
        float a=i*2.4f;
        int reach=r ? 32 : 45+i*31%78;
        int side=((s.hits-1)%s.workers)%2 ? 1 : -1;
        int u=x+side*(s.workers>1 ? r-3 : r/2)+(int)(cosf(a)*reach*t);
        int v=y-r/2-(r ? 0 : 18)+(int)((sinf(a)-1.f)*reach*t+(r ? 70.f : 180.f)*t*t);
        int size=(int)((r ? 5 : 12)*(1.f-t));
        if (v<184) box(p,u,v,size,size,i%3 ? (r ? SUN : c[1]) : c[0]);
    }
}

/* Clip moving sprites at the near lip. The same pose plays backwards
   when a shattered stone is reconstructed. */
static Canvas shaft(Canvas p,Scene s,int i,int x,int floor,int w,int depth)
{
    float rise=1.f;
    if (!s.hits) rise=(s.phase-.034f*i)*1.95f;
    if (s.hits==s.life) rise=(1.f-s.phase)*2.6f;
    rise=fminf(1.f,fmaxf(0.f,rise));
    rise=rise*rise*(3.f-2.f*rise);
    box(p,x-w+4,floor-7,w*2-8,12,EDGE);
    box(p,x-w,floor-4,w*2,7,BOOT);
    box(p,x-w+2,floor-4,w*2-4,6,0x0002);
    box(p,x-w+4,floor+2,w*2-8,3,RUST);
    box(p,x-w+6,floor+2,w/2,1,GOLD);
    if (rise>0.f && rise<1.f)
        for (int j=0;j<6;j++) {
            int dx=(j%2?1:-1)*(w-5+(int)(rise*12.f));
            int dy=(int)(rise*(1.f-rise)*(28+j*8));
            box(p,x+dx,floor-dy,3,3,j%3?EDGE:GOLD);
        }
    p.shift=(int)((1.f-rise)*depth);
    p.bottom=floor+2;
    return p;
}

static void miner(Canvas p, Scene s)
{
    p=shaft(p,s,0,55,181,31,122);
    /* Hold contact, lift slowly, then accelerate into the next hit. */
    float f=s.phase;
    float lift=f<.1f ? 0.f : f<.75f ? (f-.1f)/.65f :
               1.f-16.f*(f-.75f)*(f-.75f);
    if (s.hits==s.life) lift=fminf(1.f, fmaxf(0.f, (f-.25f)*2.f));
    if (!s.hits && f<.75f) lift=1.f;
    float recoil=s.hits && f<.25f ? sinf(f*12.56637f) : 0.f;
    int x=57-(int)(lift*7+recoil*4), y=151-(int)(lift*6)+(int)(recoil*4);
    box(p,35,163,14,19,BOOT);
    box(p,56,163,15,19,BOOT);
    box(p,34,176,19,6,RUST);
    box(p,56,176,20,6,RUST);
    box(p,x-18,y-5,30,26,INK);
    box(p,x-15,y-4,24,20,BLUE);
    box(p,x-15,y-4,7,18,EDGE);
    box(p,x-12,y+10,23,4,BOOT);
    box(p,x+2,y+10,5,4,GOLD);
    box(p,x-17,y-30,34,27,INK);
    box(p,x-10,y-25,25,14,SKIN);
    box(p,x+8,y-22,4,6,INK);
    box(p,x+12,y-17,6,5,SUN);
    box(p,x-12,y-15,12,10,RUST);
    box(p,x-6,y-11,19,7,RUST);
    box(p,x-16,y-36,31,11,RUST);
    box(p,x-12,y-40,24,12,GOLD);
    box(p,x-20,y-29,40,5,GOLD);
    box(p,x+6,y-38,12,12,BOOT);
    box(p,x+8,y-36,8,8,SUN);
    box(p,x+10,y-35,5,5,0xffff);

    int r=s.radius ? s.radius : 12;
    if (s.hits+1<s.life && f>.75f) r=rock_radius(s.hits+1,s.life);

    int tx=132-r/2, ty=182-r-r/2;
    /* Swing on an arc about the shoulder. Extend the arm as the
       receding face moves away, keeping the tool length fixed. */
    float angle=atan2f(ty-y,tx-x)*(1.f-lift)-1.32f*lift;
    float reach=sqrtf((float)((tx-x)*(tx-x)+(ty-y)*(ty-y)));
    reach+=(73.f-reach)*lift;
    float cs=cosf(angle), sn=sinf(angle);
    int u=x+(int)roundf(reach*cs), v=y+(int)roundf(reach*sn);
    int hx=u-(int)roundf(43.f*cs), hy=v-(int)roundf(43.f*sn);
    int dx=u-hx, dy=v-hy;
    float scale=15.f/sqrtf((float)(dx*dx+dy*dy));
    int a=(int)(-dy*scale), b=(int)(dx*scale);
    line(p,hx-dx/3,hy-dy/3,u,v,5,BOOT);
    line(p,hx-dx/3,hy-dy/3,u,v,2,SKIN);
    line(p,u-a,v-b,u+a,v+b,6,EDGE);
    line(p,u-a,v-b-2,u+a,v+b-2,3,ICE);
    line(p,u+a,v+b,u+a-b/2,v+b+a/2,3,ICE);
    line(p,x,y,x+13,hy+8,10,RUST);
    line(p,x+13,hy+8,hx,hy,10,RUST);
    box(p,hx-5,hy-5,10,10,GOLD);
}

/* Each impact belongs to the next worker, alternating sides. */
static void crew(Canvas base,Scene s)
{
    for (int i=0;i<s.workers;i++) {
        int side=i%2 ? -1 : 1;
        int rows=(s.workers+1-i%2)/2;
        int y=126+(2*(i/2)-rows+1)*20;
        int x=120-83*side;
        Canvas p=shaft(base,s,i,x,y+16,16,56);
        int winding=s.hits<s.life && s.hits%s.workers==i;
        int struck=s.hits && (s.hits-1)%s.workers==i;
        float contact=0.f;
        if (winding && s.phase>.5f) contact=2.f*s.phase-1.f;
        if (struck && s.phase<.5f) contact=1.f-2.f*s.phase;
        contact*=contact;
        int r=s.radius ? s.radius : 12;
        if (winding && s.hits+1<s.life) r=rock_radius(s.hits+1,s.life);
        int tx=120-side*(r-3), ty=126+(y-126)*r/150;
        int u=x+side*22+(int)((tx-x-side*22)*contact);
        int v=y-27+(int)((ty-y+27)*contact);
        Pixel cap=contact>.45f ? SUN : GOLD;
        /* Alternating crews wear blue and copper work clothes. */
        int woman=i%2;
        y+=(int)(contact*3.f+1.6f*sinf((s.hits+s.phase)*6.283185f+i));
        if (woman) {
            int swing=(int)(5.f*contact);
            line(p,x-side*8,y-10,x-side*(14+swing),y-6,6,RUST);
            line(p,x-side*(14+swing),y-6,x-side*14,y+3-swing,5,0xd365);
            box(p,x-side*14-2,y-swing,4,3,GOLD);
        }
        box(p,x-10,y+9,8,7,BOOT);
        box(p,x+2,y+9,8,7,BOOT);
        box(p,x-9,y-2,18,14,INK);
        box(p,x-7,y,14,10,woman ? 0xe349 : BLUE);
        box(p,x-6,y+6,12,2,BOOT);
        box(p,x-10,y-13,20,13,INK);
        box(p,x-7+side*2,y-11,14,10,SKIN);
        box(p,x+side*5-1,y-9,3,4,INK);
        if (woman) box(p,x+5,y-11,4,10,RUST);
        else box(p,x-6,y-4,14,5,BOOT);
        box(p,x-8,y-18,16,6,cap);
        box(p,x-12,y-14,24,3,cap);
        box(p,x+side*6-2,y-18,5,5,0xffff);
        int hx=x+side*11+(u-x)/5, hy=y+(v-y)/4;
        line(p,x+side*4,y+4,hx,hy,6,RUST);
        line(p,hx,hy,u,v,3,SKIN);
        int a=(int)(7*(1.f-contact)), b=(int)(7*contact);
        line(p,u-a,v-b,u+a,v+b,4,ICE);
        box(p,hx-2,hy-2,5,5,cap);
    }
}

/* Three-by-five status type, rows packed from top to bottom. */
static void label(Canvas p,int x,const char *name,Pixel color)
{
    static const unsigned short glyph[26]={
        025755,065656,034443,0,074647,0,0,0,072227,0,0,044447,057755,
        0,0,0,075573,065655,034216,072222,055557,0,055775,0,055222,071247
    };
    for (;*name;name++,x+=8) {
        unsigned bits=glyph[*name-'A'];
        for (int i=0;i<15;i++) if (bits&(1u<<(14-i)))
            box(p,x+2*(i%3),196+2*(i/3),2,2,color);
    }
}

static void digit(Canvas p,int n,int x,int y)
{
    static const unsigned short digits[10]={
        075557,026227,071747,071717,055711,074717,074757,071111,075757,075717
    };
    for (int i=0;i<15;i++) if (digits[n]&(1u<<(14-i)))
        box(p,x+2*(i%3),y+2*(i/3),2,2,SUN);
}

void render(Pixel *pixels,Scene s,float speed)
{
    Canvas p={pixels,0,SIDE};
    cave(p);
    stone(p,s);
    if (s.workers==1) miner(p,s);
    else crew(p,s);
    box(p,0,190,SIDE,21,INK);
    label(p,40,stone_names[s.preset],palette[s.preset][1]);
    for (int i=0;i<MAX_WORKERS;i++)
        box(p,111+i*10,197,7,8,i<s.workers ? GOLD : WALL);
    digit(p,s.workers,194,196);
    box(p,0,6,SIDE,19,INK);
    for (int i=0;i<s.life;i++) {
        int start=i*156/s.life;
        box(p,16+start,12,(i+1)*156/s.life-start-2,6,i<s.hits ? GOLD : WALL);
    }
    digit(p,s.hits/10,182,10);
    digit(p,s.hits%10,190,10);
    line(p,199,19,203,10,1,ICE);
    digit(p,s.life/10,207,10);
    digit(p,s.life%10,215,10);
    box(p,40,224,161,2,WALL);
    for (int i=-4;i<=4;i++) box(p,120+i*20,222,1,6,EDGE);
    box(p,118+(int)(speed*20.f),220,5,10,speed<0 ? TEAL : GOLD);
}
