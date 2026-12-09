// SPDX-License-Identifier: GPL-3.0-only
#include "protocol.hpp"
#include <cassert>
#include <iostream>
int main() {
    using namespace vega;
    assert(parse("PING").op==Op::ping);
    assert(parse("INFO\r").op==Op::info);
    assert(parse("CLS").op==Op::cls);
    auto p=parse("PIXEL 4095 0 63");
    assert(p.op==Op::pixel && p.x==4095 && p.y==0 && p.color==63);
    for(auto s: {"PIXEL 4096 0 0","PIXEL 0 0 64","PIXEL -1 0 0","PIXEL 0 0 0 junk","PIXEL 99999999999999 0 0","PIXEL 0  0 0","PING x",""})
        assert(parse(s).op==Op::invalid);
    Framer f; Request r;
    for(int i=0;i<97;i++) assert(!f.feed('X',r));
    assert(f.feed('\n',r)&&r.op==Op::invalid);
    for(char c:std::string("PING")) assert(!f.feed(c,r));
    assert(f.feed('\n',r)&&r.op==Op::ping);
    std::cout << "Protocol tests passed\n";
}
