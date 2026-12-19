// SPDX-License-Identifier: GPL-3.0-only
#include "network.hpp"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "memory.hpp"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
#include <cstring>

namespace {
esp_netif_t* sta=nullptr;
bool initialized=false,started=false;
bool reconnect=false;
TickType_t last_attempt=0;
struct SavedWifi { uint8_t version; uint8_t enabled; wifi_config_t config; };
bool load(SavedWifi& saved) {
    nvs_handle_t h; if(nvs_open("vega_wifi",NVS_READONLY,&h)!=ESP_OK)return false;
    size_t size=sizeof saved; auto e=nvs_get_blob(h,"station",&saved,&size);nvs_close(h);
    return e==ESP_OK&&size==sizeof saved&&saved.version==1&&saved.config.sta.ssid[0];
}
bool save(const SavedWifi& saved) {
    nvs_handle_t h;if(nvs_open("vega_wifi",NVS_READWRITE,&h)!=ESP_OK)return false;
    auto e=nvs_set_blob(h,"station",&saved,sizeof saved);if(e==ESP_OK)e=nvs_commit(h);nvs_close(h);return e==ESP_OK;
}
void stop_radio(VegaOutput out);
void quiet(const char*) {}


void report(VegaOutput out,const char* what,esp_err_t e) {
    char b[128];snprintf(b,sizeof b,"%s: %s\r\n",what,esp_err_to_name(e));out(b);
}
void ssid_text(char* dst,const uint8_t* src) {
    unsigned i=0;for(;i<32&&src[i];++i)dst[i]=(src[i]>=32&&src[i]<=126)?char(src[i]):'?';dst[i]=0;
}
void memory(VegaOutput out) {vega::memory_report(out);}
void wipe(void* v,size_t n) {volatile unsigned char* p=static_cast<volatile unsigned char*>(v);while(n--)*p++=0;}
bool hexkey(const char* s) {for(;*s;++s)if(!((*s>='0'&&*s<='9')||(*s>='a'&&*s<='f')||(*s>='A'&&*s<='F')))return false;return true;}
bool on(VegaOutput out) {
    if(started)return true;
    // Experimental low-memory station profile. Budget for DMA buffers,
    // driver tasks and a safety margin; actual driver errors are authoritative.
    const auto budget=vega::memory_stats();
    if(!vega::wifi_budget_ok(budget)){
        out("Low heap; Wi-Fi not started (48K internal, 32K DMA, 4K DMA block required).\r\n");
        memory(out);return false;
    }
    vega::memory_log("before Wi-Fi init");
    auto e=nvs_flash_init();if(e!=ESP_OK){report(out,"NVS (not erased)",e);return false;}
    e=esp_netif_init();if(e!=ESP_OK&&e!=ESP_ERR_INVALID_STATE){report(out,"netif",e);return false;}
    e=esp_event_loop_create_default();if(e!=ESP_OK&&e!=ESP_ERR_INVALID_STATE){report(out,"events",e);return false;}
    if(!sta)sta=esp_netif_create_default_wifi_sta();
    if(!sta){out("Station allocation failed.\r\n");return false;}
    e=esp_netif_set_hostname(sta,"vega");
    if(e!=ESP_OK)report(out,"Hostname",e);
    if(!initialized){
        wifi_init_config_t cfg=WIFI_INIT_CONFIG_DEFAULT();cfg.nvs_enable=0;
        e=esp_wifi_init(&cfg);if(e!=ESP_OK){report(out,"Wi-Fi init",e);stop_radio(out);return false;}initialized=true;
    }
    e=esp_wifi_set_storage(WIFI_STORAGE_RAM);
    if(e==ESP_OK)e=esp_wifi_set_mode(WIFI_MODE_STA);
    if(e==ESP_OK)e=esp_wifi_start();
    if(e!=ESP_OK){report(out,"Wi-Fi start",e);stop_radio(out);return false;}
    started=true;
    vega::memory_log("Wi-Fi started");
    if(vega::memory_stats().internal_free<8192){
        out("Wi-Fi stopped: internal memory safety margin exhausted.\r\n");stop_radio(out);return false;
    }
    out("Wi-Fi on (station only).\r\n");memory(out);return true;
}
void stop_radio(VegaOutput out) {
    reconnect=false;
    if(started){
        esp_wifi_disconnect();
        auto e=esp_wifi_stop();if(e!=ESP_OK){report(out,"Wi-Fi stop",e);return;}started=false;
    }
    if(initialized){
        auto e=esp_wifi_deinit();if(e!=ESP_OK){report(out,"Wi-Fi deinit",e);return;}initialized=false;
    }
    if(sta){esp_netif_destroy_default_wifi(sta);sta=nullptr;}
    out("Wi-Fi off.\r\n");vega::memory_log("Wi-Fi off");memory(out);
}
}
void wifi_off(VegaOutput out) {
    SavedWifi saved{};
    if(load(saved)){saved.enabled=0;if(!save(saved))out("Could not save disabled state.\r\n");}
    wipe(&saved,sizeof saved);stop_radio(out);
}
void wifi_forget(VegaOutput out) {
    stop_radio(out);nvs_handle_t h;
    auto e=nvs_open("vega_wifi",NVS_READWRITE,&h);
    if(e==ESP_OK){e=nvs_erase_key(h,"station");if(e==ESP_ERR_NVS_NOT_FOUND)e=ESP_OK;if(e==ESP_OK)e=nvs_commit(h);nvs_close(h);}
    out(e==ESP_OK?"Saved network removed.\r\n":"Could not remove saved network.\r\n");
}
static bool start_saved(VegaOutput out,SavedWifi& saved) {
    if(!on(out))return false;
    reconnect=false;esp_wifi_disconnect();
    auto e=esp_wifi_set_config(WIFI_IF_STA,&saved.config);
    if(e==ESP_OK)e=esp_wifi_connect();
    last_attempt=xTaskGetTickCount();reconnect=e==ESP_OK;
    if(e!=ESP_OK){report(out,"Connect",e);return false;}
    return true;
}
void wifi_boot() {
    SavedWifi saved{};
    if(load(saved)&&saved.enabled){
        if(!start_saved(quiet,saved))ESP_LOGW("vega-wifi","Saved network startup failed");
    }
    wipe(&saved,sizeof saved);
}
void wifi_on(VegaOutput out) {
    SavedWifi saved{};
    if(load(saved)){
        saved.enabled=1;
        if(!save(saved))out("Could not persist enabled state.\r\n");
        if(start_saved(out,saved))out("Connecting to saved network.\r\n");
    }else if(on(out))out("No saved network; use WIFI CONNECT.\r\n");
    wipe(&saved,sizeof saved);
}
void wifi_poll() {
    if(!started||!reconnect)return;
    auto now=xTaskGetTickCount();
    if(now-last_attempt<pdMS_TO_TICKS(15000))return;
    last_attempt=now;wifi_ap_record_t ap{};
    if(esp_wifi_sta_get_ap_info(&ap)!=ESP_OK)esp_wifi_connect();
}
void wifi_status(VegaOutput out) {
    if(!started){out("Wi-Fi off.\r\n");return;}
    wifi_ap_record_t ap{};
    if(esp_wifi_sta_get_ap_info(&ap)!=ESP_OK){out("Wi-Fi on; not associated.\r\n");return;}
    char ssid[33],b[128];ssid_text(ssid,ap.ssid);
    snprintf(b,sizeof b,"SSID: %s  RSSI: %d dBm  Channel: %u\r\n",ssid,int(ap.rssi),unsigned(ap.primary));out(b);
    esp_netif_ip_info_t ip{};
    if(sta&&esp_netif_get_ip_info(sta,&ip)==ESP_OK&&ip.ip.addr){
        snprintf(b,sizeof b,"IP: " IPSTR "  Gateway: " IPSTR "\r\n",IP2STR(&ip.ip),IP2STR(&ip.gw));out(b);
    }else out("Waiting for DHCP.\r\n");
}
void wifi_scan(VegaOutput out) {
    if(!on(out))return;
    out("Scanning 2.4 GHz networks...\r\n");
    wifi_scan_config_t cfg{};cfg.scan_type=WIFI_SCAN_TYPE_ACTIVE;
    auto e=esp_wifi_scan_start(&cfg,true);if(e!=ESP_OK){report(out,"Scan",e);return;}
    uint16_t total=0;
    e=esp_wifi_scan_get_ap_num(&total);if(e!=ESP_OK){esp_wifi_clear_ap_list();report(out,"Scan count",e);return;}
    uint16_t n=total<16?total:16;
    if(n){
        vega::AppBuffer storage(n*sizeof(wifi_ap_record_t));
        auto* records=static_cast<wifi_ap_record_t*>(storage.data());
        if(!records){esp_wifi_clear_ap_list();out("Scan record allocation failed.\r\n");return;}
        e=esp_wifi_scan_get_ap_records(&n,records);
        if(e!=ESP_OK){report(out,"Scan records",e);esp_wifi_clear_ap_list();return;}
        for(unsigned i=0;i<n;++i){
            char ssid[33],b[128];ssid_text(ssid,records[i].ssid);
            const char* sec=records[i].authmode==WIFI_AUTH_OPEN?"OPEN":records[i].authmode==WIFI_AUTH_WEP?"WEP":records[i].authmode==WIFI_AUTH_WPA2_PSK?"WPA2":"OTHER";
            snprintf(b,sizeof b,"%2u %-32s %4d dBm %s\r\n",i+1,ssid,int(records[i].rssi),sec);out(b);
        }

    }else esp_wifi_clear_ap_list();
    char b[80];snprintf(b,sizeof b,"%u found; up to 16 shown.\r\n",unsigned(total));out(b);
}
void wifi_connect(VegaOutput out,const char* ssid,const char* password,bool legacy) {
    size_t sl=strlen(ssid),pl=strlen(password);
    bool key=legacy?(pl==5||pl==13||((pl==10||pl==26)&&hexkey(password))):(pl>=8&&pl<=63)||(pl==64&&hexkey(password));
    if(!sl||sl>32||!key){out("Invalid SSID/key length or format.\r\n");return;}
    SavedWifi saved{};saved.version=1;saved.enabled=1;
    memcpy(saved.config.sta.ssid,ssid,sl);memcpy(saved.config.sta.password,password,pl);
    saved.config.sta.threshold.authmode=legacy?WIFI_AUTH_WEP:WIFI_AUTH_WPA2_PSK;
    saved.config.sta.scan_method=WIFI_ALL_CHANNEL_SCAN;
    if(start_saved(out,saved)){
        if(save(saved))out("Network saved; connecting in background.\r\n");
        else out("Connecting; could not save network.\r\n");
    }
    wipe(&saved,sizeof saved);
}

bool wifi_remote_address(uint32_t& ip,uint32_t& mask,uint8_t* ssid) {
    if(!started||!sta)return false;
    wifi_ap_record_t ap{};
    if(esp_wifi_sta_get_ap_info(&ap)!=ESP_OK)return false;
    if(ap.authmode!=WIFI_AUTH_WPA2_PSK&&ap.authmode!=WIFI_AUTH_WPA3_PSK&&ap.authmode!=WIFI_AUTH_WPA2_WPA3_PSK)return false;
    esp_netif_ip_info_t info{};
    if(esp_netif_get_ip_info(sta,&info)!=ESP_OK||!info.ip.addr||!info.netmask.addr)return false;
    ip=info.ip.addr;mask=info.netmask.addr;if(ssid)memcpy(ssid,ap.ssid,32);return true;
}
