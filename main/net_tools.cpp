// SPDX-License-Identifier: GPL-3.0-only
#include "net_tools.hpp"
#include "memory.hpp"
#include "esp_timer.h"
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include "lwip/inet.h"
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#include <strings.h>
namespace {
bool command(const char* line,const char* name){
    size_t n=strlen(name);return !strncasecmp(line,name,n)&&(line[n]==0||line[n]==' ');
}
const char* args(const char* line){while(*line&&*line!=' ')++line;while(*line==' ')++line;return line;}
bool host_valid(const char* host){
    size_t n=strlen(host);if(!n||n>253)return false;
    for(;*host;++host)if(!isalnum((unsigned char)*host)&&*host!='.'&&*host!='-')return false;
    return true;
}
bool port_valid(const char* s,unsigned& port){
    port=0;if(!*s)return false;for(;*s;++s){if(*s<'0'||*s>'9'||port>6553)return false;port=port*10+unsigned(*s-'0');}
    return port>0&&port<=65535;
}
}
bool network_tool(const char* line,VegaOutput out){
    if(command(line,"uptime")){
        if(*args(line)){out("usage: uptime\r\n");return true;}
        unsigned long long seconds=esp_timer_get_time()/1000000;char b[80];
        snprintf(b,sizeof b,"Up %llu days %02llu:%02llu:%02llu\r\n",seconds/86400,seconds/3600%24,seconds/60%60,seconds%60);out(b);return true;
    }
    if(!strcasecmp(line,"netstat")||!strcasecmp(line,"ifconfig")){wifi_status(out);return true;}
    bool lookup=command(line,"nslookup"),probe=command(line,"tcpcheck");
    if(!lookup&&!probe)return false;
    char host[128];unsigned port=0;
    const char* arg=args(line);const char* end=strchr(arg,' ');size_t len=end?size_t(end-arg):strlen(arg);
    if(!len||len>=sizeof host){out("usage: nslookup host | tcpcheck IPv4 port\r\n");return true;}
    memcpy(host,arg,len);host[len]=0;
    if(!host_valid(host)||(lookup&&end)||(probe&&(!end||!port_valid(end+1,port)))){out("usage: nslookup host | tcpcheck IPv4 port\r\n");return true;}
    uint32_t ip=0,mask=0;if(!wifi_remote_address(ip,mask)){out("Network unavailable.\r\n");return true;}
    if(vega::memory_stats().internal_free<12000){out("Network tool: low internal heap.\r\n");return true;}
    if(lookup){
        // lwIP's resolver has its own finite retry policy; no extra worker or persistent socket.
        addrinfo hints{},*result=nullptr;hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;
        int rc=getaddrinfo(host,nullptr,&hints,&result);
        if(rc||!result){if(result)freeaddrinfo(result);out("DNS lookup failed.\r\n");return true;}
        auto* address=reinterpret_cast<sockaddr_in*>(result->ai_addr);char b[64],text[INET_ADDRSTRLEN];
        if(inet_ntop(AF_INET,&address->sin_addr,text,sizeof text)){snprintf(b,sizeof b,"IPv4: %s\r\n",text);out(b);}
        else out("Address conversion failed.\r\n");
        freeaddrinfo(result);return true;
    }
    sockaddr_in address{};address.sin_family=AF_INET;address.sin_port=htons(port);
    if(inet_pton(AF_INET,host,&address.sin_addr)!=1){out("tcpcheck requires a numeric IPv4 address.\r\n");return true;}
    int fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(fd<0){out("Socket unavailable.\r\n");return true;}
    int flags=fcntl(fd,F_GETFL,0);
    if(flags<0||fcntl(fd,F_SETFL,flags|O_NONBLOCK)<0){close(fd);out("Socket setup failed.\r\n");return true;}
    auto start=esp_timer_get_time();int rc=connect(fd,reinterpret_cast<sockaddr*>(&address),sizeof address);
    int error=rc==0?0:errno;
    if(rc<0&&(error==EINPROGRESS||error==EWOULDBLOCK)){
        fd_set writable;FD_ZERO(&writable);FD_SET(fd,&writable);timeval timeout{3,0};
        rc=select(fd+1,nullptr,&writable,nullptr,&timeout);
        if(rc>0){socklen_t size=sizeof error;if(getsockopt(fd,SOL_SOCKET,SO_ERROR,&error,&size)<0)error=errno;}
        else error=rc==0?ETIMEDOUT:errno;
    }
    close(fd);char b[96];if(!error)snprintf(b,sizeof b,"TCP connected in %lld ms\r\n",(long long)((esp_timer_get_time()-start)/1000));
    else snprintf(b,sizeof b,"TCP connection failed (errno %d)\r\n",error);
    out(b);return true;
}
