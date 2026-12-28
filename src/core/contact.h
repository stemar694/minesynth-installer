#ifndef CONTACT_H
#define CONTACT_H
#include <stdint.h>
enum { CONTACT_FRAMES=12288, ROLL_FRAMES=88200 };
typedef struct {
    uint32_t random, p, q;
    int age, low, grit, metal, body, chip, tool;
} Contact;
void start_contact(Contact *c,int tool,uint32_t seed);
int16_t contact_frame(Contact *c);
typedef struct { int age, clock, level; uint32_t seed; } Roll;
/* A short accelerando on a noise drum. The regular timeline keeps running. */
#ifdef __GNUC__
__attribute__((always_inline))
#endif
static inline int roll_frame(Roll *r)
{
    if (!r->age) return 0;
    if (--r->clock<=0 && r->age<76000) {
        r->clock=7200-r->age/13;
        r->level=2600+r->age/22;
    }
    if (r->age==78000) r->level=9800;
    r->seed=r->seed*1664525u+1013904223u;
    int sample=((int)(r->seed>>16)-32768)*r->level/32768;
    r->level-=(r->level+511)/512;
    if (++r->age>ROLL_FRAMES) r->age=0;
    return sample;
}
#endif
