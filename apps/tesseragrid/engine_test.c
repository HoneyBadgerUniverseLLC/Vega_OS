/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include "engine.h"
#include "life_reference.h"
static tg_grid port;
static void pres(unsigned w,unsigned h,unsigned b,unsigned s,int wrap){assert(w==TG_N&&h==TG_N);tg_clear(&port);port.birth=(uint16_t)b;port.survive=(uint16_t)s;port.wrap=(uint8_t)wrap;}
static void pset(unsigned x,unsigned y,unsigned v){tg_set(&port,x,y,v);}
static unsigned pget(unsigned x,unsigned y){return tg_get(&port,x,y);}
static void pstep(void){tg_step(&port);}
static unsigned long pgen(void){return port.generation;}
static unsigned long ppop(void){return port.population;}
static const tg_port_adapter adapter={pres,pset,pget,pstep,pgen,ppop};
int main(void){
    tg_grid g={0},h={0};tg_rule(&g,0);
    tg_set(&g,1,1,1);tg_set(&g,2,1,1);tg_set(&g,1,2,1);tg_set(&g,2,2,1);
    tg_step(&g);assert(g.population==4&&tg_get(&g,1,1)&&g.generation==1);
    tg_clear(&g);tg_set(&g,10,10,1);tg_set(&g,11,10,1);tg_set(&g,12,10,1);
    tg_step(&g);assert(g.population==3&&tg_get(&g,11,9)&&tg_get(&g,11,11));tg_step(&g);assert(tg_get(&g,10,10));
    tg_clear(&g);tg_set(&g,63,0,1);tg_set(&g,0,0,1);tg_set(&g,1,0,1);g.wrap=1;tg_step(&g);assert(tg_get(&g,0,63)&&tg_get(&g,0,1));
    tg_clear(&g);g.wrap=0;tg_set(&g,63,0,1);tg_set(&g,0,0,1);tg_set(&g,1,0,1);tg_step(&g);assert(g.population==0);
    tg_random(&g,123);tg_random(&h,123);assert(g.population==h.population);
    for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++)assert(tg_get(&g,x,y)==tg_get(&h,x,y));
    unsigned p=g.population;tg_set(&g,64,0,1);assert(g.population==p&&tg_get(&g,64,0)==0);
    tg_clear(&g);tg_rule(&g,2);tg_set(&g,10,10,1);tg_set(&g,11,10,1);tg_step(&g);assert(!tg_get(&g,10,10)&&tg_get(&g,10,9));
    tg_rule(&g,1);assert(g.birth==72&&g.survive==12);
    tg_rule(&g,0);tg_random(&g,1);for(unsigned i=0;i<200;i++){tg_step(&g);assert(g.population<=4096);}
    tg_port_binary_suite(&adapter,TG_N,TG_N,1,1,1);
    tg_tracker t={0};
    tg_clear(&g);g.wrap=1;tg_rule(&g,0);
    tg_set(&g,63,62,1);tg_set(&g,0,63,1);tg_set(&g,62,0,1);tg_set(&g,63,0,1);tg_set(&g,0,0,1);
    tg_track_reset(&t,&g);
    for(unsigned i=0;i<3;++i){tg_step(&g);assert(!tg_track_observe(&t,&g));}
    tg_step(&g);assert(tg_track_observe(&t,&g)==4 && t.dx==1 && t.dy==1);
    tg_clear(&g);g.wrap=0;tg_set(&g,10,10,1);tg_set(&g,11,10,1);tg_set(&g,12,10,1);
    tg_track_reset(&t,&g);tg_step(&g);assert(!tg_track_observe(&t,&g));tg_step(&g);
    assert(tg_track_observe(&t,&g)==2 && t.dx==0 && t.dy==0);
    tg_clear(&g);tg_track_reset(&t,&g);tg_step(&g);assert(tg_track_observe(&t,&g)==1);
    printf("Bounded cycle tracker checks passed; tracker bytes=%zu\n",sizeof t);
    printf("Engine checks passed; grid bytes=%zu, generation=%u\n",sizeof g,g.generation);return 0;
}
