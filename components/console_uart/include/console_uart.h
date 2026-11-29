#pragma once

#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CONSOLE_UART_TX_PIN 25
#define CONSOLE_UART_RX_PIN 26
#define CONSOLE_UART_PORT   2

typedef void (*console_rx_cb_t)(const uint8_t *data, size_t len);

esp_err_t console_uart_init(uint32_t baudrate);
esp_err_t console_uart_set_baud(uint32_t baudrate);
int console_uart_write(const uint8_t *data, size_t len);
void console_uart_set_rx_callback(console_rx_cb_t cb);

#ifdef __cplusplus
}
#endif
