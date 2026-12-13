#include "pilot_session.hpp"
#include <cassert>
#include <string>
static std::string logtext;
static void out(const char* s){logtext+=s;}
int main(){
    hb_pilot::Session p,q;
    assert(!p.submit("PING",out));assert(p.submit("PILOT",out));
    for(auto s:{"T:NAME?","A:$A","A:#A","T:$A/#A","Q:99","T:#Z","E:"})p.submit(s,out);
    p.submit("/RUN",out);assert(p.waiting());p.submit("Freddie",out);assert(p.waiting());
    p.submit("24",out);assert(!p.waiting());assert(logtext.find("Freddie/24\r\n64\r\n[END]")!=std::string::npos);
    p.submit("/RUN",out);assert(p.waiting());p.submit("/ABORT",out);assert(!p.waiting());
    p.submit("/RUN",out);p.submit("/QUIT",out);assert(!p.active());
    assert(!q.active());p.submit("PILOT",out);p.submit("%A:J:A",out);p.submit("/RUN",out);
    assert(logtext.find("[STEP LIMIT]")!=std::string::npos);
}
