#ifndef MINE_H
#define MINE_H
#include <stdint.h>
enum { SIDE = 240, HITS = 10, MAX_LIFE = 24, MAX_WORKERS = 8, STONES = 32 };
typedef struct {
    float time, speed;
} Clock;
#include "sequence.h"
enum { PICKAXE, HAMMER, AXE, SWORD, CHISEL, MAUL, DRILL, FORK, TOOLS };
typedef struct {
    uint8_t open, selected, tool[MAX_WORKERS], xp[MAX_WORKERS];
    uint8_t promoted;
    uint32_t notice_at;
} Gear;
typedef struct {
    const char *name;
    int shift;
    float base, ratio, decay, tail, noise, rebound, mode;
    uint16_t color[4];
} Material;
enum { BIOMES=6, MAX_XP=80 };
extern const char *const biome_names[BIOMES];
extern const uint8_t hall_decay[BIOMES];
extern const uint8_t milestones[5];
int level(int xp);
void progress(Gear *g,const volatile uint8_t *xp,uint32_t now);
extern const Material rock[STONES];
extern const char *const tool_names[TOOLS];
void equip(Gear *gear,int workers,int move,int change);
int stone_key(int key,int preset);
typedef struct {
    int hits, radius, workers, preset, life;
    float phase, debris;
    Gear gear;
    Panel panel;
    int roll;
} Scene;
void set_speed(Clock *clock, float speed);
void advance(Clock *clock, float seconds);
int rock_radius(int hits,int life);
Scene rock_scene(float time,int life);
Scene sample_scene(float time);
void render(uint16_t *pixels, Scene scene, float speed);
#endif
