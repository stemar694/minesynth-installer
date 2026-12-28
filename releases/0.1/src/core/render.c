#include "mine.h"
#include <math.h>
#include <stdlib.h>

/* RGB565. All coordinates are in virtual pixels. */
enum { INK=0x1085, FAR=0x1928, WALL=0x21cb, EDGE=0x32ad,
       TEAL=0x45b4, ICE=0xaffb, GOLD=0xfe04, SUN=0xffb0,
       RUST=0xa206, SKIN=0xfc4a, BOOT=0x5168, BLUE=0x3371 };
typedef uint16_t Pixel;

static void box(Pixel *p, int x, int y, int w, int h, Pixel c)
{
    for (int j=y; j<y+h && j<SIDE; ++j)
        if (j>=0)
            for (int i=x; i<x+w && i<SIDE; ++i)
                if (i>=0) p[j*SIDE+i]=c;
}

static void line(Pixel *p,int x,int y,int u,int v,int width,Pixel c)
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

static void cave(Pixel *p)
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

static void stone(Pixel *p,Scene s)
{
    int r=s.radius, x=132, y=182-r;
    if (r) {
        /* Chisel flat facets out of the stepped silhouette. */
        for (int j=-r;j<r;j++) {
            int w=r-(abs(j)>r/2 ? abs(j)-r/2 : 0);
            w-=w%2;
            box(p,x-w,y+j,2*w,1,INK);
            if (abs(j)>r-3) continue;
            int k=j<0 ? r/3-j/2 : r/3-j/3;
            if (k>w-2) k=w-2;
            box(p,x-w+2,y+j,2*w-4,1,EDGE);
            box(p,x-w+2,y+j,w+k-2,1,j < -r/2 ? ICE : TEAL);
            if (j>0) box(p,x-w+2,y+j,w-j/2,1,BLUE);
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
        int u=x-r/2+(int)(cosf(a)*reach*t);
        int v=y-r/2-(r ? 0 : 18)+(int)((sinf(a)-1.f)*reach*t+(r ? 70.f : 180.f)*t*t);
        int size=(int)((r ? 5 : 12)*(1.f-t));
        if (v<184) box(p,u,v,size,size,i%3 ? (r ? SUN : TEAL) : ICE);
    }
}

static void miner(Pixel *p, Scene s)
{
    /* Hold contact, lift slowly, then accelerate into the next hit. */
    float f=s.phase;
    float lift=f<.1f ? 0.f : f<.75f ? (f-.1f)/.65f :
               1.f-16.f*(f-.75f)*(f-.75f);
    if (s.hits==HITS) lift=fminf(1.f, fmaxf(0.f, (f-.25f)*2.f));
    if (!s.hits && f<.75f) lift=1.f;
    int x=57-(int)(lift*7), y=151-(int)(lift*6);
    box(p,35,168,14,14,BOOT);
    box(p,56,168,15,14,BOOT);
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
    if (s.hits<HITS && f>.75f) r-=3;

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

void render(Pixel *p,Scene s,float speed)
{
    cave(p);
    stone(p,s);
    miner(p,s);
    for (int i=0;i<HITS;i++)
        box(p,51+i*14,12,11,5,i<s.hits ? GOLD : WALL);
    box(p,40,224,161,2,WALL);
    for (int i=-4;i<=4;i++) box(p,120+i*20,222,1,6,EDGE);
    box(p,118+(int)(speed*20.f),220,5,10,speed<0 ? TEAL : GOLD);
}
