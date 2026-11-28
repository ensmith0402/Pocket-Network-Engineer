#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "esp_console.h"
#include "esp_log.h"
#include "argtable3/argtable3.h"

#include "tcp_proxy.h"

static const char *TAG = "cmd_proxy";

/* ---------- proxy_start ---------- */
static int do_proxy_start(int argc, char **argv)
{
    (void)argc; (void)argv;
    esp_err_t err = tcp_proxy_start();
    if (err == ESP_OK) {
        char ip[16]; uint16_t port;
        tcp_proxy_get_target(ip, sizeof(ip), &port);
        printf("proxy started on :%u -> %s:%u\n",
               tcp_proxy_get_listen_port(), ip, port);
    } else {
        printf("proxy start failed: %s\n", esp_err_to_name(err));
    }
    return 0;
}

/* ---------- proxy_stop ---------- */
static int do_proxy_stop(int argc, char **argv)
{
    (void)argc; (void)argv;
    esp_err_t err = tcp_proxy_stop();
    printf("proxy stop: %s\n", esp_err_to_name(err));
    return 0;
}

/* ---------- proxy_status ---------- */
static int do_proxy_status(int argc, char **argv)
{
    (void)argc; (void)argv;
    char ip[16]; uint16_t port;
    tcp_proxy_get_target(ip, sizeof(ip), &port);
    printf("running: %s\n", tcp_proxy_is_running() ? "yes" : "no");
    printf("listen : %u\n", tcp_proxy_get_listen_port());
    printf("target : %s:%u\n", ip, port);
    return 0;
}

/* ---------- proxy_target <ip> <port> ---------- */
static struct {
    struct arg_str *ip;
    struct arg_int *port;
    struct arg_end *end;
} target_args;

static int do_proxy_target(int argc, char **argv)
{
    int nerrors = arg_parse(argc, argv, (void **)&target_args);
    if (nerrors != 0) { arg_print_errors(stderr, target_args.end, argv[0]); return 1; }

    const char *ip = target_args.ip->sval[0];
    uint16_t port = (uint16_t)target_args.port->ival[0];

    esp_err_t err = tcp_proxy_set_target(ip, port);
    if (err == ESP_OK) printf("target set: %s:%u\n", ip, port);
    else printf("failed: %s\n", esp_err_to_name(err));
    return 0;
}

/* ---------- proxy_port <port> ---------- */
static struct {
    struct arg_int *port;
    struct arg_end *end;
} port_args;

static int do_proxy_port(int argc, char **argv)
{
    int nerrors = arg_parse(argc, argv, (void **)&port_args);
    if (nerrors != 0) { arg_print_errors(stderr, port_args.end, argv[0]); return 1; }

    uint16_t port = (uint16_t)port_args.port->ival[0];
    esp_err_t err = tcp_proxy_set_listen_port(port);
    if (err == ESP_OK) printf("listen port set: %u\n", port);
    else printf("failed: %s\n", esp_err_to_name(err));
    return 0;
}

/* ---------- registration ---------- */
void register_proxy_commands(void)
{
    target_args.ip   = arg_str1(NULL, NULL, "<ip>", "target IPv4 address");
    target_args.port = arg_int1(NULL, NULL, "<port>", "target TCP port");
    target_args.end  = arg_end(2);

    const esp_console_cmd_t cmd_target = {
        .command = "proxy_target",
        .help = "Set proxy target: proxy_target <ip> <port>",
        .hint = NULL,
        .func = &do_proxy_target,
        .argtable = &target_args,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd_target));

    port_args.port = arg_int1(NULL, NULL, "<port>", "listen TCP port");
    port_args.end  = arg_end(1);

    const esp_console_cmd_t cmd_port = {
        .command = "proxy_port",
        .help = "Set proxy listen port: proxy_port <port>",
        .hint = NULL,
        .func = &do_proxy_port,
        .argtable = &port_args,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd_port));

    const esp_console_cmd_t cmd_start = {
        .command = "proxy_start", .help = "Start TCP proxy",
        .hint = NULL, .func = &do_proxy_start,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd_start));

    const esp_console_cmd_t cmd_stop = {
        .command = "proxy_stop", .help = "Stop TCP proxy",
        .hint = NULL, .func = &do_proxy_stop,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd_stop));

    const esp_console_cmd_t cmd_status = {
        .command = "proxy_status", .help = "Show proxy status",
        .hint = NULL, .func = &do_proxy_status,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd_status));

    ESP_LOGI(TAG, "proxy commands registered");
}
