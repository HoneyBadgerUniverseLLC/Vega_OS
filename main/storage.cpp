// SPDX-License-Identifier: GPL-3.0-only
#include "storage.hpp"
#include "driver/spi_common.h"
#include "driver/sdspi_host.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "esp_log.h"
#include <cstdio>

bool read_boot_banner(char* output, std::size_t capacity) {
    if(!output || capacity<2) return false;
    output[0]='\0';
    sdmmc_host_t host=SDSPI_HOST_DEFAULT();
    host.max_freq_khz=10000;
    spi_bus_config_t bus{};
    bus.mosi_io_num=12;
    bus.miso_io_num=2;
    bus.sclk_io_num=14;
    bus.quadwp_io_num=-1;
    bus.quadhd_io_num=-1;
    bus.max_transfer_sz=4096;
    esp_err_t err=spi_bus_initialize(static_cast<spi_host_device_t>(host.slot),&bus,SPI_DMA_CH_AUTO);
    if(err!=ESP_OK) { ESP_LOGW("vega-sd","SPI: %s",esp_err_to_name(err)); return false; }
    sdspi_device_config_t slot=SDSPI_DEVICE_CONFIG_DEFAULT();
    slot.gpio_cs=GPIO_NUM_13;
    slot.host_id=static_cast<spi_host_device_t>(host.slot);
    esp_vfs_fat_sdmmc_mount_config_t cfg{};
    cfg.format_if_mount_failed=false;
    cfg.max_files=2;
    sdmmc_card_t* card=nullptr;
    err=esp_vfs_fat_sdspi_mount("/sd",&host,&slot,&cfg,&card);
    if(err!=ESP_OK) {
        ESP_LOGW("vega-sd","Mount failed: %s",esp_err_to_name(err));
        spi_bus_free(slot.host_id);
        return false;
    }
    bool ok=false;
    FILE* f=std::fopen("/sd/VEGA/SYSTEM/BOOT.TXT","r");
    if(f) {
        ok=std::fgets(output,static_cast<int>(capacity),f)!=nullptr;
        std::fclose(f);
        for(char* p=output;*p;++p) {
            if(*p=='\n'||*p=='\r') { *p='\0'; break; }
            if(static_cast<unsigned char>(*p)<32||static_cast<unsigned char>(*p)>126) *p='?';
        }
        ok=ok&&output[0]!='\0';
    }
    esp_vfs_fat_sdcard_unmount("/sd",card);
    spi_bus_free(slot.host_id);
    ESP_LOGI("vega-sd","Boot banner: %s",ok?"read successfully":"not found");
    return ok;
}
