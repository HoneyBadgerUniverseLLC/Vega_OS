// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string_view>
namespace vega {
enum class Op { invalid, ping, info, cls, pixel };
struct Request { Op op = Op::invalid; unsigned x=0, y=0, color=0; };
Request parse(std::string_view line);
class Framer {
    char data_[96]{};
    unsigned length_=0;
    bool overflow_=false;
public:
    // Returns true when a complete request (including invalid) is available.
    bool feed(char byte, Request& out);
};
}
