#ifndef MINE_HALL_H
#define MINE_HALL_H
#include <stdint.h>
/* Four damped combs and a diffuser at half rate. Delay lengths are
   relatively prime. The caller owns the buffers, never on the ISR stack. */
typedef struct {
    int16_t lines[4][1009], diffuser[223];
    int pos[4], ap, low[4], wet, prev, half, drain;
} Hall;

#ifdef __GNUC__
__attribute__((always_inline))
#endif
static inline int hall_sample(Hall *h,int dry,int amount,int decay)
{
    if (amount) h->drain=24000;
    else if (!h->drain) return dry;
    else {
        /* Drain the delays while bypassed so an old tail cannot freeze. */
        --h->drain;
        decay=0;
    }
    int input=amount ? dry : 0;
    h->half^=1;
    if (h->half) {
        int sum=0;
        for (int j=0;j<4;j++) {
            int length=j==0 ? 601 : j==1 ? 743 : j==2 ? 877 : 1009;
            int k=h->pos[j], tap=h->lines[j][k];
            h->low[j]=(h->low[j]+tap)/2;
            int feedback=(input+h->prev)/8+h->low[j]*decay/256;
            h->lines[j][k]=feedback>32000 ? 32000 : feedback< -32000 ? -32000 : feedback;
            h->pos[j]=k+1==length ? 0 : k+1;
            sum+=tap;
        }
        int delayed=h->diffuser[h->ap];
        int feed=sum/8+delayed/2;
        h->diffuser[h->ap]=(int16_t)feed;
        h->ap=h->ap==222 ? 0 : h->ap+1;
        h->wet=delayed-feed/2;
    }
    h->prev=input;
    if (!amount) return dry;
    int sample=dry+(h->wet*amount)/4;
    return sample>23999 ? 23999 : sample< -23999 ? -23999 : sample;
}
#endif
