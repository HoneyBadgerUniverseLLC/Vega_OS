// SPDX-License-Identifier: GPL-3.0-only
#include "bluetooth.hpp"
#include "memory.hpp"
#include "sdkconfig.h"
#include <cstring>
#include <strings.h>
#include <cstdio>
#if CONFIG_BT_BLUEDROID_ENABLED && CONFIG_BT_CLASSIC_ENABLED && CONFIG_BT_BLE_ENABLED
#include <atomic>
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_bt_api.h"
#include "esp_gap_ble_api.h"
namespace {
std::atomic<unsigned> classic_reports{0},ble_reports{0};
std::atomic<bool> classic_scan{false},ble_scan{false},ble_pending{false};
bool started=false,failed=false;
void classic_event(esp_bt_gap_cb_event_t event,esp_bt_gap_cb_param_t* param){
    if(event==ESP_BT_GAP_DISC_RES_EVT)++classic_reports;
    if(event==ESP_BT_GAP_DISC_STATE_CHANGED_EVT&&param->disc_st_chg.state==ESP_BT_GAP_DISCOVERY_STOPPED)classic_scan=false;
}
void ble_event(esp_gap_ble_cb_event_t event,esp_ble_gap_cb_param_t* param){
    if(event==ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT){
        ble_pending=false;
        if(param->scan_param_cmpl.status!=ESP_BT_STATUS_SUCCESS||esp_ble_gap_start_scanning(5)!=ESP_OK)ble_scan=false;
    }else if(event==ESP_GAP_BLE_SCAN_START_COMPLETE_EVT){
        if(param->scan_start_cmpl.status!=ESP_BT_STATUS_SUCCESS)ble_scan=false;
    }else if(event==ESP_GAP_BLE_SCAN_RESULT_EVT){
        if(param->scan_rst.search_evt==ESP_GAP_SEARCH_INQ_RES_EVT)++ble_reports;
        if(param->scan_rst.search_evt==ESP_GAP_SEARCH_INQ_CMPL_EVT)ble_scan=false;
    }else if(event==ESP_GAP_BLE_SCAN_STOP_COMPLETE_EVT){
        if(param->scan_stop_cmpl.status==ESP_BT_STATUS_SUCCESS)ble_scan=false;
    }
}
}
#elif CONFIG_BT_NIMBLE_ENABLED
#include <atomic>
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_gap.h"
namespace {
std::atomic<bool> ready{false},scanning{false};
std::atomic<unsigned> reports{0};
bool started=false;
void synced(){ready=true;}
void reset(int){ready=false;scanning=false;}
void host_task(void*){nimble_port_run();nimble_port_freertos_deinit();}
int scan_event(ble_gap_event* event,void*){
    if(event->type==BLE_GAP_EVENT_DISC)++reports;
    if(event->type==BLE_GAP_EVENT_DISC_COMPLETE)scanning=false;
    return 0;
}
}
#endif
void bluetooth_status(VegaOutput out){
#if CONFIG_BT_BLUEDROID_ENABLED && CONFIG_BT_CLASSIC_ENABLED && CONFIG_BT_BLE_ENABLED
    char b[150];snprintf(b,sizeof b,"Bluetooth Classic + BLE: %s | Classic reports %u | BLE reports %u\r\n",failed?"failed; reboot required":classic_scan?"Classic inquiry":ble_scan?"BLE scan":started?"ready":"off",classic_reports.load(),ble_reports.load());out(b);
#elif CONFIG_BT_NIMBLE_ENABLED
    char b[100];snprintf(b,sizeof b,"BLE: %s | scan reports: %u\r\n",
      scanning?"scanning":ready?"ready":started?"initializing":"off",reports.load());out(b);
#else
    out("Bluetooth: not included; use dual-mode or BLE lab profile.\r\n");
#endif
}
bool bluetooth_command(const char* line,VegaOutput out){
    if(strcasecmp(line,"BT")&&strncasecmp(line,"BT ",3))return false;
    if(!strcasecmp(line,"BT")||!strcasecmp(line,"BT STATUS")){bluetooth_status(out);return true;}
    if(!strcasecmp(line,"BT HELP")){out("BT STATUS | BT ON | BT SCAN | BT STOP\r\nDual-mode lab: BT CLASSIC and BT BLE; BT SCAN is BLE. Discovery only; reboot releases Bluetooth memory.\r\n");return true;}
#if CONFIG_BT_BLUEDROID_ENABLED && CONFIG_BT_CLASSIC_ENABLED && CONFIG_BT_BLE_ENABLED
    if(!strcasecmp(line,"BT ON")){
        if(started||failed){bluetooth_status(out);return true;}
        auto m=vega::memory_stats();
        // Conservative provisional floor; do not compromise VGA or Wi-Fi.
        if(m.internal_free<120000||m.dma_free<48000||m.internal_largest<32768){out("Dual-mode Bluetooth refused: insufficient internal/DMA heap.\r\n");return true;}
        esp_bt_controller_config_t config=BT_CONTROLLER_INIT_CONFIG_DEFAULT();
        if(esp_bt_controller_init(&config)!=ESP_OK||esp_bt_controller_enable(ESP_BT_MODE_BTDM)!=ESP_OK||esp_bluedroid_init()!=ESP_OK||esp_bluedroid_enable()!=ESP_OK||esp_bt_gap_register_callback(classic_event)!=ESP_OK||esp_ble_gap_register_callback(ble_event)!=ESP_OK){failed=true;out("Bluetooth initialization failed; reboot before retry.\r\n");return true;}
        started=true;out("Bluetooth Classic and BLE initialized.\r\n");return true;
    }
    if(!strcasecmp(line,"BT CLASSIC")||!strcasecmp(line,"BT BLE")||!strcasecmp(line,"BT SCAN")){
        if(!started||classic_scan||ble_scan||ble_pending){out("Bluetooth off or discovery already active.\r\n");return true;}
        if(!strcasecmp(line,"BT CLASSIC")){
            classic_reports=0;classic_scan=true;
            if(esp_bt_gap_start_discovery(ESP_BT_INQ_MODE_GENERAL_INQUIRY,4,0)!=ESP_OK){classic_scan=false;out("Classic inquiry failed.\r\n");}
            else out("Classic inquiry started; use BT STATUS.\r\n");
        }else{
            esp_ble_scan_params_t params{};params.scan_type=BLE_SCAN_TYPE_PASSIVE;params.own_addr_type=BLE_ADDR_TYPE_PUBLIC;params.scan_filter_policy=BLE_SCAN_FILTER_ALLOW_ALL;params.scan_interval=0x50;params.scan_window=0x30;params.scan_duplicate=BLE_SCAN_DUPLICATE_ENABLE;
            ble_reports=0;ble_scan=true;ble_pending=true;
            if(esp_ble_gap_set_scan_params(&params)!=ESP_OK){ble_scan=false;ble_pending=false;out("BLE scan setup failed.\r\n");}
            else out("Passive BLE scan requested; use BT STATUS.\r\n");
        }
        return true;
    }
    if(!strcasecmp(line,"BT STOP")){
        if(ble_pending){out("BLE setup pending; retry shortly.\r\n");return true;}
        if(classic_scan&&esp_bt_gap_cancel_discovery()!=ESP_OK)out("Classic cancel failed.\r\n");
        else if(ble_scan&&esp_ble_gap_stop_scanning()!=ESP_OK)out("BLE cancel failed.\r\n");
        else out("Stop requested; use BT STATUS.\r\n");
        return true;
    }
#elif CONFIG_BT_NIMBLE_ENABLED
    if(!strcasecmp(line,"BT ON")){
        if(started){bluetooth_status(out);return true;}
        auto m=vega::memory_stats();
        // Provisional safety margin; do not trade display/network stability for BLE.
        if(m.internal_free<96000||m.dma_free<48000||m.internal_largest<16384){
            out("BLE refused: insufficient internal memory for lab safety margin.\r\n");return true;
        }
        if(nimble_port_init()!=ESP_OK){out("BLE initialization failed; reboot before retry.\r\n");return true;}
        started=true;ble_hs_cfg.sync_cb=synced;ble_hs_cfg.reset_cb=reset;
        nimble_port_freertos_init(host_task);
        out("BLE starting; use BT STATUS.\r\n");return true;
    }
    if(!strcasecmp(line,"BT SCAN")){
        if(!ready||scanning){out("BLE not ready or scan already active.\r\n");return true;}
        uint8_t addr_type=0;
        if(ble_hs_id_infer_auto(0,&addr_type)){out("BLE address unavailable.\r\n");return true;}
        ble_gap_disc_params params{};params.passive=1;params.filter_duplicates=1;
        reports=0;scanning=true;
        if(ble_gap_disc(addr_type,5000,&params,scan_event,nullptr)){
            scanning=false;out("BLE scan failed.\r\n");
        }else out("Passive BLE scan for five seconds; use BT STATUS.\r\n");
        return true;
    }
    if(!strcasecmp(line,"BT STOP")){
        if(scanning&&ble_gap_disc_cancel())out("BLE scan cancel failed.\r\n");
        else{scanning=false;out("BLE scan stopped; reboot releases stack memory.\r\n");}
        return true;
    }
#else
    out("Bluetooth not included in this build.\r\n");return true;
#endif
    out("Unknown BT command; type BT HELP.\r\n");return true;
}
