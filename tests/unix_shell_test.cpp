// SPDX-License-Identifier: GPL-3.0-only
#include "unix_shell.hpp"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>
namespace fs=std::filesystem;
static void capture(void* ctx,const char* s){*static_cast<std::string*>(ctx)+=s;}
int main(){
    char tmp[]="/tmp/vega-shell-XXXXXX";assert(mkdtemp(tmp));
    fs::path root(tmp);fs::create_directory(root/"DATA");fs::create_directory(root/"SYSTEM");
    std::ofstream(root/"DATA"/"INPUT.TXT")<<"alpha beta\nalpha beta\ngamma\nomega";
    std::ofstream(root/"SYSTEM"/"BOOT.TXT")<<"protected\n";
    vega::UnixShell sh(tmp);std::string output;
    auto run=[&](const char* cmd){output.clear();assert(sh.run(cmd,true,capture,&output));return output;};
    assert(run("pwd")=="/DATA\r\n");
    assert(run("echo 'Mixed Case'")=="Mixed Case\r\n");
    run("set NAME 'Hello Vega'");
    assert(run("get NAME")=="Hello Vega\r\n");
    assert(run("echo $NAME")=="Hello Vega\r\n");
    assert(run("echo \"$NAME\"")=="Hello Vega\r\n");
    assert(run("echo '$NAME'")=="$NAME\r\n");
    assert(run("echo \\$NAME")=="$NAME\r\n");
    assert(run("echo $PWD")=="/DATA\r\n");
    run("set PWD broken");assert(sh.status()!=0);
    run("set CODE 'x | rm -f A.TXT'");
    assert(run("echo $CODE")=="x | rm -f A.TXT\r\n");
    run("unset NAME");assert(run("echo $NAME")=="\r\n");
    run("get NAME");assert(sh.status()!=0);
    assert(run("env").find("CODE=x | rm -f A.TXT")!=std::string::npos);
    run("echo Hello > OUT.TXT");assert(sh.status()==0);
    assert(run("cat OUT.TXT")=="Hello\r\n");
    run("echo changed > OUT.TXT");assert(sh.status()!=0);
    assert(run("cat OUT.TXT")=="Hello\r\n");
    run("echo no > /SYSTEM/BAD.TXT");assert(sh.status()!=0&&!fs::exists(root/"SYSTEM"/"BAD.TXT"));
    run("grep absent INPUT.TXT > FAIL.TXT");assert(sh.status()!=0&&!fs::exists(root/"DATA"/"FAIL.TXT"));
    run("echo x >> NEW.TXT");assert(sh.status()!=0&&!fs::exists(root/"DATA"/"NEW.TXT"));
    assert(run("echo 'x > y'")=="x > y\r\n");
    run("rm -f OUT.TXT > BAD.TXT");assert(sh.status()!=0&&fs::exists(root/"DATA"/"OUT.TXT"));
    run("sort INPUT.TXT > SORTED.TXT");assert(sh.status()==0);
    assert(run("cat SORTED.TXT")=="alpha beta\r\nalpha beta\r\ngamma\r\nomega\r\n");
    assert(run("cat INPUT.TXT | sort | uniq")=="alpha beta\r\ngamma\r\nomega\r\n");
    assert(run("cat INPUT.TXT | grep alpha | wc")=="2 4 22\r\n");
    assert(run("cat INPUT.TXT | tail -n 1")=="omega\r\n");
    assert(run("cat INPUT.TXT | head -n 1")=="alpha beta\r\n");
    assert(run("echo 'a | b' | grep '|'")=="a | b\r\n");
    run("cat INPUT.TXT | grep omega > PIPE.TXT");assert(sh.status()==0);
    assert(run("cat PIPE.TXT")=="omega\r\n");
    run("cat INPUT.TXT | rm -f PIPE.TXT");assert(sh.status()!=0&&fs::exists(root/"DATA"/"PIPE.TXT"));
    run("cat INPUT.TXT | grep absent > NO.TXT");assert(sh.status()!=0&&!fs::exists(root/"DATA"/"NO.TXT"));
    run("echo x || echo y");assert(sh.status()!=0);
    assert(run("nl INPUT.TXT")=="    1  alpha beta\r\n    2  alpha beta\r\n    3  gamma\r\n    4  omega\r\n");
    assert(run("rev INPUT.TXT")=="ateb ahpla\r\nateb ahpla\r\nammag\r\nagemo\r\n");
    run("nl INPUT.TXT > LINES.TXT");assert(sh.status()==0);
    assert(run("ls").find("INPUT.TXT")!=std::string::npos);
    assert(run("head -n 1 INPUT.TXT")=="alpha beta\r\n");
    assert(run("tail -n 2 INPUT.TXT")=="gamma\r\nomega\r\n");
    assert(run("grep gamma INPUT.TXT")=="gamma\r\n");
    assert(run("uniq INPUT.TXT")=="alpha beta\r\ngamma\r\nomega\r\n");
    assert(run("wc INPUT.TXT").find("3 6 33 ")==0);
    std::ofstream(root/"DATA"/"SORT.TXT")<<"zeta\r\nalpha\nbeta";
    assert(run("sort SORT.TXT")=="alpha\r\nbeta\r\nzeta\r\n");
    std::ofstream(root/"DATA"/"CRC.TXT")<<"123456789";
    assert(run("checksum CRC.TXT")=="cbf43926  /DATA/CRC.TXT\r\n");
    assert(run("cmp CRC.TXT CRC.TXT").empty()&&sh.status()==0);
    assert(run("cmp CRC.TXT SORT.TXT").find("byte 1")!=std::string::npos&&sh.status()!=0);
    std::ofstream(root/"DATA"/"BIG.TXT")<<std::string(8193,'x');
    assert(run("sort BIG.TXT").find("limit")!=std::string::npos&&sh.status()!=0);
    std::ofstream(root/"DATA"/"FIELDS.TXT")<<"a,b,c\nplain\r\nx,,z\nx,y";
    assert(run("cut -d , -f 2 FIELDS.TXT")=="b\r\nplain\r\n\r\ny\r\n");
    assert(run("cut -d , -f 3 FIELDS.TXT")=="c\r\nplain\r\nz\r\n\r\n");
    assert(run("tr abc ABC FIELDS.TXT")=="A,B,C\r\nplAin\r\nx,,z\r\nx,y\r\n");
    run("tr aa BC FIELDS.TXT");assert(sh.status()!=0);
    run("cut -d , -f 0 FIELDS.TXT");assert(sh.status()!=0);
    std::ofstream(root/"DATA"/"BIN.TXT",std::ios::binary).write("a\0b",3);
    run("tr a b BIN.TXT");assert(sh.status()!=0);


    run("mkdir SUB");assert(fs::is_directory(root/"DATA"/"SUB"));
    std::ofstream(root/"DATA"/"SUB"/"MATCH.TXT")<<"hello";
    assert(run("find . -name '*.txt'").find("/DATA/SUB/MATCH.TXT")!=std::string::npos);
    assert(run("find . -name 'M?TCH.TXT'")=="/DATA/SUB/MATCH.TXT\r\n");
    assert(run("tree .").find("    MATCH.TXT")!=std::string::npos);
    assert(run("find . -name '*.NO'").empty()&&sh.status()==0);
    fs::remove(root/"DATA"/"SUB"/"MATCH.TXT");

    run("cd SUB");assert(run("pwd")=="/DATA/SUB\r\n");
    run("cp ../INPUT.TXT COPY.TXT");assert(fs::file_size(root/"DATA"/"SUB"/"COPY.TXT")==33);
    run("cp ../INPUT.TXT COPY.TXT");assert(output.find("exists")!=std::string::npos);
    run("mv COPY.TXT RENAMED.TXT");assert(fs::exists(root/"DATA"/"SUB"/"RENAMED.TXT"));
    run("rm RENAMED.TXT");assert(fs::exists(root/"DATA"/"SUB"/"RENAMED.TXT"));
    run("rm -f RENAMED.TXT");assert(!fs::exists(root/"DATA"/"SUB"/"RENAMED.TXT"));
    run("touch ../../SYSTEM/BAD.TXT");assert(!fs::exists(root/"SYSTEM"/"BAD.TXT"));
    run("cd /../../..");assert(run("pwd")=="/\r\n");
    run("rm -f /SYSTEM/BOOT.TXT");assert(fs::exists(root/"SYSTEM"/"BOOT.TXT"));
    run("cd /DATA");run("rmdir SUB");assert(!fs::exists(root/"DATA"/"SUB"));
    assert(run("status")=="0\r\n");
    run("write NOTE.TXT 'Hello Vega'");assert(sh.status()==0);
    run("append NOTE.TXT second line");assert(sh.status()==0);
    assert(run("cat NOTE.TXT")=="Hello Vega\r\nsecond line\r\n");
    run("write NOTE.TXT overwrite");assert(sh.status()!=0);
    assert(run("status")=="1\r\n");
    assert(run("cat NOTE.TXT")=="Hello Vega\r\nsecond line\r\n");
    run("append MISSING.TXT no");assert(sh.status()!=0&&!fs::exists(root/"DATA"/"MISSING.TXT"));
    run("write /SYSTEM/BAD.TXT no");assert(sh.status()!=0&&!fs::exists(root/"SYSTEM"/"BAD.TXT"));
    run("grep absent NOTE.TXT");assert(sh.status()!=0);
    std::ofstream(root/"DATA"/"DEMO.VSH")<<"# example\r\n\t echo start\r\nwrite A.TXT one\nappend A.TXT two\ncp A.TXT B.TXT\ncat B.TXT";
    assert(run("source DEMO.VSH")=="start\r\none\r\ntwo\r\n");assert(sh.status()==0);
    std::ofstream(root/"DATA"/"STOP.VSH")<<"echo before\nnot-a-command\nwrite BAD.TXT bad\n";
    assert(run("source STOP.VSH").find("stopped at line 2")!=std::string::npos);
    assert(sh.status()!=0&&!fs::exists(root/"DATA"/"BAD.TXT"));
    std::ofstream(root/"DATA"/"NEST.VSH")<<"source DEMO.VSH\n";
    assert(run("source NEST.VSH").find("nested scripts disabled")!=std::string::npos);
    assert(sh.status()!=0);
    std::ofstream(root/"DATA"/"LONG.VSH")<<std::string(4097,'x');
    assert(run("source LONG.VSH").find("4 KiB limit")!=std::string::npos);
    std::ofstream(root/"DATA"/"CR.VSH")<<"echo before\rwrite BAD.TXT bad";
    assert(run("source CR.VSH").find("invalid text")!=std::string::npos);
    std::ofstream(root/"DATA"/"LINES.VSH")<<std::string(33,'\n');
    assert(run("source LINES.VSH").find("32 line limit")!=std::string::npos);
    std::ofstream(root/"DATA"/"WIDE.VSH")<<"echo "<<std::string(190,'x');
    assert(run("source WIDE.VSH").find("line too long")!=std::string::npos);
    output.clear();assert(sh.run("source DEMO.VSH",false,capture,&output));assert(sh.status()!=0);
    assert(run("echo recovered")=="recovered\r\n");assert(sh.status()==0);
    assert(!sh.run("TESSERA",true,capture,&output));
    fs::remove_all(root);puts("Unix shell checks passed");
}
