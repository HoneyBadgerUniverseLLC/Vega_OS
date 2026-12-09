idf_component_register(SRCS "main.cpp" "../src/protocol.cpp" INCLUDE_DIRS "../include" REQUIRES fabgl)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
