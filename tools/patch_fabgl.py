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

# FabGL2 shares paint state across all canvases on one display controller.
# Direct graphics can change it without updating Terminal's emulation state.
p=Path("managed_components/fdivitto__fabgl/src/terminal.cpp")
s=p.read_text()
terminal_pairs=[
("    case FABGLEXTX_CLEAR:\n      extGetByteParam(); // FABGLEXT_ENDCODE\n      syncDisplayController();\n      erase(1, 1, m_columns, m_rows, ASCII_SPC, false, false);", "    case FABGLEXTX_CLEAR:\n      extGetByteParam(); // FABGLEXT_ENDCODE\n      syncDisplayController();\n      int_clear();"),
("    if (c == ASCII_SPC && !selective) {\n      int charWidth", "    if (c == ASCII_SPC && !selective) {\n      m_canvas->setBrushColor(m_emuState.backgroundColor);\n      int charWidth"),
("  if (m_bitmappedDisplayController && isActive())\n    m_canvas->clear();\n  clearMap(m_glyphsBuffer.map);", "  if (m_bitmappedDisplayController && isActive()) {\n    m_canvas->setBrushColor(m_emuState.backgroundColor);\n    m_canvas->clear();\n  }\n  clearMap(m_glyphsBuffer.map);"),
("    if (newForegroundColor != m_emuState.foregroundColor)\n      m_canvas->setPenColor(newForegroundColor);\n\n    int x =", "    m_canvas->setPenColor(newForegroundColor);\n    m_canvas->setBrushColor(m_emuState.backgroundColor);\n\n    int x ="),
("    // scroll down using canvas\n    if", "    // scroll down using canvas\n    m_canvas->setBrushColor(m_emuState.backgroundColor);\n    if"),
("    // scroll up using canvas\n    if", "    // scroll up using canvas\n    m_canvas->setBrushColor(m_emuState.backgroundColor);\n    if"),
]
for old,new in terminal_pairs:
    if s.count(old)==1: s=s.replace(old,new)
    elif s.count(new)!=1: raise SystemExit("Unexpected FabGL terminal source: "+old)
p.write_text(s)
