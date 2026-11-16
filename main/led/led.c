/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        led.c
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

#include "led.h"

static led_indicator_handle_t g_led_status = NULL;

esp_err_t led_init(void) {
    // led_indicator_gpio_config_t led_gpio_cfg = {
    //     .gpio_num = LED_PIN_NUM_STATUS,
    //     .is_active_level_high = 0,
    // };

    led_indicator_ledc_config_t led_ledc_cfg = {
        .is_active_level_high = 0,
        .timer_inited = false,
        .timer_num = LEDC_TIMER_0,
        .gpio_num = LED_PIN_NUM_STATUS,
        .channel = LEDC_CHANNEL_0,
    };

    static const blink_step_t blink_on[] = {
        {LED_BLINK_HOLD, LED_STATE_ON, 1000},
    };

    static const blink_step_t blink_starting[] = {
        {LED_BLINK_HOLD, LED_STATE_ON, 100},
        {LED_BLINK_HOLD, LED_STATE_OFF, 100},
        {LED_BLINK_LOOP, 0, 0},
    };

    static const blink_step_t blink_running[] = {
        {LED_BLINK_HOLD, LED_STATE_OFF, 0},
        {LED_BLINK_BREATHE, LED_STATE_ON, 2000},
        {LED_BLINK_BREATHE, LED_STATE_OFF, 2000},
        {LED_BLINK_LOOP, 0, 0},
    };

    static const blink_step_t blink_power_off[] = {
        {LED_BLINK_HOLD, LED_STATE_OFF, 0},
        {LED_BLINK_BREATHE, LED_STATE_ON, 500},
        {LED_BLINK_BREATHE, LED_STATE_OFF, 200},
        {LED_BLINK_LOOP, 0, 0},
    };

    static blink_step_t const * blink_list[] = {
        [LED_STATUS_BLINK_ON] = blink_on,
        [LED_STATUS_BLINK_STARTING] = blink_starting,
        [LED_STATUS_BLINK_RUNNING] = blink_running,
        [LED_STATUS_BLINK_POWER_OFF] = blink_power_off,
        [BLINK_SUM] = NULL,
    };

    led_indicator_config_t led_cfg = {
        .blink_lists = blink_list,
        .blink_list_num = BLINK_SUM,
    };

    // return led_indicator_new_gpio_device(&led_cfg, &led_gpio_cfg, &g_led_status);
    return led_indicator_new_ledc_device(&led_cfg, &led_ledc_cfg, &g_led_status);
}

void led_status_set_on_off(bool on) {
    if (g_led_status) {
        led_indicator_set_on_off(g_led_status, on);
    }
}

void led_status_start(led_status_blink_type_t blink_type) {
    if (g_led_status) {
        led_indicator_start(g_led_status, blink_type);
    }
}

void led_status_stop(led_status_blink_type_t blink_type) {
    if (g_led_status) {
        led_indicator_stop(g_led_status, blink_type);
    }
}

void led_status_preempt_start(led_status_blink_type_t blink_type) {
    if (g_led_status) {
        led_indicator_preempt_start(g_led_status, blink_type);
    }
}

void led_status_preempt_stop(led_status_blink_type_t blink_type) {
    if (g_led_status) {
        led_indicator_preempt_stop(g_led_status, blink_type);
    }
}

/****************EOF****************/
