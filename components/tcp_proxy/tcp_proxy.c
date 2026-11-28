#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "lwip/sockets.h"

#include "tcp_proxy.h"
#include "router_config.h"   /* PARAM_NAMESPACE */

static const char *TAG = "tcp_proxy";

#define PROXY_TASK_STACK   4096
#define PROXY_TASK_PRIO    5
#define PROXY_BUF_SIZE     1460
#define PROXY_SELECT_TO_MS 200

static volatile bool s_running = false;
static bool          s_initialized = false;
static uint16_t      s_listen_port = TCP_PROXY_DEFAULT_PORT;
static char          s_target_ip[16] = TCP_PROXY_DEFAULT_TARGET_IP;
static uint16_t      s_target_port = TCP_PROXY_DEFAULT_TARGET_PORT;
static int           s_listen_fd = -1;
static TaskHandle_t  s_task = NULL;

/* ---------- NVS ---------- */
static void load_config(void)
{
    nvs_handle_t nvs;
    if (nvs_open(PARAM_NAMESPACE, NVS_READONLY, &nvs) != ESP_OK) return;

    uint16_t v16;
    size_t len = sizeof(v16);
    if (nvs_get_u16(nvs, "pxy_lport", &v16) == ESP_OK) s_listen_port = v16;
    len = sizeof(v16);
    if (nvs_get_u16(nvs, "pxy_tport", &v16) == ESP_OK) s_target_port = v16;

    char buf[16]; len = sizeof(buf);
    if (nvs_get_str(nvs, "pxy_tip", buf, &len) == ESP_OK && len > 0) {
        strncpy(s_target_ip, buf, sizeof(s_target_ip) - 1);
        s_target_ip[sizeof(s_target_ip) - 1] = '\0';
    }
    nvs_close(nvs);
}

static esp_err_t save_u16(const char *key, uint16_t val)
{
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(PARAM_NAMESPACE, NVS_READWRITE, &nvs);
    if (err != ESP_OK) return err;
    err = nvs_set_u16(nvs, key, val);
    if (err == ESP_OK) err = nvs_commit(nvs);
    nvs_close(nvs);
    return err;
}

/* ---------- socket helpers ---------- */
static int open_listen_socket(uint16_t port)
{
    int fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (fd < 0) { ESP_LOGE(TAG, "socket: %d", errno); return -1; }

    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        ESP_LOGE(TAG, "bind(%u): %d", port, errno);
        close(fd); return -1;
    }
    if (listen(fd, 4) != 0) {
        ESP_LOGE(TAG, "listen: %d", errno);
        close(fd); return -1;
    }
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    return fd;
}

static void close_fd(int *fd)
{
    if (*fd >= 0) { close(*fd); *fd = -1; }
}

/* bidirectional relay between client and upstream; returns when either side closes */
static void relay(int cfd, int ufd)
{
    uint8_t buf[PROXY_BUF_SIZE];
    bool client_open = true, upstream_open = true;

    while (s_running && (client_open || upstream_open)) {
        fd_set rfds; FD_ZERO(&rfds);
        int maxfd = -1;
        if (client_open)   { FD_SET(cfd, &rfds); if (cfd > maxfd) maxfd = cfd; }
        if (upstream_open) { FD_SET(ufd, &rfds); if (ufd > maxfd) maxfd = ufd; }

        struct timeval tv = { .tv_sec = 0, .tv_usec = PROXY_SELECT_TO_MS * 1000 };
        int r = select(maxfd + 1, &rfds, NULL, NULL, &tv);
        if (r < 0) { if (errno == EINTR) continue; break; }
        if (r == 0) continue;

        if (client_open && FD_ISSET(cfd, &rfds)) {
            int n = recv(cfd, buf, sizeof(buf), 0);
            if (n <= 0) { client_open = false; }
            else {
                int sent = 0;
                while (sent < n && upstream_open) {
                    int w = send(ufd, buf + sent, n - sent, 0);
                    if (w <= 0) { upstream_open = false; break; }
                    sent += w;
                }
            }
        }
        if (upstream_open && FD_ISSET(ufd, &rfds)) {
            int n = recv(ufd, buf, sizeof(buf), 0);
            if (n <= 0) { upstream_open = false; }
            else {
                int sent = 0;
                while (sent < n && client_open) {
                    int w = send(cfd, buf + sent, n - sent, 0);
                    if (w <= 0) { client_open = false; break; }
                    sent += w;
                }
            }
        }
        if (!client_open)   { shutdown(ufd, SHUT_RDWR); }
        if (!upstream_open) { shutdown(cfd, SHUT_RDWR); }
    }
}

static void proxy_task(void *arg)
{
    (void)arg;
    ESP_LOGI(TAG, "task started, listen :%u -> %s:%u",
             s_listen_port, s_target_ip, s_target_port);

    while (s_running) {
        if (s_listen_fd < 0) {
            s_listen_fd = open_listen_socket(s_listen_port);
            if (s_listen_fd < 0) { vTaskDelay(pdMS_TO_TICKS(2000)); continue; }
        }

        fd_set rfds; FD_ZERO(&rfds); FD_SET(s_listen_fd, &rfds);
        struct timeval tv = { .tv_sec = 0, .tv_usec = PROXY_SELECT_TO_MS * 1000 };
        int r = select(s_listen_fd + 1, &rfds, NULL, NULL, &tv);
        if (r <= 0) continue;

        struct sockaddr_in caddr; socklen_t clen = sizeof(caddr);
        int cfd = accept(s_listen_fd, (struct sockaddr *)&caddr, &clen);
        if (cfd < 0) continue;

        ESP_LOGI(TAG, "client %s:%u connected",
                 inet_ntoa(caddr.sin_addr), ntohs(caddr.sin_port));

        int ufd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (ufd < 0) { close(cfd); continue; }

        struct sockaddr_in taddr = {0};
        taddr.sin_family = AF_INET;
        taddr.sin_port = htons(s_target_port);
        if (inet_aton(s_target_ip, &taddr.sin_addr) == 0) {
            ESP_LOGE(TAG, "bad target ip '%s'", s_target_ip);
            close(cfd); close(ufd); continue;
        }
        if (connect(ufd, (struct sockaddr *)&taddr, sizeof(taddr)) != 0) {
            ESP_LOGE(TAG, "connect %s:%u failed: %d", s_target_ip, s_target_port, errno);
            close(cfd); close(ufd); continue;
        }
        int flags = fcntl(ufd, F_GETFL, 0);
        fcntl(ufd, F_SETFL, flags | O_NONBLOCK);

        relay(cfd, ufd);
        close_fd(&cfd);
        close_fd(&ufd);
        ESP_LOGI(TAG, "session closed");
    }

    close_fd(&s_listen_fd);
    ESP_LOGI(TAG, "task exiting");
    s_task = NULL;
    vTaskDelete(NULL);
}

/* ---------- public API ---------- */
esp_err_t tcp_proxy_init(void)
{
    if (s_initialized) return ESP_OK;
    load_config();
    s_initialized = true;
    return ESP_OK;
}

esp_err_t tcp_proxy_start(void)
{
    if (!s_initialized) tcp_proxy_init();
    if (s_running) return ESP_OK;
    s_running = true;
    BaseType_t ok = xTaskCreate(proxy_task, "tcp_proxy", PROXY_TASK_STACK, NULL,
                                PROXY_TASK_PRIO, &s_task);
    if (ok != pdPASS) { s_running = false; return ESP_ERR_NO_MEM; }
    return ESP_OK;
}

esp_err_t tcp_proxy_stop(void)
{
    if (!s_running) return ESP_OK;
    s_running = false;
    close_fd(&s_listen_fd);
    /* task will exit on next select timeout */
    return ESP_OK;
}

esp_err_t tcp_proxy_set_target(const char *ip, uint16_t port)
{
    if (!ip || !ip[0]) return ESP_ERR_INVALID_ARG;
    struct in_addr a;
    if (inet_aton(ip, &a) == 0) return ESP_ERR_INVALID_ARG;

    strncpy(s_target_ip, ip, sizeof(s_target_ip) - 1);
    s_target_ip[sizeof(s_target_ip) - 1] = '\0';
    if (port) s_target_port = port;

    nvs_handle_t nvs;
    esp_err_t err = nvs_open(PARAM_NAMESPACE, NVS_READWRITE, &nvs);
    if (err != ESP_OK) return err;
    nvs_set_str(nvs, "pxy_tip", s_target_ip);
    nvs_set_u16(nvs, "pxy_tport", s_target_port);
    nvs_commit(nvs);
    nvs_close(nvs);
    return ESP_OK;
}

esp_err_t tcp_proxy_set_listen_port(uint16_t port)
{
    if (port == 0) return ESP_ERR_INVALID_ARG;
    s_listen_port = port;
    close_fd(&s_listen_fd);  /* rebind on next loop */
    return save_u16("pxy_lport", port);
}

bool tcp_proxy_is_running(void) { return s_running; }
uint16_t tcp_proxy_get_listen_port(void) { return s_listen_port; }

esp_err_t tcp_proxy_get_target(char *ip_out, size_t ip_len, uint16_t *port_out)
{
    if (!ip_out || ip_len < sizeof(s_target_ip)) return ESP_ERR_INVALID_ARG;
    strncpy(ip_out, s_target_ip, ip_len - 1);
    ip_out[ip_len - 1] = '\0';
    if (port_out) *port_out = s_target_port;
    return ESP_OK;
}
