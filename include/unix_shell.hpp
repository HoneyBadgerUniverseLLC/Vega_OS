// SPDX-License-Identifier: GPL-3.0-only
#pragma once
namespace vega {
using ShellOut=void(*)(void*,const char*);
using ShellYield=void(*)(void*);
class UnixShell {
    const char* root_;
    char cwd_[96]="/DATA";
    int status_=0;
    bool sourcing_=false;
public:
    explicit UnixShell(const char* root):root_(root){}
    const char* cwd() const {return cwd_;}
    int status() const {return status_;}
    bool run(const char*,bool,ShellOut,void*,ShellYield=nullptr);
};
}
