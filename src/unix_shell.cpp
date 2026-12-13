// SPDX-License-Identifier: GPL-3.0-only
#include "unix_shell.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <cerrno>
#include <cstdlib>
#include <memory>
#include <new>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
namespace vega {
namespace {
constexpr size_t PATH=96, INPUT=192, LIMIT=65536;
void* scratch(size_t size){
#ifdef ESP_PLATFORM
    return heap_caps_malloc(size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
    return malloc(size);
#endif
}

const char* names[]={"ls","cd","pwd","cat","head","tail","wc","grep","echo","touch","mkdir","rmdir","cp","mv","rm","stat","du","date","uname","hostname","whoami","env","which","man","clear","basename","dirname","uniq","write","append","source","status","sort","cmp","checksum","cut","tr","find","tree","set","unset","get","nl","rev"};
bool eq(const char*a,const char*b){while(*a&&*b&&tolower((unsigned char)*a)==tolower((unsigned char)*b)){++a;++b;}return !*a&&!*b;}
bool known(const char*s){for(auto n:names)if(eq(s,n))return true;return false;}
bool variable_name(const char* s){
    if(!*s||strlen(s)>15||(!isalpha((unsigned char)*s)&&*s!='_'))return false;
    for(;*s;++s)if(!isalnum((unsigned char)*s)&&*s!='_')return false;
    return true;
}
bool norm(const char*cwd,const char*s,char*out){
    char b[INPUT];int n=*s=='/'?snprintf(b,sizeof b,"%s",s):snprintf(b,sizeof b,"%s/%s",cwd,s);
    if(n<0||size_t(n)>=sizeof b)return false;
    size_t len=1;out[0]='/';out[1]=0;char*save=nullptr;
    for(char*p=strtok_r(b,"/",&save);p;p=strtok_r(nullptr,"/",&save)){
        if(!strcmp(p,"."))continue;
        if(!strcmp(p,"..")){while(len>1&&out[len-1]!='/')--len;if(len>1)--len;out[len]=0;continue;}
        size_t m=strlen(p);
        for(size_t j=0;j<m;++j)if((unsigned char)p[j]<32||(unsigned char)p[j]>126||strchr("\\:*?\"<>|",p[j]))return false;
        if(p[m-1]==' '||p[m-1]=='.'||len+(len>1)+m>=PATH)return false;
        if(len>1)out[len++]='/';
        memcpy(out+len,p,m+1);len+=m;
    }return true;
}
bool writable(const char*p){return strlen(p)>6&&p[0]=='/'&&toupper((unsigned char)p[1])=='D'&&toupper((unsigned char)p[2])=='A'&&toupper((unsigned char)p[3])=='T'&&toupper((unsigned char)p[4])=='A'&&p[5]=='/';}
bool regular(const char*p,struct stat&st){return stat(p,&st)==0&&S_ISREG(st.st_mode);}
struct Out {ShellOut f;void*c;ShellYield y;
    void put(const char*s){f(c,s);}
    void safe(const char*s){char b[2]={};for(;*s;++s){unsigned char ch=*s;b[0]=char(ch>=32&&ch<=126?ch:'.');put(b);}}
    void line(const char*s){safe(s);put("\r\n");}
    void num(unsigned long long n){char b[32];snprintf(b,sizeof b,"%llu",n);put(b);}
    void tick(){if(y)y(c);}
};
// Literal ASCII glob: only * and ?, case-insensitive for FAT names.
bool matchname(const char* pattern,const char* name){
    const char* star=nullptr;const char* retry=nullptr;
    while(*name){
        if(*pattern=='*'){star=pattern++;retry=name;}
        else if(*pattern=='?'||tolower((unsigned char)*pattern)==tolower((unsigned char)*name)){++pattern;++name;}
        else if(star){pattern=star+1;name=++retry;}
        else return false;
    }
    while(*pattern=='*')++pattern;
    return !*pattern;
}
bool countarg(const char*s,unsigned&n){n=0;if(!*s)return false;for(;*s;++s){if(*s<'0'||*s>'9'||n>100)return false;n=n*10+unsigned(*s-'0');}return n>0&&n<=100;}
}
const char* UnixShell::variable(const char* name) const{
    if(!strcmp(name,"HOME"))return "/DATA";
    if(!strcmp(name,"SHELL"))return "vega";
    if(!strcmp(name,"PWD"))return cwd_;
    for(const auto& v:variables_)if(*v.name&&!strcmp(v.name,name))return v.value;
    return nullptr;
}
int UnixShell::split(const char*s,char*b,char**a){
    int n=0;size_t i=0;char q=0;bool active=false;
    for(;*s;++s){char c=*s;
        if(!q&&(c==' '||c=='\t')){if(active){b[i++]=0;active=false;}continue;}
        if(!active){if(n==12)return -1;a[n++]=b+i;active=true;}
        if(c=='\\'&&q!='\''){if(!s[1])return -1;c=*++s;}
        else if(c=='\''||c=='"'){if(!q){q=c;continue;}if(q==c){q=0;continue;}}
        else if(!q&&strchr("|<>;&",c))return -1;
        else if(c=='$'&&q!='\''&&(isalpha((unsigned char)s[1])||s[1]=='_')){
            char name[16];size_t len=0;
            while(isalnum((unsigned char)s[1])||s[1]=='_'){
                if(len==sizeof name-1)return -1;
                name[len++]=*++s;
            }
            name[len]=0;const char* val=variable(name);
            if(!val)continue;
            size_t m=strlen(val);if(i+m+2>=INPUT)return -1;
            memcpy(b+i,val,m);i+=m;continue;
        }
        if(i+2>=INPUT)return -1;
        b[i++]=c;
    }
    if(q)return -1;
    if(active)b[i]=0;
    return n;
}
bool UnixShell::run_pipeline(const char* line,bool mounted,ShellOut f,void* ctx,ShellYield yield){
    constexpr size_t MAX=8192, ROWS=128, STAGES=4;
    char command[INPUT];strcpy(command,line);
    char* stages[STAGES]={command};size_t count=1;char quote=0;
    auto fail=[&](const char* message){status_=1;f(ctx,message);f(ctx,"\r\n");return true;};
    for(char* at=command;*at;++at){
        if(*at=='\\'&&quote!='\''){if(at[1])++at;continue;}
        if(*at=='\''||*at=='"'){if(!quote)quote=*at;else if(quote==*at)quote=0;continue;}
        if(!quote&&*at=='|'){
            if(count==STAGES)return fail("pipeline: four stage limit");
            *at=0;stages[count++]=at+1;
        }
    }
    if(count==1)return run_command(line,mounted,f,ctx,yield);
    if(quote)return fail("pipeline: unclosed quote");
    char first[INPUT];char* args[12];int n=split(stages[0],first,args);
    const char* sources[]={"echo","pwd","ls","du","cat","head","tail","wc","grep","uniq","nl","rev","sort","cut","tr","find","tree","stat","checksum","date","uname","hostname","whoami","env","get","which","basename","dirname","man"};
    bool valid=false;if(n>0)for(auto c:sources)if(eq(args[0],c))valid=true;
    if(!valid)return fail("pipeline: read-only source required");
    enum Kind{Grep,Head,Tail,Sort,Uniq,Wc};
    struct Filter{Kind kind;unsigned lines;char pattern[INPUT];};
    std::unique_ptr<Filter,decltype(&free)> filters(static_cast<Filter*>(scratch(sizeof(Filter)*(STAGES-1))),free);
    if(!filters)return fail("pipeline: insufficient memory");
    for(size_t i=1;i<count;++i){
        char parsed[INPUT];n=split(stages[i],parsed,args);
        if(n<1)return fail("pipeline: empty or invalid stage");
        Filter& filter=filters.get()[i-1];filter.lines=10;
        if(eq(args[0],"grep")&&n==2){filter.kind=Grep;strcpy(filter.pattern,args[1]);}
        else if(eq(args[0],"sort")&&n==1)filter.kind=Sort;
        else if(eq(args[0],"uniq")&&n==1)filter.kind=Uniq;
        else if(eq(args[0],"wc")&&n==1)filter.kind=Wc;
        else if(eq(args[0],"head")||eq(args[0],"tail")){
            filter.kind=eq(args[0],"head")?Head:Tail;
            if(n!=1&&(n!=3||strcmp(args[1],"-n")||!countarg(args[2],filter.lines)))return fail("pipeline: invalid line count");
        }else return fail("pipeline: expected grep/head/tail/sort/uniq/wc filter");
    }
    std::unique_ptr<char,decltype(&free)> a(static_cast<char*>(scratch(MAX+1)),free),b(static_cast<char*>(scratch(MAX+1)),free);
    std::unique_ptr<char*,decltype(&free)> rows(static_cast<char**>(scratch(sizeof(char*)*ROWS)),free);
    if(!a||!b||!rows)return fail("pipeline: insufficient memory");
    struct Capture{char* data;size_t used;bool overflow;void* original;ShellYield yield;};
    Capture capture{a.get(),0,false,ctx,yield};
    auto append=[](void* p,const char* str){auto& c=*static_cast<Capture*>(p);size_t len=strlen(str);if(len>8192-c.used){c.overflow=true;return;}if(!c.overflow){memcpy(c.data+c.used,str,len);c.used+=len;}};
    auto tick=[](void* p){auto& c=*static_cast<Capture*>(p);if(c.yield)c.yield(c.original);};
    if(!run_command(stages[0],mounted,append,&capture,tick)||status_!=0||capture.overflow)return fail("pipeline: source failed or output limit");
    size_t used=0;
    for(size_t i=0;i<capture.used;++i){
        if(a.get()[i]=='\r'&&i+1<capture.used&&a.get()[i+1]=='\n')continue;
        a.get()[used++]=a.get()[i];
    }
    a.get()[used]=0;
    for(size_t stage=1;stage<count;++stage){
        Filter& filter=filters.get()[stage-1];size_t out=0;
        if(filter.kind==Wc){
            size_t lines=0,words=0;bool word=false;
            for(size_t i=0;i<used;++i){unsigned char c=a.get()[i];if(c=='\n')++lines;if(isspace(c))word=false;else if(!word){++words;word=true;}if(yield&&!(i%512))yield(ctx);}
            int written=snprintf(b.get(),MAX+1,"%u %u %u\n",unsigned(lines),unsigned(words),unsigned(used));
            if(written<0||size_t(written)>MAX)return fail("pipeline: output limit");
            out=size_t(written);
        }else{
            size_t total=0,start=0;
            for(size_t i=0;i<=used;++i){
                if(i<used&&a.get()[i]!='\n')continue;
                if(i==used&&i==start)break;
                if(total==ROWS||i-start>255)return fail("pipeline: 128 line / 255 byte limit");
                a.get()[i]=0;rows.get()[total++]=a.get()+start;start=i+1;
            }
            if(filter.kind==Sort)std::sort(rows.get(),rows.get()+total,[](const char* x,const char* y){return strcmp(x,y)<0;});
            bool matched=false;
            for(size_t i=0;i<total;++i){
                const char* row=rows.get()[i];
                if(filter.kind==Grep&&!strstr(row,filter.pattern))continue;
                if(filter.kind==Head&&i>=filter.lines)break;
                if(filter.kind==Tail&&i+filter.lines<total)continue;
                if(filter.kind==Uniq&&i&&!strcmp(row,rows.get()[i-1]))continue;
                matched=true;size_t len=strlen(row);
                if(out+len+1>MAX)return fail("pipeline: output limit");
                memcpy(b.get()+out,row,len);out+=len;b.get()[out++]='\n';
                if(yield)yield(ctx);
            }
            if(filter.kind==Grep&&!matched){status_=1;return true;}
        }
        b.get()[out]=0;a.swap(b);used=out;
    }
    size_t start=0;
    for(size_t i=0;i<used;++i){if(a.get()[i]=='\n'){a.get()[i]=0;f(ctx,a.get()+start);f(ctx,"\r\n");start=i+1;}if(yield&&!(i%512))yield(ctx);}
    if(start<used)f(ctx,a.get()+start);
    status_=0;return true;
}
bool UnixShell::run(const char* line,bool mounted,ShellOut f,void* ctx,ShellYield yield){
    while(*line==' '||*line=='\t')++line;
    char first[32]={};size_t k=0;
    while(line[k]&&line[k]!=' '&&line[k]!='\t'&&k<31){first[k]=line[k];++k;}
    if(!known(first))return false;
    const char* redirect=nullptr;char quote=0;
    auto fail=[&](const char* reason){status_=1;f(ctx,reason);f(ctx,"\r\n");return true;};
    if(strlen(line)>=INPUT)return fail("shell: command too long");
    for(const char* at=line;*at;++at){
        if(*at=='\\'&&quote!='\''){if(at[1])++at;continue;}
        if(*at=='\''||*at=='"'){if(!quote)quote=*at;else if(quote==*at)quote=0;continue;}
        if(!quote&&*at=='>'){if(redirect)return fail("redirection: one create-only > allowed");redirect=at;}
    }
    if(!redirect)return run_pipeline(line,mounted,f,ctx,yield);
    if(!mounted)return fail("SD unavailable");
    const char* read_only[]={"echo","pwd","ls","du","cat","head","tail","wc","grep","uniq","nl","rev","sort","cut","tr","find","tree","stat","checksum","date","uname","hostname","whoami","env","get","which","basename","dirname","man"};
    bool allowed=false;for(auto cmd:read_only)if(eq(first,cmd))allowed=true;
    if(!allowed)return fail("redirection: read-only utilities only");
    char target[INPUT];char* args[12];int n=split(redirect+1,target,args);
    char logical[PATH],actual[192];
    if(n!=1||!norm(cwd_,args[0],logical)||!writable(logical))return fail("redirection: requires /DATA destination");
    int z=snprintf(actual,sizeof actual,"%s%s",root_,logical);
    if(z<0||size_t(z)>=sizeof actual)return fail("redirection: path limit");
    struct stat st{};
    if(stat(actual,&st)==0||errno!=ENOENT)return fail("redirection: destination exists or unavailable");
    constexpr size_t MAX=8192;
    std::unique_ptr<char,decltype(&free)> storage(static_cast<char*>(scratch(MAX)),free);
    if(!storage)return fail("redirection: insufficient memory");
    struct Capture{char* buffer;size_t used;bool overflow;void* original;ShellYield yield;};
    Capture capture{storage.get(),0,false,ctx,yield};
    auto append=[](void* p,const char* str){auto& c=*static_cast<Capture*>(p);size_t len=strlen(str);if(len>8192-c.used){c.overflow=true;return;}if(!c.overflow){memcpy(c.buffer+c.used,str,len);c.used+=len;}};
    auto tick=[](void* p){auto& c=*static_cast<Capture*>(p);if(c.yield)c.yield(c.original);};
    char command[INPUT];size_t length=size_t(redirect-line);memcpy(command,line,length);command[length]=0;
    if(!run_pipeline(command,mounted,append,&capture,tick)||status_!=0||capture.overflow)
        return fail("redirection: command failed or output limit; no file created");
    int fd=open(actual,O_WRONLY|O_CREAT|O_EXCL,0666);
    if(fd<0)return fail("redirection: create failed");
    size_t count=0;
    for(size_t i=0;i<capture.used;++i){
        if(storage.get()[i]=='\r'&&i+1<capture.used&&storage.get()[i+1]=='\n')continue;
        storage.get()[count++]=storage.get()[i];
    }
    size_t done=0;
    while(done<count){ssize_t w=::write(fd,storage.get()+done,std::min(size_t(512),count-done));if(w<=0)break;done+=size_t(w);if(yield)yield(ctx);}
    bool ok=close(fd)==0&&done==count;
    if(!ok){unlink(actual);return fail("redirection: write failed");}
    return true;
}
bool UnixShell::run_command(const char*line,bool mounted,ShellOut f,void*ctx,ShellYield yield){
    Out o{f,ctx,yield};while(*line==' '||*line=='\t')++line;
    char first[32]={};size_t k=0;while(line[k]&&line[k]!=' '&&line[k]!='\t'&&k<31){first[k]=line[k];++k;}
    if(!known(first))return false;
    const int previous=status_;
    status_=0;
    auto msg=[&](const char*s){status_=1;o.line(s);return true;};
    auto info=[&](const char*s){o.line(s);return true;};
    if(strlen(line)>=INPUT)return msg("shell: command too long");
    char b[INPUT];char*a[12];int n=split(line,b,a);
    if(n<1)return msg("shell: invalid arguments or unsupported operator");
    auto is=[&](const char*s){return eq(a[0],s);};
    auto path=[&](const char*s,char*v,char*p){if(!norm(cwd_,s,v))return false;int z=snprintf(p,192,"%s%s",root_,v);return z>0&&z<192;};
    if(is("status")){if(n!=1)return msg("usage: status");o.num(previous);o.put("\r\n");status_=previous;return true;}
    if(is("pwd"))return info(cwd_);
    if(is("clear")){o.put("\x1b[2J\x1b[H");return true;}
    if(is("echo")){for(int i=1;i<n;++i){if(i>1)o.put(" ");o.safe(a[i]);}o.put("\r\n");return true;}
    if(is("uname"))return info(n>1?"Vega/OS 0.1.0-next ESP32 Xtensa LX6":"Vega/OS");
    if(is("hostname")||is("whoami"))return info("vega");
    if(is("env")){
        if(n!=1)return msg("usage: env");
        o.put("HOME=/DATA\r\nSHELL=vega\r\nPWD=");o.line(cwd_);
        for(const auto& v:variables_)if(*v.name){o.put(v.name);o.put("=");o.line(v.value);}
        return true;
    }
    if(is("get")){
        if(n!=2||!variable_name(a[1]))return msg("usage: get NAME");
        const char* value=variable(a[1]);return value?info(value):msg("get: not set");
    }
    if(is("set")||is("unset")){
        bool set=is("set");
        if(n!=(set?3:2)||!variable_name(a[1]))return msg("usage: set NAME value / unset NAME");
        if(!strcmp(a[1],"HOME")||!strcmp(a[1],"SHELL")||!strcmp(a[1],"PWD"))return msg("read-only variable");
        Variable* slot=nullptr;Variable* empty=nullptr;
        for(auto& v:variables_){if(!*v.name&&!empty)empty=&v;if(*v.name&&!strcmp(v.name,a[1]))slot=&v;}
        if(!set){if(slot)*slot=Variable{};return true;}
        if(strlen(a[2])>=sizeof variables_[0].value)return msg("set: value limit 63 bytes");
        if(!slot)slot=empty;
        if(!slot)return msg("set: variable table full");
        strcpy(slot->name,a[1]);strcpy(slot->value,a[2]);return true;
    }
    if(is("date")){time_t now=time(nullptr);if(now<1577836800)return msg("date: clock not set");struct tm t{};gmtime_r(&now,&t);char s[48];strftime(s,sizeof s,"%Y-%m-%d %H:%M:%S UTC",&t);return info(s);}
    if(is("which"))return n==2&&known(a[1])?info("Vega shell builtin"):msg("which: not found");
    if(is("man")){o.put("Native Vega utilities (not GNU):\r\n");for(auto s:names){o.put(s);o.put(" ");}o.put("\r\nPaths: /DATA writable; /SYSTEM and /BASIC read-only.\r\nls [-l] [path]; head/tail [-n N] file; grep text file\r\ncp/mv src dst (no overwrite); rm -f file (no recursion).\r\nwrite file text; append file text; source file; status\r\n");return true;}
    if(is("basename")||is("dirname")){if(n!=2)return msg("usage: basename/dirname path");char v[PATH];if(!norm(cwd_,a[1],v))return msg("invalid path");char*s=strrchr(v,'/');if(is("basename"))return info(s[1]?s+1:"/");if(s==v)s[1]=0;else *s=0;return info(v);}
    if(!mounted)return msg("SD unavailable");
    char v[PATH],p[192];struct stat st{};
    if(is("write")||is("append")){
        if(n<3||!path(a[1],v,p)||!writable(v))return msg("usage: write/append /DATA/file text");
        bool append=is("append");
        if(append&&!regular(p,st))return msg("append: existing regular file required");
        int fd=open(p,append?(O_WRONLY|O_APPEND):(O_WRONLY|O_CREAT|O_EXCL),0666);
        if(fd<0)return msg(append?"append: open failed":"write: create failed (no overwrite)");
        char data[INPUT];size_t used=0;
        for(int i=2;i<n;++i){if(i>2)data[used++]=' ';size_t len=strlen(a[i]);memcpy(data+used,a[i],len);used+=len;}
        data[used++]='\n';
        size_t done=0;while(done<used){ssize_t w=::write(fd,data+done,used-done);if(w<=0)break;done+=size_t(w);}
        bool ok=close(fd)==0&&done==used;
        if(!ok){if(!append)unlink(p);return msg(append?"append: failed; partial data possible":"write: failed");}
        return true;
    }
    if(is("source")){
        if(sourcing_)return msg("source: nested scripts disabled");
        if(n!=2||!path(a[1],v,p)||!regular(p,st))return msg("usage: source file");
        constexpr size_t MAX_SCRIPT=4096;
        if(st.st_size<0||st.st_size>static_cast<off_t>(MAX_SCRIPT))return msg("source: 4 KiB limit");
        std::unique_ptr<char,decltype(&free)> script(static_cast<char*>(malloc(MAX_SCRIPT+1)),free);
        if(!script)return msg("source: insufficient memory");
        FILE* in=fopen(p,"rb");if(!in)return msg("source: open failed");
        size_t len=fread(script.get(),1,MAX_SCRIPT+1,in);bool ok=!ferror(in)&&len<=MAX_SCRIPT;
        fclose(in);if(!ok)return msg("source: read failed or file too large");
        script.get()[len]=0;
        unsigned commands=0;size_t line_len=0;
        for(size_t i=0;i<len;++i){unsigned char c=script.get()[i];if(c=='\n'){++commands;line_len=0;}else{if((c=='\r'&&i+1<len&&script.get()[i+1]!='\n')||(c!='\r'&&c!='\t'&&(c<32||c>126)))return msg("source: invalid text");if(++line_len>=INPUT)return msg("source: line too long");}}
        if(len&&script.get()[len-1]!='\n')++commands;
        if(commands>32)return msg("source: 32 line limit");
        sourcing_=true;unsigned number=0;
        char* cursor=script.get();
        while(*cursor){
            ++number;char* row=cursor;char* end=strchr(cursor,'\n');
            if(end){*end=0;cursor=end+1;}else cursor+=strlen(cursor);
            size_t count=strlen(row);if(count&&row[count-1]=='\r')row[count-1]=0;
            while(*row==' '||*row=='\t')++row;
            if(!*row||*row=='#')continue;
            if(!run(row,mounted,f,ctx,yield)||status_!=0){
                sourcing_=false;o.put("source: stopped at line ");o.num(number);o.put("\r\n");status_=1;return true;
            }
            o.tick();
        }
        sourcing_=false;status_=0;return true;
    }
    if(is("cd")){if(n>2||!path(n==2?a[1]:"/DATA",v,p)||stat(p,&st)||!S_ISDIR(st.st_mode))return msg("cd: directory unavailable");strcpy(cwd_,v);return true;}
    if(is("find")||is("tree")){
        const bool find=is("find");const char* pattern="*";
        if(find){if(n!=2&&n!=4)return msg("usage: find path [-name pattern]");if(n==4){if(strcmp(a[2],"-name")||!*a[3]||strchr(a[3],'/'))return msg("invalid find pattern");pattern=a[3];}}
        else if(n>2)return msg("usage: tree [path]");
        if(!path(n>1?a[1]:".",v,p)||stat(p,&st)||!S_ISDIR(st.st_mode))return msg("directory unavailable");
        constexpr unsigned MAX_DEPTH=4,MAX_ENTRIES=128;
        struct Frame{DIR* dir;char logical[PATH];};
        std::unique_ptr<Frame,decltype(&free)> stack(static_cast<Frame*>(scratch(sizeof(Frame)*(MAX_DEPTH+1))),free);
        if(!stack)return msg("insufficient traversal memory");
        Frame* frames=stack.get();frames[0].dir=opendir(p);
        if(!frames[0].dir)return msg("directory unavailable");
        strcpy(frames[0].logical,v);
        unsigned depth=0,entries=0;size_t printed=0;const char* error=nullptr;
        if(!find)o.line(v);
        while(true){
            errno=0;auto* e=readdir(frames[depth].dir);
            if(!e){if(errno){error="directory read failed";break;}closedir(frames[depth].dir);frames[depth].dir=nullptr;if(!depth)break;--depth;continue;}
            if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;
            if(++entries>MAX_ENTRIES){error="traversal entry limit";break;}
            char child[PATH],actual[192];
            if(!norm(frames[depth].logical,e->d_name,child)){error="traversal path limit";break;}
            int z=snprintf(actual,sizeof actual,"%s%s",root_,child);
            if(z<0||size_t(z)>=sizeof actual){error="traversal path limit";break;}
            struct stat t{};
#ifdef ESP_PLATFORM
            if(stat(actual,&t)){error="traversal stat failed";break;}
#else
            if(lstat(actual,&t)){error="traversal stat failed";break;}
#endif
            bool directory=S_ISDIR(t.st_mode);
            if(!find||matchname(pattern,e->d_name)){
                const char* label=find?child:e->d_name;
                size_t cost=strlen(label)+2+(find?0:2*(depth+1)+unsigned(directory));
                if(printed+cost>8192){error="output limit reached";break;}
                if(!find)for(unsigned i=0;i<=depth;++i)o.put("  ");
                o.safe(label);if(!find&&directory)o.put("/");o.put("\r\n");printed+=cost;
            }
            o.tick();
            if(directory){
                if(depth==MAX_DEPTH){error="traversal depth limit";break;}
                DIR* next=opendir(actual);if(!next){error="directory unavailable";break;}
                ++depth;frames[depth].dir=next;strcpy(frames[depth].logical,child);
            }
        }
        for(unsigned i=0;i<=depth;++i)if(frames[i].dir)closedir(frames[i].dir);
        if(error)return msg(error);
        return true;
    }
    if(is("ls")||is("du")){
        bool detail=is("du")||(n>1&&!strcmp(a[1],"-l"));int arg=n>1&&!strcmp(a[1],"-l")?2:1;
        if(n>arg+1||!path(n>arg?a[arg]:".",v,p))return msg("invalid path");
        DIR*d=opendir(p);if(!d)return msg("directory unavailable");unsigned count=0;unsigned long long total=0;
        while(auto*e=readdir(d)){if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;
            char child[320];int z=snprintf(child,sizeof child,"%s/%s",p,e->d_name);if(z<0||size_t(z)>=sizeof child)continue;
            struct stat t{};bool ok=stat(child,&t)==0;if(ok&&S_ISREG(t.st_mode))total+=t.st_size;
            if(!is("du")){if(detail){o.put(ok&&S_ISDIR(t.st_mode)?"d ":"- ");o.num(ok?t.st_size:0);o.put(" ");}o.safe(e->d_name);if(ok&&S_ISDIR(t.st_mode))o.put("/");o.put("\r\n");}
            o.tick();if(++count==128){o.line("listing limit reached");status_=1;break;}
        }closedir(d);if(is("du")){o.num(total);o.line(" bytes (direct files only)");}return true;
    }
    if(is("cp")||is("mv")){
        char v2[PATH],p2[192];if(n!=3||!path(a[1],v,p)||!path(a[2],v2,p2)||!writable(v2)||!regular(p,st))return msg("usage: cp/mv source /DATA/destination");
        if(stat(p2,&st)==0||errno!=ENOENT)return msg("destination exists or unavailable");
        if(is("mv")){if(!writable(v))return msg("source is read-only");return rename(p,p2)==0?true:msg("mv failed");}
        FILE*in=fopen(p,"rb");if(!in)return msg("cp: open failed");int fd=open(p2,O_WRONLY|O_CREAT|O_EXCL,0666);if(fd<0){fclose(in);return msg("cp: create failed");}
        char chunk[512];bool ok=true;size_t r;
        while((r=fread(chunk,1,sizeof chunk,in))){size_t i=0;while(i<r){ssize_t w=write(fd,chunk+i,r-i);if(w<=0){ok=false;break;}i+=size_t(w);}if(!ok)break;o.tick();}
        if(ferror(in))ok=false;
        fclose(in);if(close(fd))ok=false;if(!ok){unlink(p2);return msg("cp: write failed");}return true;
    }
    if(is("touch")||is("mkdir")||is("rmdir")||is("rm")){
        int arg=is("rm")?2:1;
        if(n!=arg+1||(is("rm")&&strcmp(a[1],"-f"))||!path(a[arg],v,p)||!writable(v))return msg("write requires /DATA path; rm -f file");
        if(is("mkdir"))return mkdir(p,0777)==0?true:msg("mkdir failed");
        if(is("rmdir"))return rmdir(p)==0?true:msg("rmdir failed (must be empty)");
        if(is("rm"))return regular(p,st)&&unlink(p)==0?true:msg("rm: regular file required");
        if(stat(p,&st)==0)return S_ISREG(st.st_mode)?true:msg("touch: not a file");
        int fd=open(p,O_WRONLY|O_CREAT|O_EXCL,0666);if(fd<0)return msg("touch failed");return close(fd)==0?true:msg("touch close failed");
    }
    if(is("cmp")){
        char v2[PATH],p2[192];struct stat other{};
        if(n!=3||!path(a[1],v,p)||!path(a[2],v2,p2)||!regular(p,st)||!regular(p2,other))return msg("usage: cmp file file");
        if(st.st_size>static_cast<off_t>(LIMIT)||other.st_size>static_cast<off_t>(LIMIT))return msg("cmp: 64 KiB limit");
        FILE* left=fopen(p,"rb");if(!left)return msg("cmp: open failed");
        FILE* right=fopen(p2,"rb");if(!right){fclose(left);return msg("cmp: open failed");}
        size_t offset=0;bool different=false;int x,y;
        do {x=fgetc(left);y=fgetc(right);if(x!=y){different=true;break;}if(x!=EOF){if(++offset>LIMIT){fclose(left);fclose(right);return msg("cmp: input limit");}if(!(offset%512))o.tick();}}while(x!=EOF);
        bool error=ferror(left)||ferror(right);fclose(left);fclose(right);
        if(error)return msg("cmp: read failed");
        if(different){status_=1;o.put("files differ at byte ");o.num(offset+1);o.put("\r\n");}
        return true;
    }
    if(is("checksum")){
        if(n!=2||!path(a[1],v,p)||!regular(p,st))return msg("usage: checksum file");
        if(st.st_size>static_cast<off_t>(LIMIT))return msg("checksum: 64 KiB limit");
        FILE* in=fopen(p,"rb");if(!in)return msg("checksum: open failed");
        unsigned crc=0xffffffffu;size_t count=0;int c;
        while((c=fgetc(in))!=EOF){if(++count>LIMIT){fclose(in);return msg("checksum: input limit");}crc^=unsigned(c);for(int bit=0;bit<8;++bit)crc=(crc>>1)^((crc&1)?0xedb88320u:0u);if(!(count%512))o.tick();}
        bool error=ferror(in);fclose(in);if(error)return msg("checksum: read failed");
        char hex[16];snprintf(hex,sizeof hex,"%08x",crc^0xffffffffu);o.put(hex);o.put("  ");return info(v);
    }
    if(is("sort")){
        if(n!=2||!path(a[1],v,p)||!regular(p,st))return msg("usage: sort file");
        constexpr size_t MAX=8192, ROWS=128;
        if(st.st_size>static_cast<off_t>(MAX))return msg("sort: 8 KiB input limit");
        std::unique_ptr<char,decltype(&free)> data(static_cast<char*>(scratch(MAX+1)),free);
        std::unique_ptr<char*,decltype(&free)> rows(static_cast<char**>(scratch(sizeof(char*)*ROWS)),free);
        if(!data||!rows)return msg("sort: insufficient memory");
        FILE* in=fopen(p,"rb");if(!in)return msg("sort: open failed");
        size_t len=fread(data.get(),1,MAX+1,in);bool error=ferror(in);fclose(in);
        if(error||len>MAX)return msg("sort: read failed or input limit");
        data.get()[len]=0;size_t count=0,start=0;
        for(size_t i=0;i<=len;++i){
            if(i<len&&data.get()[i]!='\n'){unsigned char c=data.get()[i];if(c!='\t'&&c!='\r'&&(c<32||c>126))return msg("sort: invalid text");continue;}
            if(i==len&&i==start)break;
            if(count==ROWS||i-start>255)return msg("sort: line limit");
            data.get()[i]=0;if(i>start&&data.get()[i-1]=='\r')data.get()[i-1]=0;
            rows.get()[count++]=data.get()+start;start=i+1;o.tick();
        }
        std::sort(rows.get(),rows.get()+count,[](const char* a,const char* b){return strcmp(a,b)<0;});
        size_t printed=0;for(size_t i=0;i<count;++i){printed+=strlen(rows.get()[i])+2;if(printed>8192)return msg("sort: output limit");o.line(rows.get()[i]);o.tick();}
        return true;
    }
    if(is("cut")||is("tr")){
        bool cut=is("cut");unsigned field=0;char delimiter=0;
        const char* from=nullptr;const char* to=nullptr;
        if(cut){
            if(n!=6||strcmp(a[1],"-d")||strlen(a[2])!=1||strcmp(a[3],"-f")||!countarg(a[4],field))
                return msg("usage: cut -d delimiter -f field file");
            delimiter=a[2][0];
        }else{
            if(n!=4||!*a[1]||strlen(a[1])!=strlen(a[2]))return msg("usage: tr from to file (equal length)");
            from=a[1];to=a[2];
            for(size_t i=0;from[i];++i)if(strchr(from+i+1,from[i]))return msg("tr: duplicate source character");
        }
        if(!path(a[cut?5:3],v,p)||!regular(p,st))return msg("regular file required");
        if(st.st_size>static_cast<off_t>(LIMIT))return msg("utility input limit: 64 KiB");
        FILE* in=fopen(p,"rb");if(!in)return msg("open failed");
        char row[256];size_t len=0,bytes=0,printed=0;int c;
        auto emit=[&](){
            if(len&&row[len-1]=='\r')--len;
            row[len]=0;char* result=row;
            if(cut){
                if(strchr(row,delimiter)){
                    for(unsigned i=1;i<field;++i){char* next=strchr(result,delimiter);if(!next){result=row+len;break;}result=next+1;}
                    char* end=strchr(result,delimiter);if(end)*end=0;
                }
            }else{
                for(size_t i=0;i<len;++i){const char* match=strchr(from,row[i]);if(match)row[i]=to[match-from];}
            }
            size_t count=strlen(result)+2;if(printed+count>8192)return false;
            o.line(result);printed+=count;len=0;return true;
        };
        const char* error=nullptr;
        while((c=fgetc(in))!=EOF){
            if(++bytes>LIMIT){error="utility input limit";break;}
            if(c=='\n'){if(!emit()){error="output limit reached";break;}}
            else if(c==0||len==255){error="invalid text or line exceeds 255 bytes";break;}
            else row[len++]=char(c);
            if(!(bytes%512))o.tick();
        }
        if(!error&&ferror(in))error="read error";
        if(!error&&len&&!emit())error="output limit reached";
        fclose(in);if(error)return msg(error);return true;
    }
    unsigned lines=10;int arg=1;const char*pattern=nullptr;
    if((is("head")||is("tail"))&&n>1&&!strcmp(a[1],"-n")){if(n<4||!countarg(a[2],lines))return msg("line count must be 1-100");arg=3;}
    if(is("grep")){if(n!=3)return msg("grep text file");pattern=a[1];arg=2;}
    if(n!=arg+1||!path(a[arg],v,p)||!regular(p,st))return msg("regular file required");
    if(is("stat")){o.safe(v);o.put(": ");o.num(st.st_size);o.line(" bytes, regular file");return true;}
    FILE*in=fopen(p,"rb");if(!in)return msg("open failed");
    if(st.st_size>static_cast<off_t>(LIMIT)){fclose(in);return msg("utility input limit: 64 KiB");}
    unsigned long bytes=0,words=0,nl=0,printed=0;bool word=false;
    if(is("wc")){int c;while((c=fgetc(in))!=EOF){++bytes;if(c=='\n')++nl;if(isspace((unsigned char)c))word=false;else if(!word){++words;word=true;}if(!(bytes%512))o.tick();}o.num(nl);o.put(" ");o.num(words);o.put(" ");o.num(bytes);o.put(" ");o.line(v);}
    else {
        if(is("tail")){int c,last='\n';while((c=fgetc(in))!=EOF){last=c;if(c=='\n')++nl;if(!(++bytes%512))o.tick();}if(last!='\n')++nl;rewind(in);}
        char row[256],prev[256]={};bool have=false;unsigned index=0;
        while(fgets(row,sizeof row,in)){
            size_t len=strlen(row);bool complete=len&&row[len-1]=='\n';if(complete)row[--len]=0;if(len&&row[len-1]=='\r')row[--len]=0;
            if(!complete&&!feof(in)){o.line("line exceeds 255 bytes; stopped");status_=1;break;}
            if(is("head")&&index>=lines)break;
            bool show=(!is("tail")||index+lines>=nl)&&(!pattern||strstr(row,pattern))&&(!is("uniq")||!have||strcmp(row,prev));
            ++index;
            if(is("uniq")){strcpy(prev,row);have=true;}
            if(show){
                size_t extra=0;char prefix[24]{};
                if(is("nl")){int n=snprintf(prefix,sizeof prefix,"%5u  ",index);extra=size_t(n);}
                if(printed+extra+len+2>8192){o.line("output limit reached");status_=1;break;}
                if(is("rev"))std::reverse(row,row+len);
                if(extra)o.put(prefix);
                o.line(row);printed+=extra+len+2;
            }
            o.tick();
        }
    }
    if(is("grep")&&!printed)status_=1;
    bool error=ferror(in);fclose(in);if(error){o.line("read error");status_=1;}return true;
}
}
