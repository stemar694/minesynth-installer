#ifndef MINE_H
#define MINE_H
#include <stdint.h>
enum { SIDE = 240, HITS = 10 };
typedef struct {
    float time, speed;
} Clock;
typedef struct {
    int hits, radius;
    float phase, debris;
} Scene;
void set_speed(Clock *clock, float speed);
void advance(Clock *clock, float seconds);
Scene sample_scene(float time);
void render(uint16_t *pixels, Scene scene, float speed);
#endif
