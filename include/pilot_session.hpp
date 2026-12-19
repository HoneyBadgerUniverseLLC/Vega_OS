/* SPDX-License-Identifier: GPL-3.0-only
 * HB PILOT portable core adapted from Mellivora_OS 268ac61 / HB_PILOT 68caef1.
 * Copyright (c) 2026 James Temple. Nonblocking line-session adapter.
 */
#pragma once
#include <stdint.h>
#include <string.h>
#include <stddef.h>

namespace hb_pilot {
class Session {
    static constexpr unsigned LINES=24, WIDTH=64, DEPTH=16;
typedef struct {
    void (*out)(const char *);
} Console;
char program[LINES][WIDTH]{}, answer[WIDTH]{}, input[WIDTH]{};
unsigned count=0, pc=0, depth=0, matched=0, vars[26]{}, returns[DEPTH]{}, seed=165, budget=0;
bool active_=false, waiting_=false;
const char* reply=nullptr;
char strings[26][15]{};
static void copy(char *d,const char *s) { while ((*d++=*s++)) {} }
static int equal(const char *a,const char *b) {
    while (*a && *a==*b) { ++a; ++b; }
    return *a==*b;
}
static int idx(char c) { return c>='A' && c<='Z' ? c-'A' : -1; }
static int digit(char c) { return c>='0' && c<='9' ? c-'0' : -1; }
static void number(Console *c,unsigned n) {
    char s[3]; unsigned tens=0;
    while(n>=10) { n-=10; ++tens; }
    s[0]=(char)('0'+tens); s[1]=(char)('0'+n); s[2]=0; c->out(s);
}
int operand(const char **p) {
    int i=idx(**p);
    if(i>=0) { ++*p; return (int)vars[i]; }
    i=digit(**p);
    if(i<0) return -1;
    ++*p;
    int j=digit(**p);
    if(j>=0) { ++*p; i=i*10+j; }
    return i;
}
int label(char name) {
    for(unsigned i=0;i<count;++i)
        if(program[i][0]=='%' && program[i][1]==name && program[i][2]==':') return (int)i;
    return -1;
}
int match(const char *p) {
    while(*p) {
        unsigned i=0;
        while(p[i] && p[i]!=',' && p[i]==answer[i]) ++i;
        if(i && (!p[i] || p[i]==',')) return 1;
        while(*p && *p!=',') ++p;
        if(*p) ++p;
    }
    return 0;
}
void execute(Console *c) {
    while(budget<4096) {
        ++budget;
        if(pc>=count) goto end;
        const char *p=program[pc++];
        if(*p=='%') { if(idx(p[1])<0 || p[2]!=':') goto bad; p+=3; if(!*p) continue; }
        char op=*p++;
        if(*p++!=':') goto bad;
        while(op=='Y' || op=='N') {
            if(matched!=(unsigned)(op=='Y')) { op=0; break; }
            if(!*p) goto bad;
            op=*p++; if(*p++!=':') goto bad;
        }
        if(!op) continue;
        int i,a,b,target; char oper;
        switch(op) {
        case 'T':
            while(*p) {
                if(*p=='#') { ++p; i=idx(*p); if(i<0) goto bad; ++p; number(c,vars[i]); }
                else if(*p=='$') { ++p; i=idx(*p); if(i<0) goto bad; ++p; c->out(strings[i]); }
                else { char s[2]={*p++,0}; c->out(s); }
            }
            c->out("\r\n"); break;
        case 'A':
            i=-1;
            if(*p) { if((*p!='#' && *p!='$') || (i=idx(p[1]))<0 || p[2]) goto bad; }
            if(!reply) { --pc; --budget; waiting_=true; c->out("? "); return; }
            copy(input,reply); reply=nullptr; waiting_=false;
            if(*p=='$') {
                unsigned j=0; while(j<14 && input[j]) { strings[i][j]=input[j]; ++j; }
                strings[i][j]=0; break;
            }
            if(i>=0) {
                a=digit(input[0]); if(a<0) goto bad;
                if(input[1]) { b=digit(input[1]); if(b<0 || input[2]) goto bad; a=a*10+b; }
                vars[i]=(unsigned)a;
            } else {
                unsigned j=0; while(j<48 && input[j]) { answer[j]=input[j]; ++j; }
                answer[j]=0;
            }
            break;
        case 'M': matched=(unsigned)match(p); break;
        case 'B': case 'Z':
            i=idx(*p); if(i<0 || p[1]) goto bad;
            vars[i]=op=='Z'?0:(vars[i]==99?0:vars[i]+1); break;
        case 'J': case 'U':
            if(idx(*p)<0 || p[1] || (target=label(*p))<0) goto bad;
            if(op=='U') { if(depth==DEPTH) goto bad; returns[depth++]=pc; }
            pc=(unsigned)target; break;
        case 'R':
            if(*p || !depth) goto bad;
            pc=returns[--depth]; break;
        case 'C':
            i=idx(*p); if(i<0 || p[1]!='=') goto bad; p+=2;
            a=operand(&p); if(a<0) goto bad;
            if(*p) {
                oper=*p++; b=operand(&p); if(b<0 || *p) goto bad;
                if(oper=='+') a+=b;
                else if(oper=='-') a+=100-b;
                else if(oper=='*') a*=b;
                else if(oper=='/') {
                    if(!b) { c->out("DIVISION BY ZERO\r\n"); goto done; }
                    int q=0; while(a>=b) { a-=b; ++q; } a=q;
                } else goto bad;
            }
            while(a>=100) a-=100;
            vars[i]=(unsigned)a; break;
        case 'X':
            a=operand(&p); if(a<0 || !*p) goto bad;
            oper=*p++; b=operand(&p); if(b<0 || *p) goto bad;
            if(oper=='=') matched=a==b;
            else if(oper=='<') matched=a<b;
            else if(oper=='>') matched=a>b;
            else goto bad;
            break;
        case 'Q':
            a=digit(p[0]); if(a<0) goto bad;
            b=digit(p[1]); if(b<0 || p[2]) goto bad;
            a=a*10+b; if(!a) goto bad;
            do { seed=(seed>>1)^((seed&1)?0xb8:0); } while(seed>(unsigned)a);
            vars[25]=seed-1; break;
        case 'E': goto end;
        default: goto bad;
        }
    }
    c->out("[STEP LIMIT]\r\n"); goto done;
bad:
    c->out("[PILOT ERROR]\r\n"); goto done;
end:
    c->out("[END]\r\n");
done:
    waiting_=false; reply=nullptr; c->out("PILOT> ");
}
public:
    using Output=void(*)(const char*);
    bool active() const {return active_;}
    bool waiting() const {return waiting_;}
    static constexpr unsigned max_lines=LINES, line_width=WIDTH;
    unsigned source_count() const {return count;}
    const char* source_line(unsigned n) const {return n<count?program[n]:nullptr;}
    // Validate every line before touching the current program.
    bool replace_source(const char (&lines)[LINES][WIDTH],unsigned n){
        if(!active_||waiting_||n>LINES)return false;
        for(unsigned i=0;i<n;++i){
            unsigned j=0;
            for(;j<WIDTH&&lines[i][j];++j)
                if((unsigned char)lines[i][j]<32||(unsigned char)lines[i][j]>126)return false;
            if(j==0||j==WIDTH)return false;
        }
        for(unsigned i=0;i<n;++i)copy(program[i],lines[i]);
        count=n;return true;
    }
    void cancel(){active_=waiting_=false;reply=nullptr;count=0;}
    // Input is supplied by the owning console, not by a blocking device read.
    bool submit(const char* line,Output out) {
        if(!line||!out)return false;
        Console c={out};
        if(!active_) {
            if(!equal(line,"PILOT")&&!equal(line,"pilot"))return false;
            count=0;active_=true;
            out("HB PILOT 1.0 | /RUN /LIST /NEW /DROP /QUIT\r\nPILOT> ");
            return true;
        }
        if(equal(line,"/QUIT")) {cancel();out("PILOT closed.\r\n");return true;}
        if(equal(line,"/ABORT")) {waiting_=false;reply=nullptr;out("PILOT> ");return true;}
        if(strlen(line)>=WIDTH) {out("[LINE TOO LONG]\r\n");out(waiting_?"? ":"PILOT> ");return true;}
        if(waiting_) {reply=line;execute(&c);reply=nullptr;return true;}
        if(equal(line,"/RUN")) {
            pc=depth=matched=budget=0;seed=165;answer[0]=0;
            for(unsigned i=0;i<26;++i){vars[i]=0;strings[i][0]=0;}
            execute(&c);return true;
        }
        if(equal(line,"/NEW"))count=0;
        else if(equal(line,"/DROP")){if(count)--count;}
        else if(equal(line,"/LIST")){for(unsigned i=0;i<count;++i){out(program[i]);out("\r\n");}}
        else if(*line=='/')out("Commands: /RUN /LIST /NEW /DROP /ABORT /QUIT\r\n");
        else if(*line){if(count==LINES)out("Program full (24 lines).\r\n");else copy(program[count++],line);}
        out("PILOT> ");return true;
    }
};
}
