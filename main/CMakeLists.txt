idf_component_register(SRCS "main.cpp" "storage.cpp" "network.cpp" "psram_lab.cpp" "tessera_vega.cpp" "../apps/tesseragrid/tessera_app.cpp" "../src/protocol.cpp" INCLUDE_DIRS "../include" "../apps/tesseragrid" REQUIRES esp_psram esp_wifi esp_netif esp_event nvs_flash esp_timer fabgl fatfs esp_driver_spi esp_driver_sdspi sdmmc)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
