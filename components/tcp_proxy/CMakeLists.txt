idf_component_register(
    SRCS "tcp_proxy.c"
    INCLUDE_DIRS "include" "${CMAKE_SOURCE_DIR}/include"
    PRIV_REQUIRES lwip esp_timer nvs_flash cmd_router
)
target_compile_options(${COMPONENT_LIB} PRIVATE -Os)
