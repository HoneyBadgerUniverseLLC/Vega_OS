#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Adapt FabGL 2.0.0 DAC low-level calls to ESP-IDF 6.1."""
from pathlib import Path
p=Path("managed_components/fdivitto__fabgl/src/fabutils.cpp")
s=p.read_text()
pairs=[
("dac_ll_pad_set_data_source(DAC_CHAN_0, DAC_DATA_SOURCE_DMA);\n  dac_ll_pad_set_data_source(DAC_CHAN_1, DAC_DATA_SOURCE_DMA);\n  dac_ll_dma_clk_inv(true);","dac_ll_digi_enable_dma(true);"),
("dac_ll_pad_set_data_source(DAC_CHAN_0, DAC_DATA_SOURCE_DIRECT);\n  dac_ll_pad_set_data_source(DAC_CHAN_1, DAC_DATA_SOURCE_DIRECT);\n  dac_ll_dma_clk_inv(false);","dac_ll_digi_enable_dma(false);"),
("dac_ll_pad_power_on(chan);","dac_ll_power_on(chan);"),
("dac_ll_sync_by_adc(false);","dac_ll_rtc_sync_by_adc(false);"),
("dac_ll_pad_power_down(chan);","dac_ll_power_down(chan);"),
]
for old,new in pairs:
    if old in s: s=s.replace(old,new)
    elif new not in s: raise SystemExit("Unexpected FabGL source: "+old)
p.write_text(s)
