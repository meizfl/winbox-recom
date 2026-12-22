/* Golden pixels captured from Wine's Windows GDI on a private Xvfb display.
 * System colors are fixed to this runtime's light palette before capture. */
#include "rt.h"
#include <SDL3/SDL.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"edge check failed at %d: %s\n",__LINE__,#x);return 1; } } while(0)
extern int ui_edge_theme_test(void);
static uint64_t api(CPU *c,const char *name,uint64_t a,uint64_t b,uint64_t d,uint64_t e) {
    c->r[RCX]=a;c->r[RDX]=b;c->r[R8]=d;c->r[R9]=e;
    if(!native_import(c,name) || c->failed) { fprintf(stderr,"edge API failed: %s\n",name);exit(1); }return c->r[RAX];
}
typedef struct { unsigned edge,flags,result;int rect[4];uint32_t pixels[17]; } EdgeReference;
#include "drawedge_reference.h"
int main(void) {
    CPU c;CHECK(cpu_init(&c));c.r[RSP]=c.stack_base+c.stack_size-264;
    SDL_SetEnvironmentVariable(SDL_GetEnvironment(),"SDL_VIDEO_DRIVER","dummy",true);
    uint64_t dc=api(&c,"GDI32.dll!CreateCompatibleDC",0,0,0,0),bitmap=api(&c,"GDI32.dll!CreateCompatibleBitmap",0,40,30,0);
    api(&c,"GDI32.dll!SelectObject",dc,bitmap,0,0);uint64_t rect=guest_alloc(&c,16),all=guest_alloc(&c,16),brush=api(&c,"GDI32.dll!CreateSolidBrush",0xe2e2e2,0,0,0);
    store(&c,all,32,0);store(&c,all+4,32,0);store(&c,all+8,32,40);store(&c,all+12,32,30);
    const int coords[][2]={{20,4},{20,5},{20,24},{20,25},{4,15},{5,15},{34,15},{35,15},{4,4},{5,5},{35,4},{34,5},{4,25},{5,24},{35,25},{34,24},{10,10}};
    for(unsigned n=0;n<sizeof reference/sizeof *reference;n++) {
        const EdgeReference *e=&reference[n];api(&c,"USER32.dll!FillRect",dc,all,brush,0);
        store(&c,rect,32,4);store(&c,rect+4,32,4);store(&c,rect+8,32,36);store(&c,rect+12,32,26);
        unsigned result=api(&c,"USER32.dll!DrawEdge",dc,rect,e->edge,e->flags);
        CHECK(result==e->result);
        for(int p=0;p<4;p++) CHECK((int)load(&c,rect+4*p,32)==e->rect[p]);
        for(unsigned p=0;p<17;p++) {
            uint32_t actual=api(&c,"GDI32.dll!GetPixel",dc,coords[p][0],coords[p][1],0);
            if(actual!=e->pixels[p]) { fprintf(stderr,"edge=%x flags=%x pixel=%u: %06x != Wine %06x\n",e->edge,e->flags,p,actual,e->pixels[p]);return 1; }
        }
    }
    /* FrameRect occupies pixels inside RECT, with no antialiased spill. */
    api(&c,"USER32.dll!FillRect",dc,all,brush,0);store(&c,rect,32,4);store(&c,rect+4,32,4);store(&c,rect+8,32,36);store(&c,rect+12,32,26);
    uint64_t black=api(&c,"GDI32.dll!CreateSolidBrush",0,0,0,0);CHECK(api(&c,"USER32.dll!FrameRect",dc,rect,black,0));
    for(int y=0;y<30;y++) for(int x=0;x<40;x++) {
        uint32_t expected=(x>=4 && x<36 && y>=4 && y<26 && (x==4 || x==35 || y==4 || y==25)) ? 0 : 0xe2e2e2;
        CHECK(api(&c,"GDI32.dll!GetPixel",dc,x,y,0)==expected);
    }
    CHECK(ui_edge_theme_test());printf("DrawEdge: %zu Wine cases, light/dark bevels and bitmap copies passed\n",sizeof reference/sizeof *reference);return 0;
}
