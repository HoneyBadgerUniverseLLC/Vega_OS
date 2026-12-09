idf_component_register(SRCS "main.cpp" "storage.cpp" "../src/protocol.cpp" INCLUDE_DIRS "../include" REQUIRES fabgl fatfs esp_driver_spi esp_driver_sdspi sdmmc)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
