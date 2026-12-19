// SPDX-License-Identifier: GPL-3.0-only
#include "pilot_files.hpp"
#include "app_core.hpp"
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
namespace vega {
namespace {
using Result=PilotFileResult;
bool path_for(const char* dir,const char* name,char (&path)[256]){
    if(!dir||!*dir||!safe_filename(name))return false;
    const char* ext=strrchr(name,'.');
    if(!ext||strlen(ext)!=4||
       (ext[1]!='P'&&ext[1]!='p')||(ext[2]!='I'&&ext[2]!='i')||
       (ext[3]!='L'&&ext[3]!='l'))return false;
    if((name[0]=='V'||name[0]=='v')&&(name[1]=='G'||name[1]=='g')&&
       (name[2]=='T'||name[2]=='t'))return false;
    int n=snprintf(path,sizeof path,"%s/%s",dir,name);
    return n>0&&size_t(n)<sizeof path;
}
bool write_all(int fd,const char* s,size_t n){
    while(n){
        ssize_t w=write(fd,s,n);
        if(w<0&&errno==EINTR)continue;
        if(w<=0)return false;
        s+=w;n-=size_t(w);
    }
    return true;
}
}
PilotFileResult pilot_save(const hb_pilot::Session& p,const char* dir,const char* name){
    if(!p.active()||p.waiting())return Result::busy;
    char path[256];if(!path_for(dir,name,path))return Result::invalid_name;
    int fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0666);
    if(fd<0)return errno==EEXIST?Result::exists:Result::unavailable;
    bool ok=true;
    for(unsigned i=0;i<p.source_count()&&ok;++i){
        const char* line=p.source_line(i);
        ok=write_all(fd,line,strlen(line))&&write_all(fd,"\n",1);
    }
    if(close(fd)!=0)ok=false;
    if(!ok){unlink(path);return Result::write_error;}
    return Result::ok;
}
PilotFileResult pilot_load(hb_pilot::Session& p,const char* dir,const char* name){
    if(!p.active()||p.waiting())return Result::busy;
    char path[256];if(!path_for(dir,name,path))return Result::invalid_name;
    struct stat st{};
    if(stat(path,&st)||!S_ISREG(st.st_mode))return Result::unavailable;
    constexpr auto count_max=hb_pilot::Session::max_lines;
    constexpr auto width=hb_pilot::Session::line_width;
    constexpr size_t max_bytes=count_max*(width+1);
    if(st.st_size<0||size_t(st.st_size)>max_bytes)return Result::invalid_source;
    FILE* f=fopen(path,"rb");if(!f)return Result::unavailable;
    char lines[count_max][width]{};
    unsigned count=0,col=0;size_t bytes=0;bool cr=false;
    Result result=Result::ok;
    for(int c;(c=fgetc(f))!=EOF;){
        if(++bytes>max_bytes){result=Result::invalid_source;break;}
        if(cr&&c!='\n'){result=Result::invalid_source;break;}
        if(c=='\r'){cr=true;continue;}
        if(c=='\n'){
            cr=false;
            if(col){++count;col=0;}
            continue;
        }
        if(c<32||c>126||count==count_max||col>=width-1){
            result=Result::invalid_source;break;
        }
        lines[count][col++]=char(c);
    }
    if(ferror(f))result=Result::read_error;
    if(fclose(f)!=0)result=Result::read_error;
    if(cr&&result==Result::ok)result=Result::invalid_source;
    if(col)++count;
    if(result!=Result::ok)return result;
    return p.replace_source(lines,count)?Result::ok:Result::invalid_source;
}
const char* pilot_file_message(PilotFileResult r){
    switch(r){
        case Result::ok:return "OK.\r\n";
        case Result::invalid_name:return "Use a simple 8.3 .PIL filename in DATA.\r\n";
        case Result::unavailable:return "File or SD unavailable.\r\n";
        case Result::exists:return "File exists; not overwritten.\r\n";
        case Result::read_error:return "Read failed; program retained.\r\n";
        case Result::invalid_source:return "Invalid or oversized source; program retained.\r\n";
        case Result::write_error:return "Save failed; inspect the card for incomplete new files.\r\n";
        case Result::busy:return "PILOT must be idle.\r\n";
    }
    return "File error.\r\n";
}
}
