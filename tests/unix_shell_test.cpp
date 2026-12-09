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
    assert(run("ls").find("INPUT.TXT")!=std::string::npos);
    assert(run("head -n 1 INPUT.TXT")=="alpha beta\r\n");
    assert(run("tail -n 2 INPUT.TXT")=="gamma\r\nomega\r\n");
    assert(run("grep gamma INPUT.TXT")=="gamma\r\n");
    assert(run("uniq INPUT.TXT")=="alpha beta\r\ngamma\r\nomega\r\n");
    assert(run("wc INPUT.TXT").find("3 6 33 ")==0);
    run("mkdir SUB");assert(fs::is_directory(root/"DATA"/"SUB"));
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
    assert(!sh.run("TESSERA",true,capture,&output));
    fs::remove_all(root);puts("Unix shell checks passed");
}
