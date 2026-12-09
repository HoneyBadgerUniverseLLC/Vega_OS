// SPDX-License-Identifier: GPL-3.0-only
#include "protocol.hpp"
namespace vega {
static bool number(std::string_view& s, unsigned limit, unsigned& value) {
    if(s.empty() || s.front()<'0' || s.front()>'9') return false;
    value=0;
    while(!s.empty() && s.front()>='0' && s.front()<='9') {
        unsigned d=unsigned(s.front()-'0');
        if(value > (limit-d)/10) return false;
        value=value*10+d;
        s.remove_prefix(1);
    }
    return true;
}
Request parse(std::string_view s) {
    if(s.size()>96) return {};
    if(!s.empty() && s.back()=='\r') s.remove_suffix(1);
    if(s=="PING") return {Op::ping};
    if(s=="INFO") return {Op::info};
    if(s=="CLS") return {Op::cls};
    if(s.substr(0,6)!="PIXEL ") return {};
    s.remove_prefix(6);
    Request r{Op::pixel};
    unsigned* fields[]={&r.x,&r.y,&r.color};
    const unsigned limits[]={4095,4095,63};
    for(unsigned i=0;i<3;i++) {
        if(!number(s,limits[i],*fields[i])) return {};
        if(i<2) {
            if(s.empty() || s.front()!=' ') return {};
            s.remove_prefix(1);
        }
    }
    return s.empty()?r:Request{};
}
bool Framer::feed(char c, Request& out) {
    if(c=='\n') {
        out=overflow_?Request{}:parse(std::string_view(data_,length_));
        length_=0; overflow_=false; return true;
    }
    if(length_==sizeof(data_)) overflow_=true;
    if(!overflow_) data_[length_++]=c;
    return false;
}
}
