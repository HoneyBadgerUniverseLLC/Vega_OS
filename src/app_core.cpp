// SPDX-License-Identifier: GPL-3.0-only
#include "app_core.hpp"
#include <cstdlib>
#include <cerrno>
#include <cstring>
namespace vega {
static const char* skip(const char* p){while(*p==' ')++p;return p;}
static bool number(const char*& p,int64_t& n){
    p=skip(p);char* end=nullptr;errno=0;
    long long v=std::strtoll(p,&end,10);
    if(end==p||errno||v < -1000000000LL||v > 1000000000LL)return false;
    n=v;p=skip(end);return true;
}
bool calculate(const char* p,int64_t& result){
    if(!p)return false;
    int64_t a=0,b=0;if(!number(p,a))return false;
    if(!*p){result=a;return true;}
    char op=*p++;if(!number(p,b)||*p)return false;
    switch(op){
        case '+':result=a+b;return true;
        case '-':result=a-b;return true;
        case '*':result=a*b;return true;
        case '/':if(!b)return false;result=a/b;return true;
        case '%':if(!b)return false;result=a%b;return true;
        default:return false;
    }
}
bool parse_month(const char* p,int& year,int& month){
    if(!p)return false;
    int64_t y=0,m=0;if(!number(p,y)||!number(p,m)||*p||y<1||y>9999||m<1||m>12)return false;
    year=int(y);month=int(m);return true;
}
int month_days(int y,int m){
    static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(y<1||y>9999||m<1||m>12)return 0;
    return days[m-1]+(m==2&&y%4==0&&(y%100!=0||y%400==0));
}
int first_weekday(int y,int m){
    if(!month_days(y,m))return -1;
    int prior=y-1;int days=365*prior+prior/4-prior/100+prior/400;
    for(int i=1;i<m;++i)days+=month_days(y,i);
    return (days+1)%7;
}
bool safe_filename(const char* p){
    if(!p||!*p)return false;
    unsigned base=0,ext=0;bool dot=false;
    for(;*p;++p){
        if(*p=='.'){if(dot||!base)return false;dot=true;continue;}
        if(!((*p>='A'&&*p<='Z')||(*p>='a'&&*p<='z')||(*p>='0'&&*p<='9')||*p=='_'||*p=='-'))return false;
        if(dot){if(++ext>3)return false;}else if(++base>8)return false;
    }
    return base&&(!dot||ext);
}
}
