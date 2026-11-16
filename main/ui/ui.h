/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        ui.h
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

#ifndef __UI_H
#define __UI_H

#include <stdio.h>
#include <unistd.h>
#include <sys/lock.h>
#include <sys/param.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"

#include "lvgl_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Color */

#define COLOR_PRIMARY       lv_color_hex(0x26A69A)
#define COLOR_PRIMARY_DARK  lv_color_hex(0x1A7A6E)
#define COLOR_PRIMARY_LIGHT lv_color_hex(0x80CBC4)
#define COLOR_BG_DARK       lv_color_hex(0x121212)
#define COLOR_FG_HEADER     lv_color_hex(0x222222)
#define COLOR_BG_HEADER     lv_color_hex(0xAAAAAA)
#define COLOR_TEXT_WHITE    lv_color_hex(0xEEEEEE)
#define COLOR_TEXT_GRAY     lv_color_hex(0xAAAAAA)
#define COLOR_TEXT_DIM      lv_color_hex(0x666666)
#define COLOR_STATUS_OK     lv_color_hex(0x66BB6A)
#define COLOR_STATUS_ERR    lv_color_hex(0xEF5350)
#define COLOR_STATUS_WARN   lv_color_hex(0xFFA726)

/* UI page enum */
typedef enum {
    UI_PAGE_TERM = 0,
    UI_PAGE_WIFI,
    UI_PAGE_QRCODE,
    UI_PAGE_LOGFILE,
    UI_PAGE_COUNT
} ui_page_t;

/* Acquire LVGL API lock */
void ui_lock_acquire(void);
/* Release LVGL API lock */
void ui_lock_release(void);

/* Initialize UI */
void ui_init(lv_display_t* disp, _lock_t* api_lock) ;

/* Switch page */
void ui_switch_page(ui_page_t page);
/* Next page */
void ui_next_page(void);
/* Previous page */
void ui_prev_page(void);
/* Get current page */
ui_page_t ui_get_current_page(void);

/* Add message to Term page */
void ui_term_add(const char *msg);

/* Update WiFi status */
void ui_wifi_update(const char* mode, const char* ssid, const char* pwd, const char* status, const char* ip);

/* Update QR code */
void ui_qrcode_update(const char *content);

/* Update log file path */
void ui_log_file_update(const char* path);

#ifdef __cplusplus
}    // extern "C"
#endif

#endif

/****************EOF****************/
