// SPDX-License-Identifier: GPL-3.0-only
#include "video_profile.hpp"
#include "console_theme.hpp"
#include "soundgen.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstring>

namespace {
using C = fabgl::Color;
void rect(fabgl::Canvas& cv,int x,int y,int w,int h,C c) {
    cv.setBrushColor(c);
    cv.fillRectangle(x,y,x+w-1,y+h-1);
}
void centered(fabgl::Canvas& cv,int y,const char* s,C c) {
    cv.setPenColor(c);
    cv.drawText((cv.getWidth()-int(std::strlen(s))*8)/2,y,s);
}
// Small original pixel-art badger, sized for the 16-color VGA display.
constexpr const char* badger[] = {
    "  WW        WW  ",
    " WWWW      WWWW ",
    " WWWWWWWWWWWWWW ",
    "WWKKKWWWWWWKKKWW",
    "WKKKKKWWWWKKKKKW",
    "WKKWKKWWWWKKWKKW",
    "WKKKKKWWWWKKKKKW",
    " WWKKWWWWWWKKWW ",
    "  WWWWWKKWWWWW  ",
    "   WWWKKKKWWW   ",
    "    WWWWWWWW    ",
    "      WWWW      "
};
constexpr unsigned char wordmark[][7] = {
    {17,17,17,17,17,10,4}, // V
    {31,16,16,30,16,16,31}, // E
    {14,17,16,23,17,17,14}, // G
    {14,17,17,31,17,17,17}, // A
    {1,2,2,4,8,8,16}, // /
    {14,17,17,17,17,17,14}, // O
    {15,16,16,14,1,1,30} // S
};
}
void show_splash(vega::Display& display,bool sd_ok) {
    fabgl::Canvas cv(&display);
    int w=cv.getWidth(),h=cv.getHeight();
    cv.setBrushColor(C::Black);cv.clear();
    cv.selectFont(&fabgl::FONT_8x16);
    if(w<480||h<360) {
        centered(cv,h/2-22,"VEGA/OS",C::BrightWhite);
        centered(cv,h/2,"Honey Badger Universe LLC",C::BrightYellow);
        cv.waitCompletion(false);return;
    }
    cv.setPenColor(C::Cyan);cv.drawRectangle(16,16,w-17,h-17);
    cv.setPenColor(C::Blue);cv.drawRectangle(20,20,w-21,h-21);
    const int x=w/2-64,y=h/2-155;
    rect(cv,x-8,y-8,144,112,C::Cyan);
    rect(cv,x-5,y-5,138,106,C::Blue);
    for(int r=0;r<12;++r) for(int c=0;c<16;++c) {
        char p=badger[r][c];
        if(p!=' ') rect(cv,x+c*8,y+r*8,8,8,p=='W'?C::BrightWhite:C::Black);
    }
    const int scale=6, width=41*scale;
    int left=(w-width)/2, top=h/2-35;
    for(int i=0;i<7;++i) for(int r=0;r<7;++r) for(int c=0;c<5;++c)
        if(wordmark[i][r]&(1<<(4-c))) {
            rect(cv,left+(i*6+c)*scale+3,top+r*scale+3,scale,scale,C::Blue);
            rect(cv,left+(i*6+c)*scale,top+r*scale,scale,scale,C::BrightWhite);
        }
    centered(cv,h/2+30,"HONEY BADGER UNIVERSE LLC",C::BrightYellow);
    #ifdef VEGA_DIAGNOSTIC
    centered(cv,h/2+56,"VEGA II - DIAGNOSTIC LAB",C::BrightYellow);
#else
    centered(cv,h/2+56,"Personal computing, rediscovered.",C::BrightWhite);
#endif
    centered(cv,h/2+94,"0.1.0-next   |   ESP32   |   VGA",C::Cyan);
    centered(cv,h/2+124,sd_ok?"SYSTEM CARD READY":"INTERNAL BOOT",C::BrightGreen);
    cv.waitCompletion(false);
}


// Draw into reserved terminal rows after the terminal has finished clearing.
// This is a boot banner, not a pinned status bar: normal terminal scrolling
// and full-screen applications may replace it.
void show_boot_header(vega::Display& display, fabgl::Terminal& term) {
    fabgl::Canvas cv(&display);
    term.enableCursor(false);
    theme_clear(term,false);
    const int rows=term.getRows();
    const int height=cv.getHeight(), width=cv.getWidth();
    if(rows<10||height<160||width<400) {
        term.write("HONEY BADGER UNIVERSE LLC\r\nVega/OS 0.1.0-next\r\n");
        term.enableCursor(true);
        return;
    }
    constexpr int header_height=64;
    const int row_height=height/rows;
    const int reserve=(header_height+row_height-1)/row_height+1;
    for(int i=0;i<reserve;++i)term.write("\r\n");
    term.flush(false);
    cv.selectFont(&fabgl::FONT_8x16);
    rect(cv,0,0,width,64,C::Black);
    rect(cv,8,6,56,44,C::Cyan);
    rect(cv,10,8,52,40,C::Blue);
    for(int r=0;r<12;++r)for(int c=0;c<16;++c){
        char p=badger[r][c];
        if(p!=' ')rect(cv,12+c*3,10+r*3,3,3,p=='W'?C::BrightWhite:C::Black);
    }
    for(int i=0;i<7;++i)for(int r=0;r<7;++r)for(int c=0;c<5;++c)
        if(wordmark[i][r]&(1<<(4-c))){
            rect(cv,80+(i*6+c)*3+1,9+r*3+1,3,3,C::Blue);
            rect(cv,80+(i*6+c)*3,9+r*3,3,3,C::BrightWhite);
        }
    cv.setBrushColor(C::Black);
    cv.setPenColor(C::BrightYellow);
    cv.drawText(80,34,"HONEY BADGER UNIVERSE LLC");
    if(width>=600){
        cv.setPenColor(C::Cyan);
#ifdef VEGA_DIAGNOSTIC
        cv.drawText(width-112,12,"VEGA II LAB");
#else
        cv.drawText(width-112,12,"0.1.0-next");
#endif
        cv.drawText(width-112,32,"ESP32 / VGA");
    }
    cv.setPenColor(C::Cyan);
    cv.drawRectangle(8,57,width-9,58);
    cv.waitCompletion(false);
    theme_restore(term);
    term.enableCursor(true);
    ESP_LOGI("vega","Compact boot header drawn");
}

void play_startup_chime() {
    // Original three-tone rising chord with a soft stepped decay.
    // VGA32 uses the onboard DAC on GPIO25; no external pin changes.
    const size_t before=heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    {
        fabgl::SoundGenerator sound;
        sound.setVolume(40);
        sound.playSound(fabgl::SineWaveformGenerator(),330,660,55);
        vTaskDelay(pdMS_TO_TICKS(65));
        sound.playSound(fabgl::SineWaveformGenerator(),494,595,44);
        vTaskDelay(pdMS_TO_TICKS(65));
        sound.playSound(fabgl::SineWaveformGenerator(),660,530,36);
        for(int volume=40;volume>0;volume-=5) {
            sound.setVolume(volume);
            vTaskDelay(pdMS_TO_TICKS(65));
        }
        sound.play(false);
        sound.clear();
    }
    ESP_LOGI("vega-audio","Startup chime sequence completed; internal heap before=%zu after=%zu",
             before,heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
}
