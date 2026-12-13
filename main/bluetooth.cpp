// SPDX-License-Identifier: GPL-3.0-only
#include "bluetooth.hpp"
#include "memory.hpp"
#include "sdkconfig.h"
#include <cstring>
#include <strings.h>
#include <cstdio>
#if CONFIG_BT_NIMBLE_ENABLED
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
#if CONFIG_BT_NIMBLE_ENABLED
    char b[100];snprintf(b,sizeof b,"BLE: %s | scan reports: %u\r\n",
      scanning?"scanning":ready?"ready":started?"initializing":"off",reports.load());out(b);
#else
    out("Bluetooth: not included in this build; use BLE lab profile.\r\n");
#endif
}
bool bluetooth_command(const char* line,VegaOutput out){
    if(strcasecmp(line,"BT")&&strncasecmp(line,"BT ",3))return false;
    if(!strcasecmp(line,"BT")||!strcasecmp(line,"BT STATUS")){bluetooth_status(out);return true;}
    if(!strcasecmp(line,"BT HELP")){out("BT STATUS | BT ON | BT SCAN | BT STOP\r\nBLE lab: passive discovery only; reboot releases Bluetooth memory.\r\n");return true;}
#if CONFIG_BT_NIMBLE_ENABLED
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
