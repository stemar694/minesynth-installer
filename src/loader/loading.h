// SPDX-License-Identifier: GPL-3.0-only
/* FM-1 RAM loader. All LCD transfers finish before returning to flash code. */
static unsigned shown;
static void block(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t color)
{
    if (fm1_lcd_timeouts) return;
    lcd_fill(x,y,w,h,color);
    lcd_sync();
}

/* Three bits per row, top row first. */
static void caption(unsigned y,const char *s,unsigned scale,uint16_t color)
{
    static const char alphabet[]="0123456789%ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static const uint16_t glyph[]={
        075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,051245,
        025755,065656,074447,065556,074647,074644,074557,055755,072227,011157,
        055655,044447,057755,065555,075557,075744,075571,075765,074717,072222,
        055557,055552,055775,055255,055222,071247
    };
    unsigned len=0;
    while (s[len]) len++;
    unsigned x=(240-(4*len-1)*scale)/2;
    for (;*s;s++,x+=4*scale) {
        unsigned i=0;
        while (alphabet[i] && alphabet[i]!=*s) i++;
        if (!alphabet[i]) continue;
        for (unsigned j=0;j<15;j++)
            if (glyph[i] & (1u<<(14-j)))
                block(x+j%3*scale,y+j/3*scale,scale,scale,color);
    }
}

static void loading(unsigned percent)
{
    if (fm1_lcd_timeouts || percent==shown) return;
    if (shown==100) {
        block(20,85,200,40,0);
        block(20,171,200,15,0);
        caption(171,"UPDATING",3,0xffff);
    }
    if (percent<shown) block(20,139,200,12,0x2146);
    shown=percent;
    if (percent) block(20,139,percent*2,12,0x67ba);
    block(56,85,128,40,0);
    char digits[]={(char)('0'+percent/10),(char)('0'+percent%10),'%',0};
    caption(85,digits+(percent<10),8,0xffff);
}

static void loading_start(void)
{
    lcd_init();
    if (fm1_lcd_timeouts) return;
    /* Pixel pickaxe */
    for (unsigned i=0;i<8;i++) block(98+i*5,47-i*5,6,6,0xfcc6);
    for (unsigned i=0;i<7;i++) block(113+i*5,9+i*5,9,8,0xb67c);
    caption(60,"MINESYNTH",3,0xfcc6);
    caption(207,"KEEP USB CONNECTED",3,0x67ba);
    shown=100;
    loading(0);
}

static void loading_result(int rc)
{
    if (fm1_lcd_timeouts) return;
    block(20,85,200,66,0);
    block(20,171,200,15,0);
    caption(97,rc?"ERROR":"RESTART",5,rc?0xf9e7:0x67ba);
    caption(171,rc?"CHECK INSTALLER":"UPDATE OK",3,0xffff);
    shown=100;
}
