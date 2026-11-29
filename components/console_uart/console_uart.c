#include "console_uart.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "console_uart";
static console_rx_cb_t rx_callback = NULL;
static TaskHandle_t uart_task_handle = NULL;

static void uart_rx_task(void *arg)
{
    uint8_t buf[256];
    while (1) {
        int len = uart_read_bytes(CONSOLE_UART_PORT, buf, sizeof(buf), pdMS_TO_TICKS(50));
        if (len > 0 && rx_callback != NULL) {
            rx_callback(buf, len);
        }
    }
}

esp_err_t console_uart_init(uint32_t baudrate)
{
    ESP_LOGI(TAG, "Initializing UART%d on TX=%d, RX=%d, baud=%lu", 
             CONSOLE_UART_PORT, CONSOLE_UART_TX_PIN, CONSOLE_UART_RX_PIN, (unsigned long)baudrate);

    uart_config_t uart_config = {
        .baud_rate = baudrate,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(uart_driver_install(CONSOLE_UART_PORT, 1024, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(CONSOLE_UART_PORT, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(CONSOLE_UART_PORT, CONSOLE_UART_TX_PIN, CONSOLE_UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    if (uart_task_handle == NULL) {
        xTaskCreate(uart_rx_task, "uart_rx_task", 4096, NULL, 5, &uart_task_handle);
    }

    return ESP_OK;
}

esp_err_t console_uart_set_baud(uint32_t baudrate)
{
    esp_err_t err = uart_set_baudrate(CONSOLE_UART_PORT, baudrate);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Baudrate changed to %lu", (unsigned long)baudrate);
    }
    return err;
}

int console_uart_write(const uint8_t *data, size_t len)
{
    return uart_write_bytes(CONSOLE_UART_PORT, data, len);
}

void console_uart_set_rx_callback(console_rx_cb_t cb)
{
    rx_callback = cb;
}
