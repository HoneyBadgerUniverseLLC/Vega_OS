cmake_minimum_required(VERSION 3.22)
option(VEGA_DIAGNOSTIC "Vega II diagnostic firmware profile" OFF)
set(VEGA_VIDEO_PROFILE "classic" CACHE STRING "classic, productivity, professional, monochrome")
set_property(CACHE VEGA_VIDEO_PROFILE PROPERTY STRINGS classic productivity professional monochrome)
if(NOT VEGA_VIDEO_PROFILE MATCHES "^(classic|productivity|professional|monochrome)$")
    message(FATAL_ERROR "Unknown VEGA_VIDEO_PROFILE: ${VEGA_VIDEO_PROFILE}")
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(vega_os)

# ESP-IDF 6.1 uses C++26; the ESP32 rev1 PSRAM workaround makes the
# SDK spinlock count volatile. Preserve the workaround and all other
# warning-as-error checks while permitting its deprecated ++/-- syntax.
if(CONFIG_SPIRAM_CACHE_WORKAROUND)
    idf_build_set_property(CXX_COMPILE_OPTIONS "-Wno-error=volatile" APPEND)
endif()
