/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        lvgl_port.h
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

#ifndef __LVGL_PORT_H
#define __LVGL_PORT_H

#include <stdio.h>
#include <unistd.h>
#include <sys/lock.h>
#include <sys/param.h>
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_timer.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "esp_lcd_st7735.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Using SPI2 as LCD SPI host*/
#define LCD_SPI_HOST  SPI2_HOST

/* Configuration about LCD spec */

#define LCD_PIXEL_CLOCK_HZ     (20 * 1000 * 1000)
#define LCD_BK_LIGHT_ON_LEVEL  (1)
#define LCD_BK_LIGHT_OFF_LEVEL (!LCD_BK_LIGHT_ON_LEVEL)
#define LCD_PIN_NUM_SCLK           (3)
#define LCD_PIN_NUM_MOSI           (4)
#define LCD_PIN_NUM_MISO           (-1)
#define LCD_PIN_NUM_LCD_RST        (5)
#define LCD_PIN_NUM_LCD_DC         (6)
#define LCD_PIN_NUM_LCD_CS         (7)
#define LCD_PIN_NUM_BK_LIGHT       (-1)

/* The pixel number in horizontal and vertical */

#define LCD_H_RES              (80)
#define LCD_V_RES              (160)

/* Bit number used to represent command and parameter */

#define LCD_CMD_BITS           (8)
#define LCD_PARAM_BITS         (8)

/* LVGL configuration */

#define LVGL_DRAW_BUF_LINES    (20) // Number of display lines in each draw buffer
#define LVGL_TICK_PERIOD_MS    (5)
#define LVGL_TASK_MAX_DELAY_MS (500)
#define LVGL_TASK_MIN_DELAY_MS (5)
#define LVGL_TASK_STACK_SIZE   (1024 * 6)
#define LVGL_TASK_PRIORITY     (2)
#define LVGL_TASK_CORE_ID      (APP_CPU_NUM)

/* Initialize LVGL port */
esp_err_t lvgl_port_init(void);

/* Get the LVGL display */
lv_display_t* lvgl_get_display(void);
/* Get the LVGL API lock */
_lock_t* lvgl_get_api_lock();

#ifdef __cplusplus
}    // extern "C"
#endif

#endif

/****************EOF****************/
