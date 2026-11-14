/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#define CR_DESERT_ISLAND 1
#define __attribute__(x)
static uint16_t pixels[240*240], reference[240*240];
static unsigned blits, texts; static int saw_selected, saw_latch, saw_mute, saw_name;
static void lcd_sync(void) {}
static void lcd_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t *p)
{
    unsigned j; assert(x+w<=240 && y+h<=240); blits++;
    for(j=0;j<h;j++) memcpy(pixels+(y+j)*240+x,p+j*w,w*2);
}
static void text_hook(const char *s)
{
    texts++;
    if(!strcmp(s,"LATCH")) saw_latch=1;
    if(!strcmp(s,"MUTE")) saw_mute=1;
    if(strstr(s,"ISLAND PIANO")) saw_name=1;
}
#define GFX_HOOK_BEGIN() ((void)0)
#define GFX_HOOK_BLIT(x,y,r) ((void)0)
#define GFX_HOOK_PIXELS(n) ((void)0)
#define GFX_HOOK_TEXT(x0,y0,x1,y1,s,flags) ((void)(flags), text_hook(s))
#include "../firmware/src/gfx.c"
#include "../firmware/src/cr_di_settings.c"
#include "../firmware/src/cr_di_screen.c"
static unsigned count(int x0,int y0,int w,int h,uint16_t col)
{
    unsigned n=0; int x,y;
    for(y=y0;y<y0+h;y++) for(x=x0;x<x0+w;x++) n+=pixels[y*240+x]==swap16(col);
    return n;
}
static int differs(int y0,int h) { return memcmp(reference+y0*240,pixels+y0*240,(size_t)h*240*2) != 0; }
int main(void)
{
    cr_di_screen_t s={0}, keep; unsigned i, ink=0;
    cr_di_settings_defaults(&s.settings); s.active_slot=0; s.latch=1;
    s.settings.layer[1].mute=1; s.settings.layer[1].level=0;
    strcpy(s.sound_name[0],"ISLAND PIANO"); strcpy(s.sound_name[1],"LEAD FLUTE"); keep=s;
    cr_di_screen_draw(&s);
    assert(blits==6 && texts>0 && saw_latch && saw_mute && saw_name);
    /* The active slot (1) carries the gold focus border in the chord list. */
    saw_selected = count(CR_TH_SLOTS_X,CR_TH_LIST_DY+CR_TH_SLOTS_Y,CR_TH_SLOTS_W,CR_TH_SLOT_H,CR_TH_BORDER_ACT) > 20;
    assert(saw_selected);
    assert(!memcmp(&s,&keep,sizeof s));
    for(i=0;i<240*240;i++) ink+=pixels[i]!=0;
    assert(ink>500);
    if (getenv("DI_SCREEN_PPM")) {
        FILE *f=fopen(getenv("DI_SCREEN_PPM"),"wb"); assert(f);
        fprintf(f,"P6\n240 240\n255\n");
        for(i=0;i<240*240;i++) {
            unsigned c=swap16(pixels[i]);
            unsigned char rgb[3]={(c>>11)*255/31,((c>>5)&63)*255/63,(c&31)*255/31};
            assert(fwrite(rgb,1,3,f)==3);
        }
        assert(fclose(f)==0);
    }
    memcpy(reference,pixels,sizeof pixels);
    cr_di_screen_draw(&s); assert(!memcmp(reference,pixels,sizeof pixels));
    /* Each state lands in its own band: key info (2..27), slot list (28..163), layer boxes (163..237). */
    s.latch=0; cr_di_screen_draw(&s); assert(differs(CR_TH_KEY_Y,CR_TH_KEY_H));
    s=keep; s.active_slot=5; cr_di_screen_draw(&s); assert(differs(CR_TH_LIST_DY,CR_TH_LIST_H));
    s=keep; s.settings.layer[1].mute=0; cr_di_screen_draw(&s); assert(differs(CR_TH_BOX_Y,CR_TH_BOX_H));
    s=keep; strcpy(s.sound_name[0],"OTHER"); cr_di_screen_draw(&s); assert(differs(CR_TH_BOX_Y,CR_TH_BOX_H));
    /* Invalid external state is clamped; long names are safely ellipsised. */
    s.settings.slots[5]=(cr_di_slot_t){255,255,255,255,255}; memset(s.sound_name[0],'W',31); s.sound_name[0][31]=0;
    s.active_slot=5; cr_di_screen_draw(&s); assert(blits==42);
    s=keep; s.settings.layer[0].level=1; cr_di_screen_draw(&s); assert(differs(CR_TH_BOX_Y,CR_TH_BOX_H));
    s=keep; s.settings.slots[0].assigned=0; cr_di_screen_draw(&s); assert(differs(CR_TH_LIST_DY,CR_TH_LIST_H));
    puts("Desert Island screen: draw calls and framebuffer states passed"); return 0;
}
