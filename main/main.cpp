// SPDX-License-Identifier: GPL-3.0-only
#include "fabgl.h"
#include "storage.hpp"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_chip_info.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
#include <cstring>
#include <dirent.h>

static fabgl::VGA16Controller display;
static fabgl::Terminal term;
static fabgl::PS2Controller ps2;
static bool sd_ok=false;
void run_tesseragrid(fabgl::VGA16Controller&,fabgl::Terminal&);
static void out(const char* s) { term.write(s); }
static void print_info() {
    char buf[160];
    snprintf(buf,sizeof(buf),"Free internal RAM: %zu bytes\r\nFree DMA RAM: %zu bytes\r\nFree PSRAM: %zu bytes\r\n",
        heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
        heap_caps_get_free_size(MALLOC_CAP_DMA),
        heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    out(buf);
    out(sd_ok?"SD: mounted\r\n":"SD: unavailable\r\n");
}
static void list_files() {
    if(!sd_ok) { out("SD unavailable\r\n"); return; }
    DIR* d=opendir("/sd/VEGA");
    if(!d) { out("Cannot open /VEGA\r\n"); return; }
    while(auto* e=readdir(d)) {
        for(const unsigned char* p=(const unsigned char*)e->d_name;*p;++p)
            term.write(char(*p>=32&&*p<=126?*p:'?'));
        out("\r\n");
    }
    closedir(d);
}
static void show_file(const char* path) {
    if(!sd_ok) { out("SD unavailable\r\n"); return; }
    FILE* f=fopen(path,"r");
    if(!f) { out("File unavailable\r\n"); return; }
    for(unsigned i=0;i<2048;++i) {
        int c=fgetc(f);
        if(c==EOF) break;
        if(c=='\n') out("\r\n");
        else if(c>=32&&c<=126) term.write(char(c));
    }
    fclose(f);
    out("\r\n");
}
static void execute(char* line) {
    for(char* p=line;*p;++p) if(*p>='a'&&*p<='z') *p-=32;
    if(!strcmp(line,"HELP")) out("HELP  VER  MEM  DIR  BOOT  HELLO  CLS  REBOOT  TESSERA\r\n");
    else if(!strcmp(line,"VER")) out("Vega/OS 0.1.0-dev | ESP32 | Honey Badger Universe\r\n");
    else if(!strcmp(line,"MEM")) print_info();
    else if(!strcmp(line,"DIR")) list_files();
    else if(!strcmp(line,"BOOT")) show_file("/sd/VEGA/SYSTEM/BOOT.TXT");
    else if(!strcmp(line,"HELLO")) show_file("/sd/VEGA/BASIC/HELLO.BAS");
    else if(!strcmp(line,"TESSERA")||!strcmp(line,"TESSERAGRID")) run_tesseragrid(display,term);
    else if(!strcmp(line,"CLS")) out("\x1b[2J\x1b[H");
    else if(!strcmp(line,"REBOOT")) esp_restart();
    else if(*line) out("Unknown command. Type HELP.\r\n");
}
extern "C" void app_main() {
    esp_chip_info_t chip{};
    esp_chip_info(&chip);
    ESP_LOGI("vega","Vega/OS lab 0.1; cores=%d revision=%d",chip.cores,chip.revision);
    char banner[64]{};
    sd_ok=mount_system_card();
    bool banner_ok=sd_ok&&read_boot_banner(banner,sizeof(banner));
    ps2.begin(fabgl::PS2Preset::KeyboardPort0);
    display.begin();
    display.setResolution(VGA_640x480_60Hz);
    term.begin(&display);
    term.connectLocally();
    term.enableCursor(true);
    out("\x1b[40;92m\x1b[2J\x1b[H");
    out("HONEY BADGER UNIVERSE\r\nVega/OS 0.1.0-dev\r\n");
    out(banner_ok?banner:"Internal boot");
    out("\r\n");
    print_info();
    out("Type HELP for commands.\r\n\r\nVega> ");
    char line[81]{};
    unsigned n=0;
    bool overflow=false;
    while(true) {
        if(term.available()) {
            int c=term.read();
            if(c==13||c==10) {
                out("\r\n");
                if(overflow) out("Command too long.\r\n");
                else { line[n]=0; execute(line); }
                n=0; overflow=false;
                out("Vega> ");
            } else if(c==8||c==127) {
                if(n&&!overflow) { --n; out("\b\x1b[K"); }
            } else if(c>=32&&c<=126) {
                if(n<sizeof(line)-1&&!overflow) { line[n++]=char(c); term.write(char(c)); }
                else overflow=true;
            }
        } else vTaskDelay(pdMS_TO_TICKS(10));
    }
}
