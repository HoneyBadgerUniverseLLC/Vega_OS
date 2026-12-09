// SPDX-License-Identifier: GPL-3.0-only
#pragma once
namespace vega {
using ShellOut=void(*)(void*,const char*);
using ShellYield=void(*)(void*);
class UnixShell {
    const char* root_;
    char cwd_[96]="/DATA";
public:
    explicit UnixShell(const char* root):root_(root){}
    const char* cwd() const {return cwd_;}
    bool run(const char*,bool,ShellOut,void*,ShellYield=nullptr);
};
}
