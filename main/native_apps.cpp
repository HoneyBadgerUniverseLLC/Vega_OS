// SPDX-License-Identifier: GPL-3.0-only
#include "native_apps.hpp"
#include "remote.hpp"
#include "app_core.hpp"
#include "memory.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cerrno>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
void run_reversi(vega::Display&,fabgl::Terminal&);
void run_paint(vega::Display&,fabgl::Terminal&);
namespace {
void out(fabgl::Terminal& t,const char* s){t.write(s);remote_emit(s);}
void safe_text(fabgl::Terminal& t,const char* s){
    for(;*s;++s){unsigned char c=*s;char ch=char(c>=32&&c<=126?c:'?');t.write(ch);remote_emit_char(ch);}
}
bool command(const char* line,const char* name){
    size_t n=strlen(name);return !strncmp(line,name,n)&&(line[n]==0||line[n]==' ');
}
const char* arg(const char* line,const char* name){
    const char* p=line+strlen(name);while(*p==' ')++p;return p;
}
bool path_for(const char* name,char* path,size_t n){
    if(!vega::safe_filename(name))return false;
    int k=snprintf(path,n,"/sd/VEGA/DATA/%s",name);return k>0&&size_t(k)<n;
}
void files(fabgl::Terminal& t,bool sd){
    if(!sd){out(t,"SD unavailable.\r\n");return;}
    DIR* d=opendir("/sd/VEGA/DATA");if(!d){out(t,"DATA directory unavailable.\r\n");return;}
    out(t,"User files /VEGA/DATA\r\n");unsigned n=0;
    while(auto* e=readdir(d)){
        if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;
        safe_text(t,e->d_name);out(t,"\r\n");
        if(++n==100){out(t,"Listing limited to 100 entries.\r\n");break;}
    }
    closedir(d);
}
void view(fabgl::Terminal& t,bool sd,const char* name,bool hex){
    if(!sd){out(t,"SD unavailable.\r\n");return;}
    char path[48];if(!path_for(name,path,sizeof path)){out(t,"Use a simple 8.3 filename in DATA.\r\n");return;}
    struct stat st{};if(stat(path,&st)||!S_ISREG(st.st_mode)){out(t,"File unavailable.\r\n");return;}
    FILE* f=fopen(path,"rb");if(!f){out(t,"Cannot open file.\r\n");return;}
    unsigned limit=hex?256:2048;unsigned i=0;
    for(;i<limit;++i){
        int c=fgetc(f);if(c==EOF)break;
        if(hex){
            char b[20];if(i%16==0){snprintf(b,sizeof b,"%04X: ",i);out(t,b);}
            snprintf(b,sizeof b,"%02X ",unsigned(c));out(t,b);if(i%16==15)out(t,"\r\n");
        }else if(c=='\n')out(t,"\r\n");else if(c!='\r'){char ch=char(c>=32&&c<=126?c:'.');t.write(ch);remote_emit_char(ch);}
        if((i&63)==63)vTaskDelay(1);
    }
    if(ferror(f))out(t,"\r\nRead error.");
    else if(i==limit&&fgetc(f)!=EOF)out(t,"\r\nPreview limit reached.");
    fclose(f);out(t,"\r\n");
}
int key(fabgl::Terminal& t){
    for(;;){int k=remote_key(t);if(k>=0)return k;vTaskDelay(pdMS_TO_TICKS(10));}
}
void note(fabgl::Terminal& t,bool sd,const char* name){
    if(!sd){out(t,"SD unavailable.\r\n");return;}
    char path[48];if(!path_for(name,path,sizeof path)){out(t,"NOTES NAME.TXT (new file only)\r\n");return;}
    struct stat st{};if(stat(path,&st)==0||errno!=ENOENT){out(t,"File exists or path unavailable.\r\n");return;}
    constexpr size_t cap=65536;
    vega::AppBuffer storage(cap);
    char* buf=static_cast<char*>(storage.data());
    if(!buf){out(t,"64 KiB external buffer unavailable.\r\n");return;}
    size_t n=0;
    out(t,"New note: Ctrl-S saves, Esc cancels. Enter starts a line.\r\n");
    for(;;){
        int k=key(t);
        if(k==27){out(t,"\r\nCancelled.\r\n");break;}
        if(k==19){
            int fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0666);
            if(fd<0){out(t,"\r\nSave failed (file may already exist).\r\n");break;}
            size_t off=0;char chunk[256];
            while(off<n){size_t count=n-off<sizeof chunk?n-off:sizeof chunk;memcpy(chunk,buf+off,count);ssize_t w=write(fd,chunk,count);if(w<=0)break;off+=size_t(w);}
            int rc=close(fd);
            out(t,off==n&&rc==0?"\r\nSaved.\r\n":"\r\nWrite incomplete: inspect new file.\r\n");break;
        }
        if(k==8||k==127){if(n&&buf[n-1]!='\n'){--n;out(t,"\b\x1b[K");}continue;}
        if(n==cap){out(t,"\r\nBuffer full. Ctrl-S or Esc.\r\n");continue;}
        if(k==13||k==10){buf[n++]='\n';out(t,"\r\n");}
        else if(k>=32&&k<=126){buf[n++]=char(k);t.write(char(k));remote_emit_char(char(k));}
    }
}
void calendar(fabgl::Terminal& t,const char* args){
    int y=0,m=0;if(!vega::parse_month(args,y,m)){out(t,"CALENDAR YYYY MM\r\n");return;}
    char b[64];snprintf(b,sizeof b,"    %04d-%02d\r\nSu Mo Tu We Th Fr Sa\r\n",y,m);out(t,b);
    int wd=vega::first_weekday(y,m);for(int i=0;i<wd;++i)out(t,"   ");
    for(int d=1;d<=vega::month_days(y,m);++d){snprintf(b,sizeof b,"%2d ",d);out(t,b);if(++wd==7){out(t,"\r\n");wd=0;}}
    if(wd)out(t,"\r\n");
}
}
bool run_native_app(const char* line,bool sd,vega::Display& display,fabgl::Terminal& t){
    if(!strcmp(line,"APPS")){
        out(t,"VEGA APPLICATIONS\r\nPILOT               Interactive programming\r\nTESSERA             Cellular automata\r\nCALC 12*34          Integer calculator\r\nCALENDAR 2026 12    Gregorian calendar\r\nFILES               User file list\r\nVIEW NAME.TXT       Text preview\r\nHEX NAME.BIN        Hex preview\r\nNOTES NAME.TXT      Create new text file\r\nREVERSI             Two-player board game\r\nPAINT               Pixel sketchpad\r\nSYS / PSRAM         System information\r\n");return true;
    }
    if(command(line,"CALC")){
        int64_t result=0;char b[48];if(vega::calculate(arg(line,"CALC"),result)){snprintf(b,sizeof b,"%lld\r\n",(long long)result);out(t,b);}else out(t,"CALC A +|-|*|/|% B (integer operands up to 1 billion; nonzero divisor)\r\n");return true;
    }
    if(command(line,"CALENDAR")){calendar(t,arg(line,"CALENDAR"));return true;}
    if(!strcmp(line,"FILES")){files(t,sd);return true;}
    if(command(line,"VIEW")){view(t,sd,arg(line,"VIEW"),false);return true;}
    if(command(line,"HEX")){view(t,sd,arg(line,"HEX"),true);return true;}
    if(!strcmp(line,"REVERSI")){run_reversi(display,t);return true;}
    if(!strcmp(line,"PAINT")){run_paint(display,t);return true;}
    if(command(line,"NOTES")){note(t,sd,arg(line,"NOTES"));return true;}
    return false;
}
