// SPDX-License-Identifier: GPL-3.0-only
#include "app_core.hpp"
#include <cassert>
#include <cstdio>
using namespace vega;
int main(){
    int64_t r=0;assert(calculate("12*34",r)&&r==408);
    assert(calculate("-10 + -2",r)&&r==-12);
    assert(calculate("1000000000*1000000000",r)&&r==1000000000000000000LL);
    assert(!calculate("1/0",r));assert(!calculate("1%0",r));assert(!calculate("1+2*3",r));assert(!calculate("999999999999999999999+2",r));
    assert(month_days(2000,2)==29&&month_days(1900,2)==28&&month_days(2026,2)==28);
    assert(first_weekday(2026,12)==2&&first_weekday(2000,1)==6&&first_weekday(0,1)==-1);
    int y=0,m=0;assert(parse_month("2026 12",y,m)&&y==2026&&m==12);assert(!parse_month("2026 13",y,m));assert(!parse_month("2026 12 x",y,m));
    assert(safe_filename("NOTE.TXT")&&safe_filename("A")&&safe_filename("A_B-2.TXT"));
    assert(!safe_filename("../X")&&!safe_filename("A/B")&&!safe_filename("A\\B")&&!safe_filename("A..B")&&!safe_filename("123456789.TXT")&&!safe_filename("A.LONG")&&!safe_filename("A.")&&!safe_filename(".TXT")&&!safe_filename(""));
    puts("Application core checks passed");
}
