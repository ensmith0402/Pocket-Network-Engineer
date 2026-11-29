idf_component_register(
    SRCS "console_uart.c"
    INCLUDE_DIRS "include"
    REQUIRES driver esp_driver_uart freertos log esp_timer
)
target_compile_options(${COMPONENT_LIB} PRIVATE -Os)
