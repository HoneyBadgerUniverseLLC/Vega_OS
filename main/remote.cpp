// SPDX-License-Identifier: GPL-3.0-only
#include "remote.hpp"
#include "memory.hpp"
#include "esp_random.h"
#include "esp_timer.h"
#include "psa/crypto.h"
#include "lwip/sockets.h"
#include "lwip/inet.h"
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <cstdint>

namespace {
constexpr unsigned PORT=4627, MAX_LINE=272;
int listener=-1,peer=-1;
uint32_t bound_ip=0,mask=0;
psa_key_id_t key=0;
char nonce[33]{},input[MAX_LINE]{},pending[192]{},output[256]{};
unsigned used=0,output_used=0,key_read=0,key_write=0;
uint64_t sequence=0;
unsigned char keys[32]{};
bool active=false,remote_job=false,authenticated=false;
int64_t last_input=0,last_address_check=0,last_frame=0;
void wipe(void* p,size_t n){auto* v=static_cast<volatile unsigned char*>(p);while(n--)*v++=0;}
void hex(char* out,const unsigned char* in,size_t n){
    const char* digits="0123456789abcdef";
    for(size_t i=0;i<n;++i){out[2*i]=digits[in[i]>>4];out[2*i+1]=digits[in[i]&15];}out[2*n]=0;
}
int nibble(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
bool unhex(unsigned char* out,const char* in,size_t n){
    for(size_t i=0;i<n;++i){int a=nibble(in[2*i]),b=nibble(in[2*i+1]);if(a<0||b<0)return false;out[i]=static_cast<unsigned char>(a*16+b);}return true;
}
void disconnect(){
    if(peer>=0)close(peer);
    peer=-1;authenticated=false;used=output_used=key_read=key_write=0;sequence=0;pending[0]=0;nonce[0]=0;
}
void stop(){
    disconnect();if(listener>=0)close(listener);listener=-1;
    if(key){psa_destroy_key(key);key=0;}
    bound_ip=mask=0;
}
bool nonblocking(int fd){int flags=fcntl(fd,F_GETFL,0);return flags>=0&&fcntl(fd,F_SETFL,flags|O_NONBLOCK)==0;}
bool send_text(const char* s){
    if(peer<0)return false;
    size_t n=strlen(s);
    // Never block the foreground VGA task on a slow client.
    ssize_t r=send(peer,s,n,0);
    if(r<0||size_t(r)!=n){disconnect();return false;}return true;
}
void flush(){
    if(!output_used)return;
    char frame[2*sizeof output+4];frame[0]='O';frame[1]=' ';hex(frame+2,reinterpret_cast<unsigned char*>(output),output_used);
    size_t n=2+2*output_used;frame[n++]='\n';frame[n]=0;output_used=0;send_text(frame);
}
void receive_line(){
    input[used]=0;
    if(used<66||input[64]!=' '){disconnect();return;}
    unsigned char mac[32];
    if(!unhex(mac,input,32)){disconnect();return;}
    const char* payload=input+65;
    char message[320];int n=snprintf(message,sizeof message,"%s:%llu:%s",nonce,(unsigned long long)sequence,payload);
    if(n<0||size_t(n)>=sizeof message||psa_mac_verify(key,PSA_ALG_HMAC(PSA_ALG_SHA_256),reinterpret_cast<const uint8_t*>(message),size_t(n),mac,sizeof mac)!=PSA_SUCCESS){disconnect();return;}
    ++sequence;authenticated=true;last_input=esp_timer_get_time();
    if(!strcmp(payload,"PING")){send_text("PONG\n");return;}
    if(!strcmp(payload,"STATE")){send_text(active?"BUSY\n":"IDLE\n");return;}
    if(!strncmp(payload,"RUN ",4)){
        size_t len=strlen(payload+4);
        if(active||pending[0]){send_text("ERR busy\n");return;}
        if(!len||len>=sizeof pending){send_text("ERR command length\n");return;}
        memcpy(pending,payload+4,len+1);send_text("OK\n");return;
    }
    if(!strncmp(payload,"KEY ",4)&&strlen(payload)==6){
        unsigned char k=0;
        if(!active||!remote_job||!unhex(&k,payload+4,1)||!k||k>127){send_text("ERR key unavailable\n");return;}
        unsigned next=(key_write+1)%sizeof keys;
        if(next==key_read){send_text("ERR input full\n");return;}
        keys[key_write]=k;key_write=next;return;
    }
    send_text("ERR request\n");
}
}
bool remote_command(const char* line,VegaOutput out){
    if(strcmp(line,"REMOTE")&&strcmp(line,"REMOTE ON")&&strcmp(line,"REMOTE OFF"))return false;
    if(!strcmp(line,"REMOTE OFF")){stop();out("Remote service off.\r\n");return true;}
    if(!strcmp(line,"REMOTE")){
        out(listener>=0?"Remote on, TCP 4627. REMOTE OFF stops it.\r\n":"Remote off. REMOTE ON enables a session key.\r\n");return true;
    }
    stop();
    uint32_t ip=0,netmask=0;
    if(!wifi_remote_address(ip,netmask)){out("Remote requires associated WPA2/WPA3 Wi-Fi and IPv4.\r\n");return true;}
    if(vega::memory_stats().internal_free<12288){out("Remote: insufficient internal heap (12 KiB minimum).\r\n");return true;}
    unsigned char secret[32];esp_fill_random(secret,sizeof secret);
    auto attributes=psa_key_attributes_init();
    psa_set_key_type(&attributes,PSA_KEY_TYPE_HMAC);
    psa_set_key_bits(&attributes,256);
    psa_set_key_usage_flags(&attributes,PSA_KEY_USAGE_VERIFY_MESSAGE);
    psa_set_key_algorithm(&attributes,PSA_ALG_HMAC(PSA_ALG_SHA_256));
    auto result=psa_crypto_init();
    if(result==PSA_SUCCESS)result=psa_import_key(&attributes,secret,sizeof secret,&key);
    psa_reset_key_attributes(&attributes);
    if(result!=PSA_SUCCESS){wipe(secret,sizeof secret);stop();out("Remote: authentication setup failed.\r\n");return true;}
    listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_port=htons(PORT);addr.sin_addr.s_addr=ip;
    if(listener<0||!nonblocking(listener)||bind(listener,reinterpret_cast<sockaddr*>(&addr),sizeof addr)<0||listen(listener,1)<0){
        wipe(secret,sizeof secret);stop();out("Remote: socket setup failed.\r\n");return true;
    }
    bound_ip=ip;mask=netmask;last_address_check=0;
    char text[65];hex(text,secret,sizeof secret);wipe(secret,sizeof secret);
    out("Remote enabled on local subnet, TCP 4627. Session key:\r\n");out(text);out("\r\n");
    wipe(text,sizeof text);
    out("Enter this key on Mac. REMOTE OFF or reboot revokes it.\r\n");
    return true;
}
void remote_poll(){
    if(listener<0)return;
    auto now=esp_timer_get_time();
    if(now-last_address_check>=1000000){
        last_address_check=now;uint32_t ip=0,netmask=0;
        if(!wifi_remote_address(ip,netmask)||ip!=bound_ip||netmask!=mask){stop();return;}
    }
    if(peer>=0&&!authenticated&&now-last_input>=10000000)disconnect();
    if(peer<0){
        if(remote_job)return; // never leak a prior job to a newly accepted connection

        sockaddr_in from{};socklen_t len=sizeof from;
        int fd=accept(listener,reinterpret_cast<sockaddr*>(&from),&len);
        if(fd<0)return;
        if((from.sin_addr.s_addr&mask)!=(bound_ip&mask)||!nonblocking(fd)){close(fd);return;}
        peer=fd;last_input=now;unsigned char random[16];esp_fill_random(random,sizeof random);hex(nonce,random,sizeof random);
        char greeting[48];snprintf(greeting,sizeof greeting,"VEGA1 %s\n",nonce);send_text(greeting);
    }
    flush();
    // Limit work per tick, including an attacker sending a continuous stream.
    for(unsigned i=0;i<384&&peer>=0;++i){
        unsigned char c=0;ssize_t n=recv(peer,&c,1,0);
        if(n==0){disconnect();break;}
        if(n<0){if(errno!=EAGAIN&&errno!=EWOULDBLOCK)disconnect();break;}
        if(c=='\n'){receive_line();used=0;}
        else if(c<32||c>126||used+1>=sizeof input){disconnect();break;}
        else input[used++]=char(c);
    }
}
bool remote_take_command(char* dst,unsigned cap){
    if(active||!pending[0]||strlen(pending)>=cap)return false;
    strcpy(dst,pending);pending[0]=0;return true;
}
void remote_begin(bool remote){active=true;remote_job=remote;last_frame=0;key_read=key_write=0;}
void remote_finish(){flush();if(remote_job&&peer>=0)send_text("DONE\n");active=false;remote_job=false;key_read=key_write=0;}
void remote_emit_char(char c){if(peer<0||!remote_job||!authenticated)return;output[output_used++]=c;if(output_used==sizeof output)flush();}
void remote_emit(const char* s){for(;*s;++s)remote_emit_char(*s);}
int remote_key(fabgl::Terminal& t){
    remote_poll();
    if(t.available())return t.read();
    if(remote_job&&key_read!=key_write){int c=keys[key_read];key_read=(key_read+1)%sizeof keys;return c;}
    return -1;
}

void remote_frame(const char* kind,const unsigned char* data,unsigned bytes,unsigned x,unsigned y,unsigned long generation,unsigned long population){
    if(peer<0||!remote_job||!authenticated||bytes>768)return;
    auto now=esp_timer_get_time();
    if(last_frame&&now-last_frame<250000)return;
    last_frame=now;flush();if(peer<0)return;
    // Static storage: no large frame buffer on the VGA application stack.
    static char frame[1664];
    int n=snprintf(frame,sizeof frame,"F %s %u %u %lu %lu ",kind,x,y,generation,population);
    if(n<0||size_t(n)+2*bytes+2>sizeof frame)return;
    hex(frame+n,data,bytes);n+=2*bytes;frame[n++]='\n';frame[n]=0;
    send_text(frame);
}
