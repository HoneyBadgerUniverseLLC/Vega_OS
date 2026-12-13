// SPDX-License-Identifier: GPL-3.0-only
#include "reversi.hpp"
namespace vega {
namespace {bool inside(int x,int y){return x>=0&&x<8&&y>=0&&y<8;}}
Reversi::Reversi(){board_[3+3*8]=2;board_[4+4*8]=2;board_[4+3*8]=1;board_[3+4*8]=1;}
uint8_t Reversi::at(int x,int y)const{return inside(x,y)?board_[y*8+x]:0;}
unsigned Reversi::flips(int x,int y,uint8_t color,bool apply){
    if(!inside(x,y)||at(x,y)||color<1||color>2)return 0;
    unsigned total=0;uint8_t opponent=3-color;
    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
        if(!dx&&!dy)continue;
        int cx=x+dx,cy=y+dy;unsigned n=0;
        while(inside(cx,cy)&&at(cx,cy)==opponent){++n;cx+=dx;cy+=dy;}
        if(n&&inside(cx,cy)&&at(cx,cy)==color){
            total+=n;
            if(apply)for(unsigned i=1;i<=n;++i)board_[(y+int(i)*dy)*8+x+int(i)*dx]=color;
        }
    }
    return total;
}
bool Reversi::legal(int x,int y,uint8_t color)const{Reversi copy=*this;return copy.flips(x,y,color,false)>0;}
bool Reversi::has_move(uint8_t color)const{
    for(int y=0;y<8;++y)for(int x=0;x<8;++x)if(legal(x,y,color))return true;
    return false;
}
bool Reversi::move(int x,int y){
    if(!flips(x,y,turn_,true))return false;
    board_[y*8+x]=turn_;turn_=3-turn_;return true;
}
bool Reversi::pass(){if(has_move(turn_)||finished())return false;turn_=3-turn_;return true;}
unsigned Reversi::count(uint8_t color)const{unsigned n=0;for(auto c:board_)if(c==color)++n;return n;}
bool Reversi::finished()const{return !has_move(1)&&!has_move(2);}
}
