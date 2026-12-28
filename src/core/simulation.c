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
               phase, hits == life ? phase : 0.f};
    return s;
}

Scene sample_scene(float time) { return rock_scene(time,HITS); }

const char *const stone_names[STONES] = {"QUARRY","BASALT","QUARTZ","ICE","EMBER"};
