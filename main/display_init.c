#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_st7796.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "lvgl.h"
#include "board_pins.h"
#include "display_init.h"

static const char *TAG = "display";
static esp_lcd_panel_handle_t panel_handle = NULL;
static lv_display_t *disp = NULL;

static void lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    esp_lcd_panel_draw_bitmap(panel_handle, area->x1, area->y1, area->x2 + 1, area->y2 + 1, px_map);
    lv_display_flush_ready(disp);
}

esp_err_t display_init(void)
{
    ESP_LOGI(TAG, "Initializing SPI bus");
    spi_bus_config_t buscfg = {
        .mosi_io_num = PIN_LCD_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = PIN_LCD_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 480 * 80 * sizeof(uint16_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));

    ESP_LOGI(TAG, "Install panel IO");
    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = PIN_LCD_DC,
        .cs_gpio_num = PIN_LCD_CS,
        .pclk_hz = 40 * 1000 * 1000,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 10,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_config, &io_handle));

    ESP_LOGI(TAG, "Install ST7796 panel driver");
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = PIN_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7796(io_handle, &panel_config, &panel_handle));

    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel_handle, true));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

    ESP_LOGI(TAG, "Fill test: RED");
    uint16_t *buf = heap_caps_malloc(480 * 320 * 2, MALLOC_CAP_DMA);
    if (buf) {
        for (int i = 0; i < 480 * 320; i++) buf[i] = 0xF800;
        esp_lcd_panel_draw_bitmap(panel_handle, 0, 0, 480, 320, buf);
        vTaskDelay(pdMS_TO_TICKS(500));
        free(buf);
    }

    ESP_LOGI(TAG, "Initializing LVGL");
    lv_init();

    #define LVGL_BUF_LINES 40
    uint32_t buf_size = 480 * LVGL_BUF_LINES * sizeof(lv_color_t);
    void *lvgl_buf1 = heap_caps_malloc(buf_size, MALLOC_CAP_DMA);
    void *lvgl_buf2 = heap_caps_malloc(buf_size, MALLOC_CAP_DMA);
    if (!lvgl_buf1 || !lvgl_buf2) {
        ESP_LOGE(TAG, "Failed to allocate LVGL buffers");
        return ESP_ERR_NO_MEM;
    }

    disp = lv_display_create(480, 320);
    lv_display_set_flush_cb(disp, lvgl_flush_cb);
    lv_display_set_buffers(disp, lvgl_buf1, lvgl_buf2, buf_size, LV_DISPLAY_RENDER_MODE_PARTIAL);

    ESP_LOGI(TAG, "Display init done");
    return ESP_OK;
}

void display_lvgl_handler(void)
{
    if (disp) {
        lv_timer_handler();
    }
}
