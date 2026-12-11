// SPDX-License-Identifier: GPL-3.0-only
#include "vnc_lab.hpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <deque>
#include <initializer_list>
#include <string_view>

static std::deque<uint8_t> input;
static std::vector<uint8_t> output;
static int64_t now=0;
int64_t esp_timer_get_time(){return now;}
int tls_read(unsigned char* p,size_t n){if(!n||input.empty())return 0;*p=input.front();input.pop_front();return 1;}
int tls_write(const char* p,size_t n){static bool stall=false;stall=!stall;if(stall)return 0;size_t count=n>3?3:n;output.insert(output.end(),p,p+count);return int(count);}
static void feed(std::initializer_list<uint8_t> p){input.insert(input.end(),p);}
static void pump(size_t expected){for(int i=0;i<200&&output.size()<expected;++i)assert(vega::vnc_poll());assert(output.size()==expected);}
int main(){vega::Display d;vega::vnc_attach(d);assert(vega::vnc_start());pump(12);assert(!memcmp(output.data(),"RFB 003.008\n",12));output.clear();for(char c:std::string_view("RFB 003.008\n"))input.push_back(uint8_t(c));pump(2);assert(output[0]==1&&output[1]==1);output.clear();feed({1});pump(4);assert(output==std::vector<uint8_t>(4));output.clear();feed({1});pump(43);assert(output[1]==4&&output[3]==2);output.clear();feed({3,0,0,0,0,0,0,4,0,2});pump(24);assert(output[3]==1&&output[9]==4&&output[11]==2);for(unsigned i=16;i<20;++i)assert(output[i]==224);for(unsigned i=20;i<24;++i)assert(output[i]==232);assert(vega::vnc_poll());now=16000000;assert(!vega::vnc_poll());vega::vnc_stop();}
