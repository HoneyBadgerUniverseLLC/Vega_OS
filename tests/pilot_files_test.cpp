// SPDX-License-Identifier: GPL-3.0-only
#include "pilot_files.hpp"
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>
namespace fs=std::filesystem;
using R=vega::PilotFileResult;
static std::string output;
static void out(const char* s){output+=s;}
int main(){
    char dir[]="/tmp/vega-pilot-XXXXXX";assert(mkdtemp(dir));
    hb_pilot::Session p;
    assert(vega::pilot_save(p,dir,"HELLO.PIL")==R::busy);
    p.submit("PILOT",out);p.submit("T:Original case",out);p.submit("E:",out);
    assert(vega::pilot_save(p,dir,"HELLO.PIL")==R::ok);
    p.submit("/NEW",out);p.submit("T:Changed",out);
    assert(vega::pilot_save(p,dir,"HELLO.PIL")==R::exists);
    assert(vega::pilot_load(p,dir,"HELLO.PIL")==R::ok);
    assert(p.source_count()==2&&std::string(p.source_line(0))=="T:Original case");
    p.submit("/RUN",out);assert(output.find("Original case\r\n[END]")!=std::string::npos);
    for(const char* bad:{"../A.PIL","TOOLONG99.PIL","A.TXT","VGT12.PIL","A.PIL/",""}){
        assert(vega::pilot_load(p,dir,bad)==R::invalid_name);
        assert(vega::pilot_save(p,dir,bad)==R::invalid_name);
    }
    assert(vega::pilot_load(p,dir,"MISSING.PIL")==R::unavailable);
    auto put=[&](const std::string& data){std::ofstream f(fs::path(dir)/"BAD.PIL",std::ios::binary);f.write(data.data(),data.size());};
    std::string too_many;for(int i=0;i<25;++i)too_many+="E:\n";
    for(const auto& bad:{std::string(64,'X'),too_many,std::string("T:bad\0data",10),std::string("T:A\rT:B"),std::string(1600,'\n')}){
        put(bad);assert(vega::pilot_load(p,dir,"BAD.PIL")==R::invalid_source);
        assert(p.source_count()==2&&std::string(p.source_line(0))=="T:Original case");
    }
    put("T:CRLF\r\n\r\nE:");assert(vega::pilot_load(p,dir,"BAD.PIL")==R::ok);
    assert(p.source_count()==2&&std::string(p.source_line(0))=="T:CRLF");
    std::string max;for(int i=0;i<24;++i)max+="T:"+std::string(61,'x')+"\r\n";
    put(max);assert(vega::pilot_load(p,dir,"BAD.PIL")==R::ok);assert(p.source_count()==24);
    assert(vega::pilot_save(p,dir,"MAX.PIL")==R::ok);
    p.submit("/NEW",out);p.submit("A:",out);p.submit("/RUN",out);
    assert(p.waiting());assert(vega::pilot_load(p,dir,"HELLO.PIL")==R::busy);
    assert(vega::pilot_save(p,dir,"WAIT.PIL")==R::busy);
    p.submit("/ABORT",out);
    put("");assert(vega::pilot_load(p,dir,"BAD.PIL")==R::ok);assert(p.source_count()==0);
    assert(vega::pilot_save(p,dir,"EMPTY.PIL")==R::ok);
    fs::remove_all(dir);
}
