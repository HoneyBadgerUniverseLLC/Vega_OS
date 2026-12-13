// SPDX-License-Identifier: GPL-3.0-only
#include "life_stripe.hpp"
#include "../apps/tesseragrid/engine.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <initializer_list>
int main(){
    char out[17];
    assert(vega::life_stripe("001c0000",out)&&!strcmp(out,"0808"));
    assert(vega::life_stripe("00181800",out)&&!strcmp(out,"1818"));
    assert(vega::life_stripe("FFFFFFFF",out)&&!strcmp(out,"0000"));
    for(auto s:{"","00","0000","00000","00zz00","000000 ","0000000000000000000000"}){
        assert(!vega::life_stripe(s,out)&&!out[0]);
    }
    uint32_t seed=20261210;
    for(unsigned trial=0;trial<512;++trial){
        tg_grid g{};tg_rule(&g,0);
        unsigned n=3+trial%8;
        char input[21]{}, expected[17]{};
        for(unsigned y=0;y<n;++y){
            seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
            unsigned row=seed&255;
            snprintf(input+y*2,3,"%02x",row);
            for(unsigned x=0;x<8;++x)tg_set(&g,x,y,(row>>x)&1);
        }
        tg_step(&g);
        for(unsigned y=1;y+1<n;++y){
            unsigned row=0;
            for(unsigned x=0;x<8;++x)row|=tg_get(&g,x,y)<<x;
            snprintf(expected+(y-1)*2,3,"%02x",row);
        }
        assert(vega::life_stripe(input,out)&&!strcmp(expected,out));
    }
    puts("Life stripe: 512 engine comparisons and fixed/invalid vectors passed");
}
