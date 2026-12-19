// SPDX-License-Identifier: GPL-3.0-only
#include "remote.hpp"
#include "remote_tls.hpp"
#ifdef VEGA_DIAGNOSTIC
#include "vnc_lab.hpp"
#endif
#include "nvs.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "memory.hpp"
#include "app_core.hpp"
#include <sys/stat.h>
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_log.h"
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
int64_t last_input=0,last_address_check=0,last_frame=0,last_retry=0;
struct Pairing { uint8_t version,enabled,ssid[32],credential[32]; };
Pairing pairing{};
bool tls_ready=false;
#ifdef VEGA_DIAGNOSTIC
bool vnc_active=false;
#endif
void quiet(const char*) {}
bool save_pairing(const Pairing& value){
    nvs_handle_t h;if(nvs_open("vega_remote",NVS_READWRITE,&h)!=ESP_OK)return false;
    auto e=nvs_set_blob(h,"pair",&value,sizeof value);
    if(e==ESP_OK)e=nvs_commit(h);
    nvs_close(h);return e==ESP_OK;
}
bool erase_pairing(){
    nvs_handle_t h;if(nvs_open("vega_remote",NVS_READWRITE,&h)!=ESP_OK)return false;
    auto e=nvs_erase_key(h,"pair");if(e==ESP_ERR_NVS_NOT_FOUND)e=ESP_OK;
    if(e==ESP_OK)e=nvs_commit(h);
    nvs_close(h);return e==ESP_OK;
}
constexpr size_t TRANSFER_MAX=65536, CHUNK=64;
bool storage_ready=false, uploading=false;
int file_fd=-1;
size_t file_size=0,file_offset=0;
char target[48]{},temporary[48]{};
// Transfer replies fit here; retain the exact TLS write buffer across WANT_WRITE.
char transfer_reply[2*CHUNK+7]{};
size_t reply_size=0,reply_offset=0;
int64_t reply_started=0;
void transfer_close(){
    if(file_fd>=0)close(file_fd);
    file_fd=-1;
    if(temporary[0])unlink(temporary);
    temporary[0]=target[0]=0;uploading=false;file_size=file_offset=0;
}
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
#ifdef VEGA_DIAGNOSTIC
    vega::vnc_stop();vnc_active=false;
#endif
    transfer_close();
    reply_size=reply_offset=0;reply_started=0;
    tls_disconnect();tls_ready=false;
    if(peer>=0)close(peer);
    peer=-1;authenticated=false;used=output_used=key_read=key_write=0;sequence=0;pending[0]=0;nonce[0]=0;
}
void stop(){
    disconnect();if(listener>=0)close(listener);listener=-1;
    tls_shutdown();
    if(key){psa_destroy_key(key);key=0;}
    bound_ip=mask=0;
}
bool nonblocking(int fd){int flags=fcntl(fd,F_GETFL,0);return flags>=0&&fcntl(fd,F_SETFL,flags|O_NONBLOCK)==0;}
bool send_text(const char* s){
    if(peer<0||!tls_ready)return false;
    size_t n=strlen(s);
    // Never block the foreground VGA task on a slow client.
    if(tls_write(s,n)!=int(n)){ESP_LOGW("vega-remote","foreground reply could not be sent");disconnect();return false;}return true;
}
void flush(){
    if(!output_used)return;
    char frame[2*sizeof output+4];frame[0]='O';frame[1]=' ';hex(frame+2,reinterpret_cast<unsigned char*>(output),output_used);
    size_t n=2+2*output_used;frame[n++]='\n';frame[n]=0;output_used=0;send_text(frame);
}
bool transfer_path(const char* name,char* path){
    if(!vega::safe_filename(name))return false;
    // Keep the temporary upload namespace separate from normal user files.
    if(strlen(name)>=3&&(name[0]=='V'||name[0]=='v')&&(name[1]=='G'||name[1]=='g')&&(name[2]=='T'||name[2]=='t'))return false;
    return snprintf(path,48,"/sd/VEGA/DATA/%s",name)>0;
}
bool parse_size(const char* s,size_t& value){
    value=0;if(!*s)return false;
    for(;*s;++s){if(*s<'0'||*s>'9'||value>TRANSFER_MAX/10)return false;value=value*10+size_t(*s-'0');}
    return value<=TRANSFER_MAX;
}
// Do not read the next request until the current reply has been transmitted.
// This keeps TLS retries nonblocking and prevents replaying SD operations.
bool drain_transfer_reply(){
    if(!reply_size)return true;
    int n=tls_write(transfer_reply+reply_offset,reply_size-reply_offset);
    if(n<0||size_t(n)>reply_size-reply_offset||
       esp_timer_get_time()-reply_started>=10000000){
        ESP_LOGW("vega-remote","transfer reply failed or timed out");
        disconnect();return false;
    }
    reply_offset+=size_t(n);
    if(reply_offset==reply_size){reply_size=reply_offset=0;return true;}
    return false;
}
void send_transfer_reply(const char* message){
    // Foreground jobs may emit further frames synchronously; never queue
    // a transfer error behind those frames.
    if(active||pending[0]){send_text(message);return;}
    size_t n=strlen(message);
    if(reply_size||n>=sizeof transfer_reply){disconnect();return;}
    memcpy(transfer_reply,message,n);
    reply_size=n;reply_offset=0;reply_started=esp_timer_get_time();
    drain_transfer_reply();
}
void transfer_error(const char* message){transfer_close();send_transfer_reply(message);}
bool transfer_request(const char* p){
    if(!strcmp(p,"ABORT")){transfer_close();send_transfer_reply("OK\n");return true;}
    if(!strncmp(p,"GET ",4)||!strncmp(p,"PUT ",4)){
        if(active||pending[0]||file_fd>=0||!storage_ready){send_transfer_reply("ERR storage busy or unavailable\n");return true;}
        bool put=p[0]=='P';
        char name[13]{};const char* arg=p+4;const char* space=strchr(arg,' ');
        size_t len=space?size_t(space-arg):strlen(arg);
        size_t requested=0;
        if(!len||len>=sizeof name||(put?(!space||!parse_size(space+1,requested)):space!=nullptr)){
            send_transfer_reply("ERR transfer arguments\n");return true;
        }
        memcpy(name,arg,len);
        if(!transfer_path(name,target)){send_transfer_reply("ERR use 8.3 DATA filename\n");return true;}
        struct stat st{};
        if(put){
            if(stat(target,&st)==0||errno!=ENOENT){send_transfer_reply("ERR destination exists or unavailable\n");return true;}
            for(unsigned attempt=0;attempt<8;++attempt){
                snprintf(temporary,sizeof temporary,"/sd/VEGA/DATA/VGT%05lx.TMP",(unsigned long)(esp_random()&0xfffff));
                file_fd=open(temporary,O_WRONLY|O_CREAT|O_EXCL,0666);
                if(file_fd>=0)break;
                temporary[0]=0;if(errno!=EEXIST)break;
            }
            if(file_fd<0){send_transfer_reply("ERR upload staging failed\n");return true;}
            uploading=true;file_size=requested;file_offset=0;send_transfer_reply("OK\n");
        }else{
            if(stat(target,&st)||!S_ISREG(st.st_mode)||st.st_size<0||size_t(st.st_size)>TRANSFER_MAX){send_transfer_reply("ERR file unavailable or exceeds 64 KiB\n");return true;}
            file_fd=open(target,O_RDONLY);if(file_fd<0){send_transfer_reply("ERR open failed\n");return true;}
            uploading=false;file_size=size_t(st.st_size);file_offset=0;
            char response[32];snprintf(response,sizeof response,"SIZE %u\n",unsigned(file_size));send_transfer_reply(response);
        }
        return true;
    }
    if(!strcmp(p,"NEXT")){
        if(file_fd<0||uploading){send_transfer_reply("ERR no download\n");return true;}
        if(file_offset==file_size){transfer_close();send_transfer_reply("END\n");return true;}
        unsigned char data[CHUNK];size_t want=file_size-file_offset;if(want>CHUNK)want=CHUNK;
        ssize_t n=read(file_fd,data,want);
        if(n<=0||size_t(n)>want){transfer_error("ERR read failed\n");return true;}
        file_offset+=size_t(n);char response[2*CHUNK+7]="DATA ";hex(response+5,data,size_t(n));size_t end=5+2*size_t(n);response[end]='\n';response[end+1]=0;send_transfer_reply(response);return true;
    }
    if(!strncmp(p,"DATA ",5)){
        if(file_fd<0||!uploading){send_transfer_reply("ERR no upload\n");return true;}
        size_t len=strlen(p+5);unsigned char data[CHUNK];
        if(!len||len%2||len>2*CHUNK||len/2>file_size-file_offset||!unhex(data,p+5,len/2)){transfer_error("ERR invalid chunk\n");return true;}
        size_t off=0;while(off<len/2){ssize_t n=write(file_fd,data+off,len/2-off);if(n<=0){transfer_error("ERR write failed\n");return true;}off+=size_t(n);}
        file_offset+=off;send_transfer_reply("OK\n");return true;
    }
    if(!strcmp(p,"COMMIT")){
        if(file_fd<0||!uploading){send_transfer_reply("ERR no upload\n");return true;}
        if(file_offset!=file_size){transfer_error("ERR incomplete upload\n");return true;}
        int result=close(file_fd);file_fd=-1;
        struct stat st{};
        if(result||stat(target,&st)==0||errno!=ENOENT||rename(temporary,target)){
            transfer_error("ERR commit failed\n");return true;
        }
        temporary[0]=0;transfer_close();send_transfer_reply("END\n");return true;
    }
    return false;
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
    if(!strcmp(payload,"STATE")){send_text(active||file_fd>=0?"BUSY\n":"IDLE\n");return;}
    if(!strcmp(payload,"QUIT")){disconnect();return;}
#ifdef VEGA_DIAGNOSTIC
    if(!strcmp(payload,"VNC")){
        if(remote_job||pending[0]||file_fd>=0||reply_size||!vega::vnc_start()){send_text("ERR VNC unavailable\n");return;}
        if(send_text("RFB\n"))vnc_active=true;
        return;
    }
#endif
    if(transfer_request(payload))return;
    if(!strncmp(payload,"RUN ",4)){
        size_t len=strlen(payload+4);
        if(active||pending[0]||file_fd>=0){send_text("ERR busy\n");return;}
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
bool start_listener(VegaOutput out){
    if(listener>=0)return true;
    uint32_t ip=0,netmask=0;uint8_t ssid[32]{};
    if(pairing.version!=1||!pairing.enabled||!wifi_remote_address(ip,netmask,ssid)||memcmp(ssid,pairing.ssid,32)){
        out("Remote: connect to paired WPA2/WPA3 network.\r\n");return false;
    }
    const auto heap=vega::memory_stats();
    if(!vega::remote_budget_ok(heap)){
        char message[96];
        snprintf(message,sizeof message,"Remote: insufficient internal heap (%zu free, 12288 required).\r\n",heap.internal_free);
        out(message);return false;
    }
    if(psa_crypto_init()!=PSA_SUCCESS){out("Remote: crypto setup failed.\r\n");return false;}
    auto attributes=psa_key_attributes_init();
    psa_set_key_type(&attributes,PSA_KEY_TYPE_HMAC);
    psa_set_key_bits(&attributes,256);
    psa_set_key_usage_flags(&attributes,PSA_KEY_USAGE_VERIFY_MESSAGE);
    psa_set_key_algorithm(&attributes,PSA_ALG_HMAC(PSA_ALG_SHA_256));
    auto result=psa_import_key(&attributes,pairing.credential,sizeof pairing.credential,&key);
    psa_reset_key_attributes(&attributes);
    if(result!=PSA_SUCCESS||!tls_configure(pairing.credential,sizeof pairing.credential)){
        stop();out("Remote: TLS/authentication setup failed.\r\n");return false;
    }
    listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    int reuse=1;
    if(listener>=0)setsockopt(listener,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof reuse);
    sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_port=htons(PORT);addr.sin_addr.s_addr=ip;
    if(listener<0||!nonblocking(listener)||bind(listener,reinterpret_cast<sockaddr*>(&addr),sizeof addr)<0||listen(listener,1)<0){
        int error=errno;stop();char text[80];snprintf(text,sizeof text,"Remote socket setup failed (errno %d).\r\n",error);out(text);return false;
    }
    bound_ip=ip;mask=netmask;last_address_check=0;
    out("Remote TLS service on, TCP 4627.\r\n");return true;
}
// This receiver exists only while a physical-console REMOTE USB command
// is in progress. UART input is never passed to the shell or echoed.
bool usb_pair(VegaOutput out){
    Pairing next{};uint32_t ip=0,netmask=0;
    if(!wifi_remote_address(ip,netmask,next.ssid)){
        out("Connect to trusted Wi-Fi first.\r\n");return false;
    }
    constexpr uart_port_t port=UART_NUM_0;
    const bool install=!uart_is_driver_installed(port);
    if(install&&uart_driver_install(port,256,0,0,nullptr,0)!=ESP_OK){
        out("USB pairing receiver unavailable.\r\n");return false;
    }
    uart_flush_input(port);
    char line[72]{};size_t used=0;bool overflow=false,valid=false;
    const auto deadline=esp_timer_get_time()+60000000;
    int64_t announcement=0;
    out("USB pairing armed for 60 seconds.\r\n");
    while(esp_timer_get_time()<deadline&&!valid){
        auto now=esp_timer_get_time();
        if(now-announcement>=1000000){
            announcement=now;printf("VEGA-USB-READY-1\n");fflush(stdout);
        }
        unsigned char c=0;
        if(uart_read_bytes(port,&c,1,pdMS_TO_TICKS(50))!=1)continue;
        if(c=='\r')continue;
        if(c=='\n'){
            line[used]=0;
            if(!overflow&&used==68&&!memcmp(line,"VP1 ",4)&&unhex(next.credential,line+4,32))valid=true;
            wipe(line,sizeof line);used=0;overflow=false;
        }else if(used+1<sizeof line&&!overflow)line[used++]=char(c);
        else overflow=true;
    }
    wipe(line,sizeof line);
    uart_flush_input(port);
    if(install)uart_driver_delete(port);
    bool saved=false;
    if(valid){
        next.version=1;next.enabled=1;
        if(save_pairing(next)){
            stop();pairing=next;saved=true;
            start_listener(out);
        }
    }
    wipe(&next,sizeof next);
    printf(saved?"VEGA-USB-SAVED-1\n":"VEGA-USB-FAILED-1\n");fflush(stdout);
    out(saved?"USB pairing saved.\r\n":"USB pairing not changed.\r\n");
    return saved;
}
void show_pairing_key(VegaOutput out){
    char text[65];hex(text,pairing.credential,sizeof pairing.credential);
    out("Pairing key (physical console only):\r\n");out(text);out("\r\n");wipe(text,sizeof text);
}
}
void remote_boot(){
    nvs_handle_t h;if(nvs_open("vega_remote",NVS_READONLY,&h)!=ESP_OK)return;
    size_t len=sizeof pairing;auto e=nvs_get_blob(h,"pair",&pairing,&len);nvs_close(h);
    if(e!=ESP_OK||len!=sizeof pairing||pairing.version!=1||pairing.enabled>1||!pairing.ssid[0])wipe(&pairing,sizeof pairing);
}
bool remote_command(const char* line,VegaOutput out){
    if(strcmp(line,"REMOTE")&&strncmp(line,"REMOTE ",7))return false;
    if(!strcmp(line,"REMOTE")){
        out(listener>=0?"Remote TLS on.\r\n":pairing.version==1?"Remote paired, listener off.\r\n":"Remote unpaired.\r\n");
        const auto heap=vega::memory_stats();
        char message[96];
        snprintf(message,sizeof message,"Internal heap: %zu bytes free; TLS startup requires 12288.\r\n",heap.internal_free);
        out(message);
        out("REMOTE USB | PAIR | ON | OFF | KEY | FORGET\r\n");return true;
    }
    if(!strcmp(line,"REMOTE OFF")){
        stop();
        if(pairing.version==1){pairing.enabled=0;if(!save_pairing(pairing))out("Could not persist disabled state.\r\n");}
        out("Remote off. Pairing retained.\r\n");return true;
    }
    if(!strcmp(line,"REMOTE FORGET")){
        stop();wipe(&pairing,sizeof pairing);
        out(erase_pairing()?"Pairing revoked.\r\n":"Pairing erase failed; check NVS before reboot.\r\n");return true;
    }
    if(!strcmp(line,"REMOTE KEY")){
        if(pairing.version==1)show_pairing_key(out);else out("Not paired. Use REMOTE PAIR.\r\n");return true;
    }
    if(!strcmp(line,"REMOTE USB")){usb_pair(out);return true;}
    if(!strcmp(line,"REMOTE PAIR")){
        Pairing next{};uint32_t ip=0,netmask=0;
        if(!wifi_remote_address(ip,netmask,next.ssid)){out("Pair on a trusted WPA2/WPA3 network.\r\n");return true;}
        next.version=1;next.enabled=1;esp_fill_random(next.credential,sizeof next.credential);
        if(!save_pairing(next)){wipe(&next,sizeof next);out("Pairing not saved.\r\n");return true;}
        stop();pairing=next;wipe(&next,sizeof next);show_pairing_key(out);start_listener(out);return true;
    }
    if(!strcmp(line,"REMOTE ON")){
        if(pairing.version!=1){out("Use REMOTE PAIR once to create a persistent key.\r\n");return true;}
        uint32_t ip=0,netmask=0;uint8_t ssid[32]{};
        if(!wifi_remote_address(ip,netmask,ssid)||memcmp(ssid,pairing.ssid,32)){out("Connect to the paired network first.\r\n");return true;}
        if(!pairing.enabled){pairing.enabled=1;if(!save_pairing(pairing)){pairing.enabled=0;out("Could not save enabled state.\r\n");return true;}}
        start_listener(out);return true;
    }
    out("REMOTE USB | PAIR | ON | OFF | KEY | FORGET\r\n");return true;
}
void remote_poll(){
    auto now=esp_timer_get_time();
    if(listener<0){
        if(!remote_job&&pairing.version==1&&pairing.enabled&&now-last_retry>=5000000){last_retry=now;start_listener(quiet);}
        return;
    }
    if(now-last_address_check>=1000000){
        last_address_check=now;uint32_t ip=0,netmask=0;uint8_t ssid[32]{};
        if(!wifi_remote_address(ip,netmask,ssid)||ip!=bound_ip||netmask!=mask||memcmp(ssid,pairing.ssid,32)){stop();return;}
    }
    if(peer>=0&&((!authenticated&&now-last_input>=10000000)||(file_fd>=0&&now-last_input>=30000000)||(!active&&file_fd<0&&now-last_input>=300000000))){
        ESP_LOGW("vega-remote","session expired");disconnect();
    }
    if(peer<0){
        if(remote_job)return; // never leak a prior job to a newly accepted connection

        sockaddr_in from{};socklen_t len=sizeof from;
        int fd=accept(listener,reinterpret_cast<sockaddr*>(&from),&len);
        if(fd<0)return;
        if((from.sin_addr.s_addr&mask)!=(bound_ip&mask)||!nonblocking(fd)){close(fd);return;}
        int keep=1;
        setsockopt(fd,SOL_SOCKET,SO_KEEPALIVE,&keep,sizeof keep);
#if defined(TCP_KEEPIDLE) && defined(TCP_KEEPINTVL) && defined(TCP_KEEPCNT)
        int idle=30,interval=10,count=3;
        setsockopt(fd,IPPROTO_TCP,TCP_KEEPIDLE,&idle,sizeof idle);
        setsockopt(fd,IPPROTO_TCP,TCP_KEEPINTVL,&interval,sizeof interval);
        setsockopt(fd,IPPROTO_TCP,TCP_KEEPCNT,&count,sizeof count);
#endif
        peer=fd;last_input=now;
        if(!tls_accept(peer)){disconnect();return;}
    }
    if(!tls_ready){
        int rc=tls_handshake();
        if(rc==0)return;
        if(rc<0){disconnect();return;}
        tls_ready=true;last_input=now;
        unsigned char random[16];esp_fill_random(random,sizeof random);hex(nonce,random,sizeof random);
        char greeting[48];snprintf(greeting,sizeof greeting,"VEGA1 %s\n",nonce);
        if(!send_text(greeting))return;
    }
#ifdef VEGA_DIAGNOSTIC
    if(vnc_active){last_input=now;if(!vega::vnc_poll())disconnect();return;}
#endif
    if(!drain_transfer_reply())return;
    flush();
    // Limit work per tick, including an attacker sending a continuous stream.
    for(unsigned i=0;i<384&&peer>=0;++i){
        unsigned char c=0;int n=tls_read(&c,1);
        if(n==0)break;
        if(n<0){disconnect();break;}
        if(c=='\n'){receive_line();used=0;if(reply_size)break;
#ifdef VEGA_DIAGNOSTIC
            if(vnc_active)break;
#endif
        }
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

void remote_storage_ready(bool ready){storage_ready=ready;}
bool remote_transfer_busy(){return file_fd>=0||reply_size!=0;}
