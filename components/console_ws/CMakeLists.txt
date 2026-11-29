idf_component_register(
    SRCS "console_ws.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_http_server console_uart freertos log
)
target_compile_options(${COMPONENT_LIB} PRIVATE -Os)
