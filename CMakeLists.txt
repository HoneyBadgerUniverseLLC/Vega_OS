cmake_minimum_required(VERSION 3.22)
option(VEGA_DIAGNOSTIC "Vega II diagnostic firmware profile" OFF)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(vega_os)

# ESP-IDF 6.1 uses C++26; the ESP32 rev1 PSRAM workaround makes the
# SDK spinlock count volatile. Preserve the workaround and all other
# warning-as-error checks while permitting its deprecated ++/-- syntax.
if(CONFIG_SPIRAM_CACHE_WORKAROUND)
    idf_build_set_property(CXX_COMPILE_OPTIONS "-Wno-error=volatile" APPEND)
endif()
