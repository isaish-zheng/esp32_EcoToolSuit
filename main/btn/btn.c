/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        btn.c
* @author      zyd
* @version     v1.0.0
* @date        2026-09-08
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#include "btn.h"

static const char* TAG = "main";
static button_handle_t g_btn_reset = NULL;
static button_handle_t g_btn_prev_page = NULL;
static button_handle_t g_btn_next_page = NULL;
static button_handle_t g_btn_en_msc = NULL;

static bool g_is_btn_reset_long_press = false;
static bool g_en_msc = false;

static esp_timer_handle_t restart_timer;

static void _en_msc_press_down_cb(void* arg, void* usr_data) { g_en_msc = true; }

static void _en_msc_press_up_cb(void* arg, void* usr_data) { g_en_msc = false; }

static void _prev_page_press_up_cb(void* arg, void* usr_data) { ui_prev_page(); }
static void _next_page_press_up_cb(void* arg, void* usr_data) { ui_next_page(); }

static void _reset_long_press_start_cb(void* arg, void* usr_data) {
    g_is_btn_reset_long_press = true;
    esp_timer_start_once(restart_timer, BTN_RESET_TIME_US);
}

static void _reset_press_up_cb(void* arg, void* usr_data) {
    if (g_is_btn_reset_long_press) {
        esp_timer_stop(restart_timer);
        g_is_btn_reset_long_press = false;
    }
}

esp_err_t btn_init(void) {
    esp_err_t ret = ESP_OK;

    button_config_t btn_cfg = {0};
    button_gpio_config_t btn_gpio_cfg = {
        .gpio_num = BTN_PIN_NUM_RESET,
        .active_level = 0,
    };
    ret = iot_button_new_gpio_device(&btn_cfg, &btn_gpio_cfg, &g_btn_reset);

    btn_gpio_cfg.gpio_num = BTN_PIN_NUM_PREV_PAGE;
    ret = iot_button_new_gpio_device(&btn_cfg, &btn_gpio_cfg, &g_btn_prev_page);

    btn_gpio_cfg.gpio_num = BTN_PIN_NUM_NEXT_PAGE;
    ret = iot_button_new_gpio_device(&btn_cfg, &btn_gpio_cfg, &g_btn_next_page);

    btn_gpio_cfg.gpio_num = BTN_PIN_NUM_EN_MSC;
    ret = iot_button_new_gpio_device(&btn_cfg, &btn_gpio_cfg, &g_btn_en_msc);

    ESP_GOTO_ON_FALSE(g_btn_reset && g_btn_prev_page && g_btn_next_page && g_btn_en_msc, ESP_FAIL, btn_init_end, TAG,
                      "Failed to create buttons");

    const esp_timer_create_args_t restart_timer_args = {
        .callback = &nvs_opt_erase,
        .name = "reset_timer",
    };
    ESP_GOTO_ON_ERROR(esp_timer_create(&restart_timer_args, &restart_timer), btn_init_end, TAG,
                      "esp_timer_create failed");

    ESP_GOTO_ON_ERROR(
        iot_button_register_cb(g_btn_reset, BUTTON_LONG_PRESS_START, NULL, &_reset_long_press_start_cb, NULL),
        btn_init_end, TAG, "iot_button_register_cb failed");
    ESP_GOTO_ON_ERROR(iot_button_register_cb(g_btn_reset, BUTTON_PRESS_UP, NULL, &_reset_press_up_cb, NULL),
                      btn_init_end, TAG, "iot_button_register_cb failed");

    ESP_GOTO_ON_ERROR(iot_button_register_cb(g_btn_prev_page, BUTTON_PRESS_UP, NULL, &_prev_page_press_up_cb, NULL),
                      btn_init_end, TAG, "iot_button_register_cb failed");
    ESP_GOTO_ON_ERROR(iot_button_register_cb(g_btn_next_page, BUTTON_PRESS_UP, NULL, &_next_page_press_up_cb, NULL),
                      btn_init_end, TAG, "iot_button_register_cb failed");

    ESP_GOTO_ON_ERROR(iot_button_register_cb(g_btn_en_msc, BUTTON_PRESS_DOWN, NULL, &_en_msc_press_down_cb, NULL),
                      btn_init_end, TAG, "iot_button_register_cb failed");
    ESP_GOTO_ON_ERROR(iot_button_register_cb(g_btn_en_msc, BUTTON_PRESS_UP, NULL, &_en_msc_press_up_cb, NULL),
                      btn_init_end, TAG, "iot_button_register_cb failed");

btn_init_end:
    return ret;
}

bool btn_is_en_msc(void) { return g_en_msc; }

/****************EOF****************/
