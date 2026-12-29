#ifndef MINE_HALL_H
#define MINE_HALL_H
#include <stdint.h>
#include "mine.h"

/* Delay lengths at 22.05 kHz. Absorption changes the colour of the
   first reflections as well as the sound fed back into the room. */
typedef struct {
    int length[4], diffuser, decay, brightness, spread, gain;
} Room;
typedef struct {
    int16_t lines[4][1801], diffuser[307];
    int pos[4], ap, low[4], wet, prev, half, age, room_id, fade, old;
    Room room;
} Hall;

/* Called once per block. Copy coefficients into RAM and invalidate stale
   taps without clearing the full delay buffers in the audio interrupt. */
static inline void hall_select(Hall *h,int biome)
{
    static const Room rooms[BIOMES]={
        {{ 421, 661, 907,1229},  71,154,207, 48, 9}, /* quarry: separate slaps */
        {{ 773, 947,1087,1373}, 191,214,248,148, 7}, /* frost: bright wash */
        {{ 307, 443, 593, 719}, 127,182, 63, 85,12}, /* magma: muffled rumble */
        {{ 149, 229, 313, 419},  41, 96,127, 34, 8}, /* grove: early and short */
        {{ 521, 557, 617, 653}, 103,225,230,191, 8}, /* geode: tight shimmer */
        {{1193,1399,1601,1801}, 307,235,105,163,10}  /* abyss: distant, dark */
    };
    if (h->room_id==biome+1) return;
    h->old=h->wet;
    h->fade=128;
    h->room=rooms[biome];
    h->room_id=biome+1;
    h->wet=h->age=h->prev=h->half=h->ap=0;
    for (int j=0;j<4;j++) h->pos[j]=h->low[j]=0;
}

#ifdef __GNUC__
__attribute__((always_inline))
#endif
static inline int hall_sample(Hall *h,int dry,int amount)
{
    if (!amount) {
        h->room_id=h->wet=0;
        return dry;
    }
    const Room *r=&h->room;
    h->half^=1;
    if (h->half) {
        int sum=0;
        for (int j=0;j<4;j++) {
            int length=r->length[j], k=h->pos[j];
            int tap=h->age<length ? 0 : h->lines[j][k];
            int low=(tap*r->brightness+h->low[j]*(256-r->brightness))/256;
            h->low[j]=low;
            int feedback=(dry+h->prev)/8+low*r->decay/256;
            h->lines[j][k]=feedback>32000 ? 32000 : feedback< -32000 ? -32000 : feedback;
            h->pos[j]=k+1==length ? 0 : k+1;
            sum+=low;
        }
        int delayed=h->age<r->diffuser ? 0 : h->diffuser[h->ap];
        int direct=sum/8, feed=direct+delayed/2;
        h->diffuser[h->ap]=(int16_t)feed;
        h->ap=h->ap+1==r->diffuser ? 0 : h->ap+1;
        h->wet=(direct*(256-r->spread)+(delayed-feed/2)*r->spread)/256;
        if (h->age<1801) h->age++;
    }
    h->prev=dry;
    int tail=h->wet;
    if (h->fade) tail+=h->old*h->fade--/128;
    /* Full depth leaves one quarter of the direct strike. */
    int sample=(dry*(32-3*amount)+tail*amount*r->gain*4)/32;
    return sample>23999 ? 23999 : sample< -23999 ? -23999 : sample;
}
#endif
