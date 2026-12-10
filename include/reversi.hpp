// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
namespace vega {
class Reversi {
    uint8_t board_[64]{};
    uint8_t turn_=1;
    unsigned flips(int x,int y,uint8_t color,bool apply);
public:
    Reversi();
    uint8_t at(int x,int y) const;
    uint8_t turn() const{return turn_;}
    bool legal(int x,int y,uint8_t color) const;
    bool has_move(uint8_t color) const;
    bool move(int x,int y);
    bool pass();
    unsigned count(uint8_t color) const;
    bool finished() const;
};
}
