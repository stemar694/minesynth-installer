#include "mine.h"
#include "contact.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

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

/* Backdrop motion follows the stone clock, including reverse and pause. */
static void landscape(Canvas p,Scene s)
{
    int b=s.panel.patch.biome;
    if (!b) { cave(p); return; }
    static const Pixel colors[BIOMES][5]={
        {FAR,WALL,EDGE,TEAL,ICE},
        {0x112d,0x1af1,0x3538,0x751f,0xdfff},
        {0x2908,0x590b,0x91aa,0xfbc2,0xff07},
        {0x0927,0x11a8,0x1aea,0x5d69,0xbfae},
        {0x202a,0x38ae,0x6216,0xb337,0xf5df},
        {0x0806,0x08ca,0x0930,0x03f1,0x66ff}
    };
    const Pixel *c=colors[b];
    int tick=(int)((s.hits+s.phase)*32);
    box(p,0,0,240,240,c[0]);
    for (int i=0;i<30;i++) {
        int x=i*8,d=abs(120-x);
        int roof=30+d*d/270+(i*19%14);
        int floor=172-d/4-i*7%25;
        box(p,x,0,8,roof,c[1]);
        box(p,x,floor,8,192-floor,c[1]);
        if (b==1) {
            int h=6+(i*17)%30;
            for (int j=0;j<h;j+=3) {
                int w=1+(h-j)*4/h;
                box(p,x+4-w,roof+j-3,2*w,3,c[2]);
                box(p,x+4-w,roof+j-3,1,3,c[4]);
            }
        } else if (b==2 && (i==2 || i==22 || i==27)) {
            box(p,x,roof,7,183-roof,c[2]);
            box(p,x+1,roof,4,183-roof,c[3]);
            for (int j=0;j<4;j++)
                box(p,x+2,roof+(tick+i+j*19)%(171-roof),2,8,c[4]);
        } else if (b==3) {
            int h=10+i*31%49;
            box(p,x,roof,2,h,c[2]);
            for (int j=4;j<h;j+=8)
                box(p,x+(j%16==4 ? 1 : -4),roof+j,5,4,c[3]);
            box(p,x,floor,8,3,c[2]);
        } else if (b==4 && i%3==0) {
            int h=28+i*43%57;
            for (int j=0;j<h;j+=2) {
                int w=j<10 ? j : 10;
                int u=x+(h-j)/4;
                box(p,u-w,183-h+j,2*w,2,c[2]);
                box(p,u-w,183-h+j,w,2,c[3]);
                if (j<20) box(p,u-w,183-h+j,2,2,c[4]);
            }
        } else if (b==5 && i%5==1) {
            int y=54+(i*17)%85+(int)(5*sinf(.10f*tick+i));
            box(p,x-7,y,16,6,c[2]);
            box(p,x-4,y-4,10,5,c[3]);
            box(p,x-2,y-3,3,2,c[4]);
            for (int j=0;j<3;j++)
                line(p,x-5+j*5,y+6,x-5+j*5+(tick/6+j)%5-2,y+14+j,1,c[3]);
        }
    }
    for (int i=0;i<34;i++) {
        int y=(i*37+tick)%155;
        box(p,(i*71+tick/5)%240,26+(b==1 ? y : 154-y),2,2,c[i%4 ? 3 : 4]);
    }
    box(p,0,182,240,8,c[2]);
    for (int i=0;i<15;i++) box(p,i*16,182,14,2,c[3]);
}

static void stone(Canvas p,Scene s)
{
    int r=s.radius, x=s.workers==1 ? 132 : 120, y=s.workers==1 ? 182-r : 126;
    const Pixel *c=rock[s.preset].color;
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

/* (a,b) is perpendicular to the handle. */
static void tool_head(Canvas p,int tool,int hx,int hy,int u,int v,int a,int b,int w)
{
    switch (tool) {
    case MACE:
        line(p,u-a,v-b,u+a,v+b,w,GOLD);
        line(p,u-b,v+a,u+b,v-a,w,GOLD);
        box(p,u-w*2,v-w*2,w*4,w*4,EDGE);
        box(p,u-w,v-w,w*2,w*2,ICE);
        break;
    case SAW:
        line(p,hx,hy,u,v,2*w,EDGE);
        for (int i=1;i<=5;i++) {
            int x=hx+(u-hx)*i/5,y=hy+(v-hy)*i/5;
            line(p,x,y,x+a/2,y+b/2,w,ICE);
        }
        break;
    case BELL:
        line(p,u-a,v-b,u+a,v+b,w,GOLD);
        line(p,u+b,v-a,u-a,v-b,w,GOLD);
        line(p,u+b,v-a,u+a,v+b,w,SUN);
        box(p,u-b/2-w,v+a/2-w,2*w,2*w,SKIN);
        break;
    case SPEAR:
        line(p,hx,hy,u,v,w,TEAL);
        line(p,u+b+a/2,v-a+b/2,u,v,w,0xffff);
        line(p,u+b-a/2,v-a-b/2,u,v,w,ICE);
        break;
    case CHISEL:
        line(p,u+b,v-a,u,v,2*w,ICE);
        line(p,u-a,v-b,u+a,v+b,w,GOLD);
        break;
    case MAUL:
        line(p,u-a,v-b,u+a,v+b,4*w,EDGE);
        line(p,u-a,v-b-w,u+a,v+b-w,2*w,0xca1e);
        box(p,u-w,v-w,2*w,2*w,0xffff);
        break;
    case DRILL:
        line(p,hx,hy,u,v,2*w,GOLD);
        for (int j=1;j<=3;j++) {
            int x=hx+(u-hx)*j/4,y=hy+(v-hy)*j/4;
            line(p,x-a/2,y-b/2,x+a/2,y+b/2,w,BOOT);
        }
        box(p,u-w,v-w,2*w,2*w,ICE);
        break;
    case FORK:
        line(p,u+b-a,v-a-b,u+b+a,v-a+b,w,TEAL);
        for (int j=-1;j<=1;j+=2)
            line(p,u+b+j*a,v-a+j*b,u-b+j*a,v+a+j*b,w,0xfe9f);
        break;
    case HAMMER:
        line(p,u-a,v-b,u+a,v+b,3*w,BOOT);
        line(p,u-a,v-b-w,u+a,v+b-w,2*w,GOLD);
        line(p,u-a,v-b,u-a/2,v-b/2,2*w,SUN);
        break;
    case AXE:
        line(p,u+a/2,v+b/2,u-a,v-b,2*w,RUST);
        line(p,u-a+b/2,v-b-a/2,u-a-b/2,v-b+a/2,2*w,0xfacd);
        line(p,u-a+b/2,v-b-a/2,u-3*a/2,v-3*b/2,w,0xffff);
        line(p,u-3*a/2,v-3*b/2,u-a-b/2,v-b+a/2,w,0xffff);
        break;
    case SWORD:
        line(p,hx,hy,u,v,2*w,TEAL);
        line(p,hx,hy,u,v,w,0xffff);
        line(p,hx-a,hy-b,hx+a,hy+b,w,GOLD);
        break;
    default:
        line(p,u-a,v-b,u+a,v+b,2*w,EDGE);
        line(p,u-a,v-b-1,u+a,v+b-1,w,ICE);
        line(p,u+a,v+b,u+a-b/2,v+b+a/2,w,ICE);
    }
}

/* One excursion between this worker's own strikes. Fade the path at
   the shaft and reach the original contact pose at each strike. */
typedef struct { int x,y,step; } Walk;
static Walk walk(const Scene *s,int i)
{
    Motion m=s->panel.patch.motion[i];
    float clock=s->hits+s->phase;
    int n=s->workers;
    float t=((s->hits+n-1-i)%n+s->phase)/n;
    float gate=fminf(1.f,fminf(clock*1.6f,(s->life+1-clock)*1.6f));
    float distance=m.range*gate*4.f*t*(1.f-t);
    float angle=t*(1.f+.375f*m.pace)*6.283185f+i*1.7f;
    float swing=sinf(angle);
    int foot=(int)(distance*.5f*sinf(angle*3.f));
    return (Walk){(int)(distance*(2.5f*swing+.45f)),
        -(int)(distance*(1.f+.8f*cosf(angle)))-abs(foot)/2,foot};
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
    Walk w=walk(&s,0);
    x+=w.x;
    y+=w.y+(int)(recoil*(s.panel.patch.motion[0].force-4));
    box(p,35+w.x+w.step,163+w.y,14,19,BOOT);
    box(p,56+w.x-w.step,163+w.y,15,19,BOOT);
    box(p,34+w.x+w.step,176+w.y,19,6,RUST);
    box(p,56+w.x-w.step,176+w.y,20,6,RUST);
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
    tool_head(p,s.gear.tool[0],hx,hy,u,v,a,b,4);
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
        Walk w=walk(&s,i);
        x+=side*w.x;
        y+=w.y;
        int winding=s.hits<s.life && s.hits%s.workers==i;
        int struck=s.hits && (s.hits-1)%s.workers==i;
        float contact=0.f;
        if (winding && s.phase>.5f) contact=2.f*s.phase-1.f;
        if (struck && s.phase<.5f) contact=1.f-2.f*s.phase;
        float force=s.panel.patch.motion[i].force*.125f;
        contact*=1.f-force+force*contact;
        contact*=contact;
        int r=s.radius ? s.radius : 12;
        if (winding && s.hits+1<s.life) r=rock_radius(s.hits+1,s.life);
        int tx=120-side*(r-3), ty=126+(y-126)*r/150;
        int u=x+side*22+(int)((tx-x-side*22)*contact);
        int v=y-27+(int)((ty-y+27)*contact);
        Pixel cap=contact>.45f ? SUN : GOLD;
        /* Alternating crews wear blue and copper work clothes. */
        int woman=i%2;
        y+=(int)(contact*(1.f+4.f*force)+1.6f*sinf((s.hits+s.phase)*6.283185f+i));
        if (woman) {
            int swing=(int)(5.f*contact);
            line(p,x-side*8,y-10,x-side*(14+swing),y-6,6,RUST);
            line(p,x-side*(14+swing),y-6,x-side*14,y+3-swing,5,0xd365);
            box(p,x-side*14-2,y-swing,4,3,GOLD);
        }
        box(p,x-10+w.step,y+9,8,7,BOOT);
        box(p,x+2-w.step,y+9,8,7,BOOT);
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
        tool_head(p,s.gear.tool[i],hx,hy,u,v,a,side*b,3);
        box(p,hx-2,hy-2,5,5,cap);
    }
}

/* Three-by-five status type, rows packed from top to bottom. */
static void label(Canvas p,int x,int y,const char *name,Pixel color)
{
    static const unsigned short glyph[26]={
        025755,065656,034443,065556,074647,074644,034553,055755,072227,
        011152,055655,044447,057755,065555,025552,075744,075573,065655,
        074717,072222,055557,055552,055775,055255,055222,071247
    };
    for (;*name;name++,x+=8) {
        unsigned bits=*name==' ' ? 0 : glyph[*name-'A'];
        for (int i=0;i<15;i++) if (bits&(1u<<(14-i)))
            box(p,x+2*(i%3),y+2*(i/3),2,2,color);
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

static void equipment(Canvas p,Scene s)
{
    int worker=s.gear.selected, tool=s.gear.tool[worker];
    int xp=s.gear.xp[worker], lv=level(xp);
    box(p,7,28,226,160,EDGE);
    box(p,9,30,222,156,INK);
    label(p,16,36,"WORKER",ICE);
    digit(p,worker+1,69,36);
    label(p,92,36,"LV",ICE);
    digit(p,lv,111,36);
    label(p,135,36,"XP",ICE);
    if (xp>=100) digit(p,xp/100,155,36);
    digit(p,xp/10%10,163,36);
    digit(p,xp%10,171,36);
    if (lv<LEVELS) {
        int goal=milestones[lv];
        line(p,181,46,185,36,1,ICE);
        if (goal>=100) digit(p,goal/100,190,36);
        digit(p,goal/10%10,198,36);
        digit(p,goal%10,206,36);
    } else label(p,190,36,"MAX",GOLD);
    box(p,16,50,207,3,WALL);
    int fill=lv==LEVELS ? 207 : (xp-milestones[lv-1])*207/(milestones[lv]-milestones[lv-1]);
    box(p,16,50,fill,3,TEAL);
    for (int i=0;i<MAX_WORKERS;i++) {
        int x=17+i*26;
        box(p,x,58,22,17,i==worker ? RUST : WALL);
        if (i<s.workers) digit(p,i+1,x+8,61);
        else box(p,x+8,65,6,2,EDGE);
    }
    for (int i=0;i<TOOLS;i++) {
        int x=17+(i%4)*52,y=78+i/4*25;
        box(p,x,y,49,24,tool==i ? GOLD : EDGE);
        box(p,x+2,y+2,45,20,tool==i ? BLUE : FAR);
        if (i>=3+lv) {
            box(p,x+9,y+4,8,8,EDGE);
            box(p,x+11,y+6,4,6,FAR);
            box(p,x+7,y+10,12,9,EDGE);
            label(p,x+25,y+7,"L",ICE);
            digit(p,i-2,x+34,y+7);
        } else {
            line(p,x+14,y+19,x+31,y+9,4,BOOT);
            line(p,x+14,y+19,x+31,y+9,2,SKIN);
            tool_head(p,i,x+17,y+17,x+31,y+9,5,5,2);
        }
    }
    label(p,120-4*(int)strlen(tool_names[tool]),154,tool_names[tool],SUN);
    if (s.gear.open==2) label(p,25,171,"ARROWS CHANGE  TAB EXIT",ICE);
    else label(p,18,171,"SELECT  PRESETS  EDIT OUT",ICE);
}

static void world(Canvas p,Panel u)
{
    box(p,11,30,218,23,INK);
    label(p,18,36,biome_names[u.patch.biome],SUN);
    label(p,90,36,"HALL",ICE);
    for (int j=0;j<8;j++) box(p,130+11*j,36,9,10,j<u.patch.hall ? TEAL : WALL);
    box(p,11,159,218,23,INK);
    label(p,20,165,u.desktop ? "LR BIOME   UP DOWN HALL" : "SELECT MINE  PRESETS HALL",ICE);
}

static void meter(Canvas p,int y,int value)
{
    for (int j=0;j<8;j++) box(p,112+12*j,y,10,9,j<value ? TEAL : WALL);
    digit(p,value,213,y);
}

static void movement(Canvas p,Panel u)
{
    Motion m=u.patch.motion[u.miner];
    box(p,8,29,224,69,INK);
    label(p,16,34,u.desktop ? "LR WORKER" : "SELECT WORKER",SUN);
    digit(p,u.miner+1,132,34);
    label(p,164,34,u.desktop ? "F EIGHT" : "REC EXIT",ICE);
    const char *names[]={"RANGE","PACE","FORCE"};
    const char *keys[]={"UD","PM","BR"};
    for (int i=0;i<3;i++) {
        int y=50+16*i;
        if (u.desktop) label(p,16,y,keys[i],GOLD);
        else digit(p,i+1,20,y);
        label(p,42,y,names[i],ICE);
        meter(p,y,i==0 ? m.range : i==1 ? m.pace : m.force);
    }
}

static void sequencer(Canvas p,Panel u)
{
    static const char *const names[]={"","SEQ","FX","ENV","LFO DEPTH"};
    Pattern *pat=&u.patch.pattern;
    box(p,7,30,226,155,EDGE);
    box(p,9,32,222,151,INK);
    label(p,16,41,names[u.page],ICE);
    label(p,110,41,"SLOT",GOLD);
    digit(p,u.slot+1,148,41);
    label(p,183,41,u.patch.enabled ? "PLAY" : "STOP",u.patch.enabled ? TEAL : SUN);
    if (u.page==SEQ) {
        for (int i=0;i<STEPS;i++) {
            int x=17+i*26, n=pat->stone[i];
            box(p,x,64,23,35,u.cursor==i ? GOLD : WALL);
            box(p,x+2,66,19,31,FAR);
            if (i>=pat->length) continue;
            box(p,x+4,69,15,10,rock[n].color[1]);
            digit(p,(n+1)/10,x+4,83);
            digit(p,(n+1)%10,x+13,83);
            if (u.patch.enabled && u.playing==i) box(p,x,101,23,3,TEAL);
        }
        label(p,18,113,rock[pat->stone[u.cursor]].name,ICE);
        label(p,142,113,"LENGTH",ICE);
        digit(p,pat->length,200,113);
        label(p,17,136,u.desktop ? "ARROWS STEP AND STONE" : "SELECT STEP   LAST KNOB",SUN);
        label(p,17,151,u.desktop ? "BRACKETS SLOT  MINUS PLUS" : "PRESETS SLOT  ALGO LENGTH",ICE);
    } else if (u.page==FX) {
        static const char *const voices[]={"STONE","ROUND","HOLLOW","BRASS","BUZZ"};
        label(p,30,69,"VOICE",ICE);
        label(p,112,69,voices[u.patch.tone.voice],SUN);
        label(p,30,93,"RING",ICE);
        meter(p,93,u.patch.tone.ring);
        label(p,30,117,"GRIT",ICE);
        meter(p,117,pat->grit);
        for (int i=0;i<3;i++) digit(p,i+1,17,69+i*24);
        label(p,17,141,u.desktop ? "LR VOICE  PM RING  UD GRIT" : "KNOBS IN ORDER",GOLD);
    } else if (u.page==ENV) {
        int ms=u.patch.attack;
        label(p,17,68,u.desktop ? "LEFT RIGHT" : "KNOB",ICE);
        if (!u.desktop) digit(p,1,55,68);
        label(p,103,68,"ATTACK",SUN);
        digit(p,ms/100,160,68);
        digit(p,ms/10%10,169,68);
        digit(p,ms%10,178,68);
        label(p,190,68,"MS",SUN);
        box(p,17,84,200,5,WALL);
        if (ms) box(p,17,84,ms*200/250,5,TEAL);
        label(p,17,103,u.desktop ? "UP DOWN" : "SELECT",ICE);
        label(p,103,103,"DECAY",SUN);
        digit(p,pat->decay,160,103);
        label(p,17,131,u.desktop ? "MINUS PLUS" : "KNOB",ICE);
        if (!u.desktop) digit(p,2,55,131);
        label(p,103,131,u.patch.stone_tune ? "KEYS STONE" : "KEYS EXACT",TEAL);
    } else {
        int value=u.page==FX ? pat->grit : pat->depth;
        for (int i=0;i<8;i++) box(p,23+25*i,81,20,21,i<value ? TEAL : WALL);
        digit(p,value,117,112);
        label(p,28,138,u.desktop ? "UP DOWN CHANGE VALUE" : "SELECT TO CHANGE VALUE",SUN);
    }
    label(p,17,168,u.desktop ? "PLAY P     SAVE ENTER" : "PLAY TOGGLE    SAVE BANK",TEAL);
}

/* A literal rock roll. Leave the sequencer and stone damage untouched. */
static void rock_roll(Canvas p,int age)
{
    float t=(float)age/ROLL_FRAMES, beat=t*37.699112f;
    int x=-25+(int)(290*t), y=158;
    int sway=(int)(sinf(beat)*7.f), hop=(int)(fabsf(sinf(beat))*9.f);
    box(p,71,39,98,22,INK);
    label(p,85,45,"RICK ROLL",GOLD);
    for (int i=0;i<30;i++)
        box(p,i*79%238,28+((i*37+age/290)%149),3,4,i%2 ? TEAL : GOLD);
    for (int j=-22;j<=22;j+=2) {
        int w=(int)sqrtf((float)(484-j*j));
        box(p,x-w,y+j,2*w,2,j<0 ? EDGE : BLUE);
    }
    for (int i=0;i<5;i++) {
        float a=x/22.f+i*1.256637f;
        int u=(int)(16*cosf(a)), v=(int)(16*sinf(a));
        line(p,x+u/2,y+v/2,x+u,y+v,3,i==0 ? SUN : INK);
    }
    int cx=x+sway,cy=y-46-hop;
    for (int side=-1;side<=1;side+=2) {
        int foot=x+side*9;
        line(p,cx,cy+9,foot,cy+16,6,BLUE);
        line(p,foot,cy+16,foot-sway,y-22,5,BOOT);
        box(p,foot-sway-4,y-24,10,4,RUST);
        line(p,cx,cy, cx+side*16,cy+side*sway,6,RUST);
        line(p,cx+side*16,cy+side*sway,cx+side*21,cy-7+side*sway,5,SKIN);
        box(p,cx+side*21-3,cy-10+side*sway,7,7,GOLD);
    }
    box(p,cx-9,cy-4,18,16,BLUE);
    box(p,cx-9,cy-18,18,15,SKIN);
    box(p,cx-10,cy-14,20,5,INK);
    box(p,cx-6,cy-14,3,2,ICE);
    box(p,cx+3,cy-14,3,2,ICE);
    box(p,cx-3,cy-7,6,2,0xffff);
    box(p,cx-9,cy-25,18,8,GOLD);
    box(p,cx-13,cy-20,26,4,GOLD);
    box(p,cx-3,cy-25,6,6,SUN);
}

void render(Pixel *pixels,Scene s,float speed)
{
    Canvas p={pixels,0,SIDE};
    landscape(p,s);
    if (s.roll) rock_roll(p,s.roll);
    else {
        stone(p,s);
        if (s.workers==1) miner(p,s);
        else crew(p,s);
    }
    box(p,0,190,SIDE,21,INK);
    if (s.gear.open) equipment(p,s);
    if (s.panel.page==ROAM) movement(p,s.panel);
    else if (s.panel.page==WORLD) world(p,s.panel);
    else if (s.panel.page) sequencer(p,s.panel);
    if (s.gear.promoted && !s.gear.open && !s.panel.page && !s.roll) {
        int i=s.gear.promoted-1;
        box(p,26,30,188,23,INK);
        label(p,32,36,"WORKER",ICE);
        digit(p,i+1,85,36);
        label(p,99,36,"UP",TEAL);
        label(p,130,36,tool_names[2+level(s.gear.xp[i])],GOLD);
    }
    if (s.panel.saved) {
        box(p,70,99,100,27,INK);
        label(p,80,108,s.panel.saved>0 ? "BANK SAVED" : "SAVE ERROR",SUN);
    }
    digit(p,(s.preset+1)/10,5,196);
    digit(p,(s.preset+1)%10,13,196);
    label(p,26,196,rock[s.preset].name,rock[s.preset].color[1]);
    int shift=s.panel.patch.stone_tune ? rock[s.preset].shift : 0;
    box(p,96,200,7,2,ICE);
    if (shift>0) box(p,99,197,2,8,ICE);
    if (!shift) box(p,96,200,7,2,INK);
    digit(p,abs(shift)/10,106,196);
    digit(p,abs(shift)%10,114,196);
    for (int i=0;i<MAX_WORKERS;i++)
        box(p,132+i*10,197,7,8,i<s.workers ? GOLD : WALL);
    digit(p,s.workers,220,196);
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
    if (s.panel.patch.enabled) {
        digit(p,s.panel.slot+1,8,220);
        digit(p,s.panel.playing+1,22,220);
        box(p,17,227,2,2,TEAL);
    }
    box(p,40,224,161,2,WALL);
    for (int i=-4;i<=4;i++) box(p,120+i*20,222,1,6,EDGE);
    box(p,118+(int)(speed*20.f),220,5,10,speed<0 ? TEAL : GOLD);
}
