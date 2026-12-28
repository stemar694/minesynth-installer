#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) abort(); } while (0)
static uint16_t screen[240][240];
static unsigned calls, fm1_lcd_timeouts;
static void lcd_init(void) { memset(screen,0,sizeof screen); }
static void lcd_sync(void) {}
static void lcd_fill(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t c)
{
    CHECK(x<240 && y<240 && w<=240-x && h<=240-y);
    calls++;
    for (unsigned j=y;j<y+h;j++)
        for (unsigned i=x;i<x+w;i++) screen[j][i]=c;
}
#include "../src/loader/loading.h"

static int has_color(uint16_t color)
{
    for (int y=85;y<125;y++)
        for (int x=0;x<240;x++)
            if (screen[y][x]==color) return 1;
    return 0;
}

int main(void)
{
    loading_start();
    for (unsigned sector=0;sector<=143;sector++) {
        unsigned percent=sector*99/143;
        loading(percent);
        CHECK(shown==percent && has_color(0xffff));
        for (unsigned x=0;x<200;x++)
            CHECK(screen[140][20+x]==(x<percent*2 ? 0x67ba : 0x2146));
        unsigned before=calls;
        loading(percent);
        CHECK(calls==before);
    }
    loading(0);
    CHECK(screen[140][20]==0x2146);
    loading_result(-7);
    CHECK(has_color(0xf9e7));
    loading(0);
    CHECK(!has_color(0xf9e7) && has_color(0xffff));
    loading(99);
    loading_result(0);
    CHECK(has_color(0x67ba));
    fm1_lcd_timeouts=1;
    unsigned before=calls;
    loading(12);
    loading_result(-1);
    CHECK(calls==before);
    return 0;
}
