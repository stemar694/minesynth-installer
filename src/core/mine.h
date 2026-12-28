#ifndef MINE_H
#define MINE_H
#include <stdint.h>
enum { SIDE = 240, HITS = 10, MAX_LIFE = 24, MAX_WORKERS = 8, STONES = 5 };
typedef struct {
    float time, speed;
} Clock;
typedef struct {
    int hits, radius, workers, preset, life;
    float phase, debris;
} Scene;
extern const char *const stone_names[STONES];
void set_speed(Clock *clock, float speed);
void advance(Clock *clock, float seconds);
int rock_radius(int hits,int life);
Scene rock_scene(float time,int life);
Scene sample_scene(float time);
void render(uint16_t *pixels, Scene scene, float speed);
#endif
