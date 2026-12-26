// SPDX-License-Identifier: MIT
#include "../apps/tesseragrid/tessera_app.hpp"
#include <cassert>
#include <cstdio>
using namespace tessera;
struct Mock : Platform {
    unsigned n=0; uint32_t now=0; bool found=false,reset=false,ended=false;
    void begin() override {}
    void draw(const Frame& f) override {
        if(f.repeat_period) {
            assert(f.repeat_enabled && !f.running && f.generation==4);
            assert(f.repeat_period==4 && f.repeat_dx==1 && f.repeat_dy==1);
            found=true;
        }
        if(found && f.generation==0 && !f.repeat_period) reset=true;
    }
    int key() override {
        ++n;
        if(n==1) return 'p';
        if(n==2) return 't';
        if(n==3) return ' ';
        if(found && !reset) return 'c';
        if(reset || n>20) return 'q';
        return -1;
    }
    uint32_t millis() override {return now;}
    void sleep(unsigned) override {now+=200;}
    void end() override {ended=true;}
};
int main() {
    Mock p; run(p); assert(p.found && p.reset && p.ended);
    puts("PASS Vega app loop: opt-in stop, period and shift, clear and return");
}
