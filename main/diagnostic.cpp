// SPDX-License-Identifier: GPL-3.0-only
#include "diagnostic.hpp"
#include "memory.hpp"
#include "psram_lab.hpp"
#include "esp_chip_info.h"
#include "esp_system.h"
#include "esp_flash.h"
#include "esp_mac.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "esp_random.h"
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

namespace {
void report(bool sd, VegaOutput out) {
    esp_chip_info_t chip{};
    esp_chip_info(&chip);
    uint32_t flash=0;
    auto flash_ok=esp_flash_get_size(nullptr,&flash)==ESP_OK;
    uint8_t mac[6]{};
    auto mac_ok=esp_read_mac(mac,ESP_MAC_WIFI_STA)==ESP_OK;
    char b[160];
    out("VEGA II | Diagnostic and prototyping profile\r\n");
    snprintf(b,sizeof b,"Chip revision: %u; cores: %u; flash: %lu bytes%s\r\n",
             unsigned(chip.revision),unsigned(chip.cores),static_cast<unsigned long>(flash),flash_ok?"":" (unverified)");
    out(b);
    if(mac_ok){
        snprintf(b,sizeof b,"Station MAC: %02X:%02X:%02X:%02X:%02X:%02X\r\n",
                 unsigned(mac[0]),unsigned(mac[1]),unsigned(mac[2]),unsigned(mac[3]),unsigned(mac[4]),unsigned(mac[5]));
        out(b);
    } else out("Station MAC unavailable.\r\n");
    snprintf(b,sizeof b,"Reset reason (ESP-IDF): %d; uptime: %lld s\r\n",
             int(esp_reset_reason()),static_cast<long long>(esp_timer_get_time()/1000000));
    out(b);
    vega::memory_report(out);
    psram_report(out);
    himem_report(out);
    out(sd?"SD mount: ready\r\n":"SD mount: unavailable\r\n");
    wifi_status(out);
}
unsigned char pattern(unsigned i){return static_cast<unsigned char>((i*29u)^(i>>3)^0xA5u);}
void sd_test(bool sd,VegaOutput out){
    if(!sd){out("SD TEST: SKIP (not mounted)\r\n");return;}
    char path[48]{};
    int fd=-1;
    for(unsigned n=0;n<8;++n){
        snprintf(path,sizeof path,"/sd/VEGA/DATA/DG%06lX.TMP",static_cast<unsigned long>(esp_random()&0xffffffu));
        fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0600);
        if(fd>=0||errno!=EEXIST)break;
    }
    if(fd<0){out("SD TEST: FAIL (cannot create new test file)\r\n");return;}
    unsigned char buf[128];
    bool ok=true;
    for(unsigned off=0;off<4096&&ok;off+=sizeof buf){
        for(unsigned i=0;i<sizeof buf;++i)buf[i]=pattern(off+i);
        ok=write(fd,buf,sizeof buf)==sizeof buf;
    }
    if(close(fd))ok=false;
    if(ok){
        fd=open(path,O_RDONLY);
        if(fd<0)ok=false;
        else {
            for(unsigned off=0;off<4096&&ok;off+=sizeof buf){
                if(read(fd,buf,sizeof buf)!=sizeof buf){ok=false;break;}
                for(unsigned i=0;i<sizeof buf;++i)if(buf[i]!=pattern(off+i)){ok=false;break;}
            }
            if(ok&&read(fd,buf,1)!=0)ok=false;
            if(close(fd))ok=false;
        }
    }
    bool removed=unlink(path)==0;
    out(ok?"SD TEST: PASS (4096 bytes verified)\r\n":"SD TEST: FAIL (write/read mismatch or I/O error)\r\n");
    if(!removed){out("Test-file cleanup failed: ");out(path);out("\r\n");}
    else out("Temporary test file removed.\r\n");
}
}
bool diagnostic_command(const char* line,bool sd,bool remote,VegaOutput out){
    if(strcmp(line,"DIAG")&&strncmp(line,"DIAG ",5))return false;
    if(!strcmp(line,"DIAG")||!strcmp(line,"DIAG STATUS")){report(sd,out);return true;}
    if(remote){out("Diagnostic stress tests require the physical console.\r\n");return true;}
    if(!strcmp(line,"DIAG RAM")){psram_test(out);himem_test(out);return true;}
    if(!strcmp(line,"DIAG MAPPED")){psram_test(out);return true;}
    if(!strcmp(line,"DIAG BANKED")){himem_test(out);return true;}
    if(!strcmp(line,"DIAG HEAP")){
        out(heap_caps_check_integrity_all(false)?"HEAP CHECK: PASS\r\n":"HEAP CHECK: FAIL\r\n");return true;
    }
    if(!strcmp(line,"DIAG SD")){sd_test(sd,out);return true;}
    out("DIAG STATUS | RAM | MAPPED | BANKED | HEAP | SD\r\n");
    out("For VGA/keyboard/audio: use HEADER, type HELP, then CHIME.\r\n");
    return true;
}
