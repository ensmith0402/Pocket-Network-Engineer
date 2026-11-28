#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Default proxy listen port */
#define TCP_PROXY_DEFAULT_PORT      8080
/* Default target (typical router LAN IP + HTTP) */
#define TCP_PROXY_DEFAULT_TARGET_IP "192.168.1.1"
#define TCP_PROXY_DEFAULT_TARGET_PORT 80

/**
 * Initialize proxy subsystem: load config from NVS, create listen socket,
 * start worker task. Safe to call once at boot.
 */
esp_err_t tcp_proxy_init(void);

/**
 * Start/stop the proxy at runtime (socket stays open, flag toggles).
 */
esp_err_t tcp_proxy_start(void);
esp_err_t tcp_proxy_stop(void);

/**
 * Configure target and (optionally) listen port. Persists to NVS.
 * listen_port == 0 keeps current value.
 */
esp_err_t tcp_proxy_set_target(const char *ip, uint16_t port);
esp_err_t tcp_proxy_set_listen_port(uint16_t port);

/**
 * Status query (for CLI/web).
 */
bool     tcp_proxy_is_running(void);
uint16_t tcp_proxy_get_listen_port(void);
esp_err_t tcp_proxy_get_target(char *ip_out, size_t ip_len, uint16_t *port_out);

#ifdef __cplusplus
}
#endif
