/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        led.h
* @author      zyd
* @version     v1.0.0
* @date        2026-09-10
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#ifndef __LED_H
#define __LED_H

#include <stdio.h>
#include <stdbool.h>

#include "esp_check.h"
#include "esp_timer.h"

#include "led_indicator_gpio.h"
#include "led_indicator_ledc.h"
#include "led_indicator.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Buttons GPIO */

#define LED_PIN_NUM_STATUS        (48)

// #define BTN_RESET_TIME_US (5000000)

typedef enum __LED_STATUS_BLINK_TYPE_T{
    LED_STATUS_BLINK_ON,
    LED_STATUS_BLINK_STARTING,
    LED_STATUS_BLINK_RUNNING,
    LED_STATUS_BLINK_POWER_OFF,
    BLINK_SUM,
} led_status_blink_type_t;

esp_err_t led_init(void);
void led_status_set_on_off(bool on);
void led_status_start(led_status_blink_type_t blink_type);
void led_status_stop(led_status_blink_type_t blink_type);
void led_status_preempt_start(led_status_blink_type_t blink_type);
void led_status_preempt_stop(led_status_blink_type_t blink_type);

#ifdef __cplusplus
}    // extern "C"
#endif

#endif

/****************EOF****************/
