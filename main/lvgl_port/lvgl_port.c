/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        lvgl_port.c
* @author      zyd
* @version     v1.0.0
* @date        2026-09-04
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#include "lvgl_port.h"

/* Logging tag */
static const char* TAG = "lvgl_port";

/* Use a mutex to protect it when call LVGL APIs from different tasks */
static _lock_t s_lvgl_api_lock;

/* LVGL diplay */
static lv_display_t* s_lvgl_display = NULL;

/**
 * @brief Callback function to notify LVGL that the flush is ready
 * @param[in] panel_io: Panel IO handle
 * @param[in] edata: Pointer to event data
 * @param[in] user_ctx: Pointer to user context, it is lvgl display
 * @retval False: No further action is required
 * @note
 */
static bool _notify_lvgl_flush_ready(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t* edata,
                                     void* user_ctx) {
    lv_display_t* disp = (lv_display_t*)user_ctx;
    lv_display_flush_ready(disp);
    return false;
}

/**
 * @brief Callback function to flush a buffer to the panel
 * @param[inout] disp: Pointer to lvgl display
 * @param[in] area: Pointer to area to flush
 * @param[in] px_map: Pointer to pixel data
 * @retval
 * @note
 */
static void _lvgl_flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map) {
    esp_lcd_panel_handle_t panel_handle = lv_display_get_user_data(disp);
    int offsetx1 = area->x1;
    int offsetx2 = area->x2;
    int offsety1 = area->y1;
    int offsety2 = area->y2;
    // because SPI LCD is big-endian, we need to swap the RGB bytes order
    lv_draw_sw_rgb565_swap(px_map, (offsetx2 + 1 - offsetx1) * (offsety2 + 1 - offsety1));
    // copy a buffer's content to a specific area of the display
    esp_lcd_panel_draw_bitmap(panel_handle, offsetx1, offsety1, offsetx2 + 1, offsety2 + 1, px_map);
}

/**
 * @brief Callback function to notify LVGL how many milliseconds has elapsed
 * @param[in] arg: Argument to pass to
 * @retval
 * @note
 */
static void _increase_lvgl_tick(void* arg) { lv_tick_inc(LVGL_TICK_PERIOD_MS); }

/**
 * @brief Handle LVGL tasks
 * @param[in] arg: Argument to pass to
 * @retval
 * @note
 */
static void _lvgl_port_task(void* arg) {
    ESP_LOGW(TAG, "Task '%s' started on core %d", __FUNCTION__, xPortGetCoreID());

    uint32_t time_till_next_ms = 0;
    while (1) {
        _lock_acquire(&s_lvgl_api_lock);
        time_till_next_ms = lv_timer_handler();
        _lock_release(&s_lvgl_api_lock);
        /* In case of triggering a task watch dog time out */
        time_till_next_ms = MAX(time_till_next_ms, LVGL_TASK_MIN_DELAY_MS);
        /* In case of lvgl display not ready yet */
        time_till_next_ms = MIN(time_till_next_ms, LVGL_TASK_MAX_DELAY_MS);
        usleep(1000 * time_till_next_ms);
    }
}

#if (defined(LCD_PIN_NUM_BK_LIGHT) && LCD_PIN_NUM_BK_LIGHT >= 0)
/**
 * @brief Initialize LCD backlight GPIO
 * @param
 * @retval A value of esp_err_t type
 * @note
 */
static esp_err_t _lcd_bk_light_init(void) {
    gpio_config_t bk_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << LCD_PIN_NUM_BK_LIGHT,
    };
    return gpio_config(&bk_gpio_config);
}

/**
 * @brief Set LCD backlight on/off
 * @param[in] on: Whether to turn on the backlight
 * @retval A value of esp_err_t type
 * @note
 */
static esp_err_t _lcd_bk_light_on_off(bool on) {
    return gpio_set_level(LCD_PIN_NUM_BK_LIGHT, on ? LCD_BK_LIGHT_ON_LEVEL : LCD_BK_LIGHT_OFF_LEVEL);
}
#endif

/**
 * @brief Initialize LVGL port
 * @param
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t lvgl_port_init(void) {
    esp_err_t ret = ESP_OK;
    esp_lcd_panel_io_handle_t panel_io_handle = NULL;
    esp_lcd_panel_handle_t panel_handle = NULL;
    void* buf1 = NULL;
    void* buf2 = NULL;
    esp_timer_handle_t lvgl_tick_timer = NULL;

#if (defined(LCD_PIN_NUM_BK_LIGHT) && LCD_PIN_NUM_BK_LIGHT >= 0)
    ESP_LOGI(TAG, "Turn off LCD backlight");
    ESP_RETURN_ON_ERROR(_lcd_bk_light_init(), TAG, "Failed to initialize LCD backlight GPIO");
    ESP_RETURN_ON_ERROR(_lcd_bk_light_on_off(false), TAG, "Failed to set LCD backlight off");
#endif

    ESP_LOGI(TAG, "Initialize LCD SPI bus");
    spi_bus_config_t spi_bus_cfg = {
        .sclk_io_num = LCD_PIN_NUM_SCLK,
        .mosi_io_num = LCD_PIN_NUM_MOSI,
        .miso_io_num = LCD_PIN_NUM_MISO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_H_RES * 80 * sizeof(uint16_t),
    };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(LCD_SPI_HOST, &spi_bus_cfg, SPI_DMA_CH_AUTO), TAG,
                        "Failed to initialize LCD SPI bus");

    ESP_LOGI(TAG, "Attach the LCD to the SPI bus");
    esp_lcd_panel_io_spi_config_t lcd_panel_io_config = {
        .dc_gpio_num = LCD_PIN_NUM_LCD_DC,
        .cs_gpio_num = LCD_PIN_NUM_LCD_CS,
        .pclk_hz = LCD_PIXEL_CLOCK_HZ,
        .lcd_cmd_bits = LCD_CMD_BITS,
        .lcd_param_bits = LCD_PARAM_BITS,
        .spi_mode = 0,
        .trans_queue_depth = 10,
    };
    ESP_GOTO_ON_ERROR(
        esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_SPI_HOST, &lcd_panel_io_config, &panel_io_handle),
        lvgl_port_init_end, TAG, "esp_lcd_new_panel_io_spi failed");

    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = LCD_PIN_NUM_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
    };
    ESP_LOGI(TAG, "Install LCD ST7735 panel driver");
    ESP_GOTO_ON_ERROR(esp_lcd_new_panel_st7735(panel_io_handle, &panel_config, &panel_handle), lvgl_port_init_end, TAG,
                      "esp_lcd_new_panel_st7735 failed");

    ESP_GOTO_ON_ERROR(esp_lcd_panel_reset(panel_handle), lvgl_port_init_end, TAG, "esp_lcd_panel_reset failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_init(panel_handle), lvgl_port_init_end, TAG, "esp_lcd_panel_init failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_invert_color(panel_handle, true), lvgl_port_init_end, TAG, "esp_lcd_panel_invert_color failed");

    /* Rotate 90 degrees counterclockwise */
    ESP_GOTO_ON_ERROR(esp_lcd_panel_set_gap(panel_handle, 1, 26), lvgl_port_init_end, TAG, "esp_lcd_panel_set_gap failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_swap_xy(panel_handle, true), lvgl_port_init_end, TAG, "esp_lcd_panel_swap_xy failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_mirror(panel_handle, false, true), lvgl_port_init_end, TAG, "esp_lcd_panel_mirror failed");

    /* Turn on the screen */
    ESP_GOTO_ON_ERROR(esp_lcd_panel_disp_on_off(panel_handle, true), lvgl_port_init_end, TAG, "esp_lcd_panel_disp_on_off failed");

#if (defined(LCD_PIN_NUM_BK_LIGHT) && LCD_PIN_NUM_BK_LIGHT >= 0)
    ESP_LOGI(TAG, "Turn on LCD backlight");
    ESP_GOTO_ON_ERROR(_lcd_bk_light_on_off(true), lvgl_port_init_end, TAG, "_lcd_bk_light_on_off failed");
#endif

    ESP_LOGI(TAG, "Initialize LVGL library");
    lv_init();

    /* Create a LVGL display */
    // display = lv_display_create(LCD_H_RES, LCD_V_RES);
    s_lvgl_display = lv_display_create(LCD_V_RES, LCD_H_RES);
    ESP_GOTO_ON_FALSE(s_lvgl_display, ESP_FAIL, lvgl_port_init_end, TAG, "Failed to create LVGL display");

    /* Alloc draw buffers used by LVGL,
       it's recommended to choose the size of the draw buffer(s) to be at least 1/10 screen sized */
    size_t draw_buffer_sz = LCD_H_RES * LVGL_DRAW_BUF_LINES * sizeof(lv_color16_t);
    buf1 = spi_bus_dma_memory_alloc(LCD_SPI_HOST, draw_buffer_sz, 0);
    ESP_GOTO_ON_FALSE(buf1, ESP_ERR_NO_MEM, lvgl_port_init_end, TAG, "Failed to allocate LVGL draw buffer 1");
    buf2 = spi_bus_dma_memory_alloc(LCD_SPI_HOST, draw_buffer_sz, 0);
    ESP_GOTO_ON_FALSE(buf2, ESP_ERR_NO_MEM, lvgl_port_init_end, TAG, "Failed to allocate LVGL draw buffer 2");
    lv_display_set_buffers(s_lvgl_display, buf1, buf2, draw_buffer_sz, LV_DISPLAY_RENDER_MODE_PARTIAL);

    /* associate the LCD panel handle to the display */
    lv_display_set_user_data(s_lvgl_display, panel_handle);

    lv_display_set_color_format(s_lvgl_display, LV_COLOR_FORMAT_RGB565);

    /* set the callback which can copy the rendered image to an area of the display */
    lv_display_set_flush_cb(s_lvgl_display, _lvgl_flush_cb);

    ESP_LOGI(TAG, "Install LVGL tick timer");
    const esp_timer_create_args_t lvgl_tick_timer_args = {
        .callback = &_increase_lvgl_tick,
        .name = "lvgl_tick",
    };
    ESP_GOTO_ON_ERROR(esp_timer_create(&lvgl_tick_timer_args, &lvgl_tick_timer), lvgl_port_init_end, TAG, "esp_timer_create failed");
    ESP_GOTO_ON_ERROR(esp_timer_start_periodic(lvgl_tick_timer, LVGL_TICK_PERIOD_MS * 1000), lvgl_port_init_end, TAG,
                      "esp_timer_start_periodic failed");

    ESP_LOGI(TAG, "Register LCD io panel event callback for LVGL flush ready notification");
    const esp_lcd_panel_io_callbacks_t cbs = {
        .on_color_trans_done = _notify_lvgl_flush_ready,
    };
    ESP_GOTO_ON_ERROR(esp_lcd_panel_io_register_event_callbacks(panel_io_handle, &cbs, s_lvgl_display),
                      lvgl_port_init_end, TAG, "esp_lcd_panel_io_register_event_callbacks failed");

    ESP_LOGI(TAG, "Create LVGL task");
    BaseType_t task_created = xTaskCreatePinnedToCore(_lvgl_port_task, "LVGL", LVGL_TASK_STACK_SIZE, NULL,
                                                      LVGL_TASK_PRIORITY, NULL, LVGL_TASK_CORE_ID);
    ESP_GOTO_ON_FALSE(pdTRUE == task_created, ESP_FAIL, lvgl_port_init_end, TAG, "Create task LVGL failed");

lvgl_port_init_end:
    if (ret != ESP_OK) {
        if (s_lvgl_display) lv_display_delete(s_lvgl_display);
        if (lvgl_tick_timer) esp_timer_delete(lvgl_tick_timer);
        if (panel_handle) esp_lcd_panel_del(panel_handle);
        if (panel_io_handle) esp_lcd_panel_io_del(panel_io_handle);
        spi_bus_free(LCD_SPI_HOST);
        free(buf1);
        free(buf2);
    }

    return ret;
}

/**
 * @brief Get the LVGL display
 * @param
 * @retval A pointer to the LVGL display
 * @note
 */
lv_display_t* lvgl_get_display(void) { return s_lvgl_display; }

/**
 * @brief Get the LVGL API lock
 * @retval A pointer to LVGL API lock
 * @note
 */
_lock_t* lvgl_get_api_lock(void) { return &s_lvgl_api_lock; }

/****************EOF****************/
