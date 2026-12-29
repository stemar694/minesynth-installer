#include "mine.h"
#include <math.h>

void set_speed(Clock *clock, float speed)
{
    clock->speed = fminf(4.f, fmaxf(-4.f, speed));
}

/* One second per blow, then one second for the fragments to settle.
   Keep the playhead bounded so long sessions retain fractional precision. */
void advance(Clock *clock, float seconds)
{
    const float period = HITS + 1.f;
    float t = fmodf(clock->time + seconds * clock->speed, period);
    if (t < 0.f) t += period;
    clock->time = t >= period ? 0.f : t;
}

int rock_radius(int hits,int life)
{
    return hits>=life ? 0 : 42-30*hits/life;
}

Scene rock_scene(float time,int life)
{
    int hits = (int)time;
    float phase = time - hits;
    Scene s = {hits, rock_radius(hits,life), 1, 0, life,
               phase, hits == life ? phase : 0.f, {0}, {.page=0}, 0};
    return s;
}

Scene sample_scene(float time) { return rock_scene(time,HITS); }

const char *const tool_names[TOOLS]={"PICKAXE","HAMMER","AXE","SWORD","CHISEL","MAUL","DRILL","FORK"};
const char *const biome_names[BIOMES]={"QUARRY","FROST","MAGMA","GROVE","GEODE","ABYSS"};
const uint8_t hall_decay[BIOMES]={157,201,133,109,218,232};
const uint8_t milestones[5]={0,8,24,48,MAX_XP};

int level(int xp)
{
    int rank=1;
    while (rank<5 && xp>=milestones[rank]) rank++;
    return rank;
}

void progress(Gear *g,const volatile uint8_t *xp,uint32_t now)
{
    if (now-g->notice_at>=1600) g->promoted=0;
    for (int i=0;i<MAX_WORKERS;i++) {
        int value=xp[i];
        if (level(value)>level(g->xp[i])) {
            g->promoted=i+1;
            g->notice_at=now;
        }
        g->xp[i]=value;
    }
}

void equip(Gear *g,int workers,int move,int change)
{
    if (g->selected>=workers) g->selected=workers-1;
    g->selected=(g->selected+workers+move%workers)%workers;
    uint8_t *t=&g->tool[g->selected];
    int available=3+level(g->xp[g->selected]);
    *t=(*t+available+change%available)%available;
}

int stone_key(int key,int preset)
{
    int note=key+rock[preset].shift;
    while (note<0) note+=12;
    while (note>127) note-=12;
    return note;
}

/* Keyboard semitones, body Hz, overtone ratio, damping, tail, grit,
   rebound, metal mode, then highlight, face, shadow and lower facet. */
const Material rock[STONES]={
    {"QUARRY", 0, 185.f, 4.19f, .99930f, .9987f, .31f, .21f, 1.76f, {0xaffb,0x45b4,0x32ad,0x3371}},
    {"BASALT", -12, 78.f, 2.37f, .99970f, .9991f, .14f, .06f, 1.88f, {0xce9f,0x848f,0x4a2d,0x3149}},
    {"QUARTZ", 7, 305.f, 3.11f, .99989f, .9998f, .06f, .03f, 1.55f, {0xff9f,0xd4df,0x896f,0x6010}},
    {"ICE", 12, 426.f, 4.56f, .99949f, .9996f, .20f, .12f, 1.61f, {0xffff,0x86ff,0x347e,0x1256}},
    {"EMBER", -7, 118.f, 1.53f, .99978f, .9994f, .36f, .15f, 1.91f, {0xffb0,0xfbc5,0xc165,0x7805}},
    {"GRANITE", -3, 156.f, 3.22f, .99948f, .9988f, .30f, .17f, 1.81f, {0xef7d,0xad56,0x632e,0x422a}},
    {"MARBLE", 4, 233.f, 2.68f, .99974f, .9996f, .10f, .09f, 1.69f, {0xffff,0xdedb,0x9554,0x6371}},
    {"SLATE", -5, 138.f, 4.91f, .99920f, .9983f, .32f, .19f, 1.74f, {0xceff,0x7cf5,0x4390,0x21ea}},
    {"OBSIDIAN", -9, 110.f, 5.76f, .99983f, .9997f, .12f, .05f, 1.48f, {0xd51f,0x825b,0x48d2,0x2889}},
    {"JADE", 3, 220.f, 2.54f, .99979f, .9994f, .09f, .08f, 1.71f, {0xcff9,0x4ed0,0x248c,0x11e7}},
    {"OPAL", 9, 311.f, 3.43f, .99987f, .9997f, .07f, .04f, 1.51f, {0xffff,0x8ffd,0xc49f,0x6479}},
    {"PYRITE", 2, 208.f, 5.08f, .99962f, .9995f, .24f, .16f, 1.59f, {0xfffb,0xf6e5,0xa444,0x6243}},
    {"PUMICE", 5, 247.f, 2.15f, .99898f, .9979f, .35f, .21f, 1.83f, {0xf77a,0xcd92,0x9410,0x62ea}},
    {"FLINT", 6, 262.f, 4.73f, .99925f, .9988f, .29f, .20f, 1.63f, {0xe71c,0x9597,0x534e,0x29ca}},
    {"CHALK", -1, 175.f, 1.87f, .99881f, .9977f, .36f, .13f, 1.89f, {0xffff,0xef9b,0xb616,0x7bf0}},
    {"GNEISS", -4, 147.f, 3.95f, .99951f, .9987f, .25f, .16f, 1.73f, {0xff3a,0xbcd5,0x738e,0x51ca}},
    {"SHALE", -8, 117.f, 2.83f, .99912f, .9980f, .34f, .21f, 1.85f, {0xe671,0xa46f,0x732b,0x41c7}},
    {"COAL", -15, 78.f, 1.62f, .99926f, .9981f, .30f, .12f, 1.94f, {0xc638,0x7410,0x39eb,0x18c6}},
    {"ONYX", -10, 104.f, 3.47f, .99982f, .9993f, .08f, .04f, 1.77f, {0xcf1e,0x74db,0x3a90,0x20e8}},
    {"RUBY", 10, 330.f, 3.17f, .99986f, .9996f, .09f, .06f, 1.56f, {0xfdf6,0xfa8b,0xb067,0x680a}},
    {"TOPAZ", 11, 349.f, 3.75f, .99981f, .9995f, .08f, .07f, 1.53f, {0xfff7,0xfe68,0xe3c3,0x91e4}},
    {"EMERALD", 8, 294.f, 2.91f, .99987f, .9998f, .06f, .04f, 1.64f, {0xdffb,0x57b0,0x04a9,0x0246}},
    {"DIAMOND", 15, 440.f, 5.51f, .99991f, .9999f, .05f, .02f, 1.42f, {0xffff,0xbfff,0x771f,0x4c3b}},
    {"AMBER", -2, 165.f, 1.92f, .99934f, .9986f, .17f, .13f, 1.87f, {0xfff2,0xfd82,0xc302,0x8204}},
    {"COPPER", 1, 196.f, 4.31f, .99968f, .9995f, .21f, .14f, 1.65f, {0xfec9,0xe406,0x9a47,0x59a5}},
    {"IRON", -11, 98.f, 5.31f, .99975f, .9997f, .19f, .08f, 1.58f, {0xe77d,0x9cf4,0x5acd,0x3189}},
    {"SILVER", 13, 392.f, 4.77f, .99985f, .9998f, .07f, .05f, 1.46f, {0xffff,0xce7c,0x8496,0x4b30}},
    {"GOLD", -6, 131.f, 2.43f, .99962f, .9992f, .14f, .08f, 1.79f, {0xfff5,0xff03,0xd441,0x8aa2}},
    {"MAGMA", -16, 73.f, 1.43f, .99983f, .9989f, .36f, .18f, 1.95f, {0xffe9,0xf982,0xa825,0x6007}},
    {"CRYSTAL", 14, 415.f, 3.93f, .99990f, .9999f, .06f, .03f, 1.49f, {0xe7ff,0x9e9f,0x69fb,0x4072}},
    {"LAVA", -14, 82.f, 1.76f, .99966f, .9984f, .35f, .19f, 1.93f, {0xfeec,0xec26,0x91a3,0x5106}},
    {"METEOR", -13, 87.f, 6.05f, .99984f, .9996f, .27f, .11f, 1.67f, {0xfebf,0xb37c,0x61d3,0x302a}},
};
