#include "console_ws.h"
#include "console_uart.h"
#include "esp_log.h"
#include "esp_http_server.h"

static const char *TAG = "console_ws";
static httpd_handle_t server_handle = NULL;

// Коллбэк, который вызывается при получении данных ОТ коммутатора
static void uart_rx_handler(const uint8_t *data, size_t len)
{
    if (server_handle == NULL) return;

    // Рассылаем данные всем подключенным WebSocket клиентам
    size_t max_clients = CONFIG_LWIP_MAX_SOCKETS;
    int client_fds[CONFIG_LWIP_MAX_SOCKETS];
    size_t clients_found = max_clients;
    
    if (httpd_get_client_list(server_handle, &clients_found, client_fds) == ESP_OK) {
        httpd_ws_frame_t ws_pkt;
        ws_pkt.type = HTTPD_WS_TYPE_TEXT;
        ws_pkt.payload = (uint8_t *)data;
        ws_pkt.len = len;
        
        for (size_t i = 0; i < clients_found; i++) {
            if (httpd_ws_get_fd_info(server_handle, client_fds[i]) == HTTPD_WS_CLIENT_WEBSOCKET) {
                httpd_ws_send_frame_async(server_handle, client_fds[i], &ws_pkt);
            }
        }
    }
}

// Обработчик WebSocket (прием от браузера)
static esp_err_t ws_handler(httpd_req_t *req)
{
    if (req->method == HTTP_GET) {
        ESP_LOGI(TAG, "Handshake done, new WS client connected");
        return ESP_OK;
    }

    httpd_ws_frame_t ws_pkt;
    uint8_t buf[128] = {0};
    ws_pkt.payload = buf;

    esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);
    if (ret != ESP_OK) return ret;
    
    if (ws_pkt.len > 128) return ESP_ERR_INVALID_SIZE;

    ws_pkt.len = sizeof(buf);
    ret = httpd_ws_recv_frame(req, &ws_pkt, 128);
    if (ret != ESP_OK) return ret;

    if (ws_pkt.type == HTTPD_WS_TYPE_TEXT || ws_pkt.type == HTTPD_WS_TYPE_BINARY) {
        // Отправляем в UART коммутатора
        console_uart_write(ws_pkt.payload, ws_pkt.len);
    }
    return ESP_OK;
}

static const httpd_uri_t ws_uri = {
    .uri        = "/ws/console",
    .method     = HTTP_GET,
    .handler    = ws_handler,
    .user_ctx   = NULL,
    .is_websocket = true
};

esp_err_t console_ws_register(httpd_handle_t server)
{
    server_handle = server;
    
    // Подписываемся на данные от UART
    console_uart_set_rx_callback(uart_rx_handler);
    
    // Регистрируем WebSocket URI
    return httpd_register_uri_handler(server, &ws_uri);
}
