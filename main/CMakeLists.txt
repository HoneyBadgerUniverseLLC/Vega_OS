idf_component_register(SRCS "main.cpp" "console_theme.cpp" "memory.cpp" "startup.cpp" "native_apps.cpp" "paint.cpp" "../src/app_core.cpp" "../src/unix_shell.cpp" "storage.cpp" "network.cpp" "net_tools.cpp" "burrows.cpp" "reversi_app.cpp" "../src/reversi.cpp" "remote.cpp" "remote_tls.cpp" "psram_lab.cpp" "tessera_vega.cpp" "../apps/tesseragrid/tessera_app.cpp" "../src/protocol.cpp" INCLUDE_DIRS "../include" "../apps/tesseragrid" REQUIRES spi_flash esp_hw_support mbedtls lwip esp_psram esp_wifi esp_netif esp_event nvs_flash esp_timer fabgl fatfs esp_driver_uart esp_driver_spi esp_driver_sdspi sdmmc)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)

if(VEGA_DIAGNOSTIC)
    target_sources(${COMPONENT_LIB} PRIVATE diagnostic.cpp)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE VEGA_DIAGNOSTIC=1)
endif()
