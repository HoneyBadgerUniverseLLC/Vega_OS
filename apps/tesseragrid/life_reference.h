/* SPDX-License-Identifier: MIT */
/* Test-only independent B/S reference for C89 through C11 ports.
 * No GUI, firmware dependency, or PRNG compatibility assumption. */
#ifndef TG_PORT_CONFORMANCE_H
#define TG_PORT_CONFORMANCE_H
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
typedef struct {
    void (*reset)(unsigned, unsigned, unsigned, unsigned, int);
    void (*set)(unsigned, unsigned, unsigned);
    unsigned (*get)(unsigned, unsigned);
    void (*step)(void);
    unsigned long (*generation)(void);
    unsigned long (*population)(void);
} tg_port_adapter;
static unsigned tg_ref_cell(const unsigned char *a, int x, int y,
                            unsigned w, unsigned h, int wrap)
{
    if (wrap) {
        x = (x + (int)w) % (int)w;
        y = (y + (int)h) % (int)h;
    }
    if (x < 0 || y < 0 || x >= (int)w || y >= (int)h) return 0;
    return a[(unsigned)y*w+(unsigned)x];
}
static void tg_ref_next(const unsigned char *a, unsigned char *b,
                        unsigned w, unsigned h, unsigned birth,
                        unsigned survival, int wrap)
{
    unsigned x,y,n,i;
    int dx,dy;
    for (y=0;y<h;++y) for (x=0;x<w;++x) {
        n=0;
        for (dy=-1;dy<=1;++dy) for (dx=-1;dx<=1;++dx) {
            if (dx || dy) n+=tg_ref_cell(a,(int)x+dx,(int)y+dy,w,h,wrap);
        }
        i=y*w+x;
        b[i]=(unsigned char)(((a[i]?survival:birth)>>n)&1U);
    }
}
static void tg_port_reference(const tg_port_adapter *p, unsigned w,
                              unsigned h, unsigned birth, unsigned survival,
                              int wrap, unsigned pattern, unsigned steps)
{
    unsigned char *a,*b,*tmp;
    unsigned x,y,k,i,v;
    unsigned long pop;
    assert(w>=8 && h>=8);
    a=(unsigned char *)calloc((size_t)w*h,1);
    b=(unsigned char *)calloc((size_t)w*h,1);
    assert(a && b);
    if(pattern==0) { /* glider centred across both torus seams */
        a[(h-2)*w+(w-1)]=1;
        a[(h-1)*w]=1;
        a[w-2]=a[w-1]=a[0]=1;
    } else if(pattern==1) { /* still life and blinker, separated */
        a[w+1]=a[w+2]=a[2*w+1]=a[2*w+2]=1;
        a[(h-2)*w+w-5]=a[(h-2)*w+w-4]=a[(h-2)*w+w-3]=1;
    } else if(pattern==2) { /* six neighbours around the centre, HighLife */
        a[2*w+2]=a[2*w+3]=a[2*w+4]=a[3*w+2]=a[3*w+4]=a[4*w+3]=1;
    } else if(pattern==3) { /* deterministic non-PRNG stencil */
        for(y=0;y<h;++y) for(x=0;x<w;++x)
            if ((x*13U+y*17U+x*y*3U)%19U<5U) a[y*w+x]=1;
    } /* pattern 4 is an empty board for B0 */
    p->reset(w,h,birth,survival,wrap);
    for(y=0;y<h;++y) for(x=0;x<w;++x) if(a[y*w+x]) p->set(x,y,1);
    for(k=0;k<=steps;++k) {
        pop=0;
        for(y=0;y<h;++y) for(x=0;x<w;++x) {
            i=y*w+x; v=p->get(x,y);
            assert(v==a[i]); pop+=a[i];
        }
        assert(p->population()==pop && p->generation()==k);
        if(k==steps) break;
        tg_ref_next(a,b,w,h,birth,survival,wrap);
        p->step(); tmp=a; a=b; b=tmp;
    }
    free(a); free(b);
}
static void tg_port_binary_suite(const tg_port_adapter *p, unsigned w,unsigned h,
                                int highlife,int seeds,int custom)
{
    unsigned mode,k;
    for(mode=0;mode<2;++mode) {
        for(k=0;k<4;++k) tg_port_reference(p,w,h,8,12,(int)mode,k,8);
        if(highlife) tg_port_reference(p,w,h,72,12,(int)mode,2,8);
        if(seeds) tg_port_reference(p,w,h,4,0,(int)mode,3,8);
        if(custom) tg_port_reference(p,w,h,1,0,(int)mode,4,4);
    }
    puts("PASS shared TesseraGrid binary conformance (exact cells, generation and population)");
}
#endif
