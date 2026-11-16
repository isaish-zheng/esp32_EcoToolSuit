/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        btn.h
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

#ifndef __BTN_H
#define __BTN_H

#include <stdio.h>
#include <stdbool.h>

#include "esp_check.h"
#include "esp_timer.h"

#include "button_gpio.h"
#include "iot_button.h"

#include "nvs_opt.h"
#include "ui.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Buttons GPIO */

#define BTN_PIN_NUM_RESET        (0)
#define BTN_PIN_NUM_PREV_PAGE    (42)
#define BTN_PIN_NUM_NEXT_PAGE    (45)
#define BTN_PIN_NUM_EN_MSC       (46)

#define BTN_RESET_TIME_US (5000000)

esp_err_t btn_init(void);
bool btn_is_en_msc(void);

#ifdef __cplusplus
}    // extern "C"
#endif

#endif

/****************EOF****************/
