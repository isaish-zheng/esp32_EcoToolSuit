/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        ui.c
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

#include "ui.h"

/* Screen size */

#define UI_SCR_W (LCD_V_RES)
#define UI_SCR_H (LCD_H_RES)
#define UI_HEADER_X (0)
#define UI_HEADER_Y (0)
#define UI_HEADER_W (12)
#define UI_HEADER_H (UI_SCR_H)
#define UI_CONTENT_X (UI_HEADER_W + 2)
#define UI_CONTENT_Y (0)
#define UI_CONTENT_W (UI_SCR_W - UI_CONTENT_X)
#define UI_CONTENT_H (UI_SCR_H)

/* Term lines */

#define UI_TERM_MAX_LINES (6)
#define UI_TERM_LINE_MAX_LEN (64)

/* Global data */

static char g_wifi_mode[8] = "";
static char g_wifi_ssid[32] = "";
static char g_wifi_pwd[32] = "";
static char g_wifi_status[32] = "";
static char g_wifi_ip[16] = "0.0.0.0";
static char g_qr_content[64] = "";
static char g_term_buf[UI_TERM_MAX_LINES][UI_TERM_LINE_MAX_LEN] = {0};
static int g_term_head = 0;
static int g_term_count = 0;
static char g_log_file_path[64] = "";

/* Static styles */
static lv_style_t style_obj_primary;

/* Page object list */
static lv_obj_t* g_pages[UI_PAGE_COUNT] = {NULL};
/* Index of Current page */
static ui_page_t g_current_page = UI_PAGE_TERM;

/* Title for page */
static lv_obj_t* g_header_title = NULL;
/* Button for previous page */
static lv_obj_t* g_header_prev = NULL;
/* Button for next page */
static lv_obj_t* g_header_next = NULL;

/* Term list area object */
static lv_obj_t* g_term_list = NULL;
/* Term cursor object */
static lv_anim_t g_term_cursor_anim = {0};
static lv_obj_t* g_term_cursor = NULL;

/* Lable for WiFi mode */
static lv_obj_t* g_wifi_mode_label = NULL;
/* Lable for WiFi SSID */
static lv_obj_t* g_wifi_ssid_label = NULL;
/* Lable for WiFi password */
static lv_obj_t* g_wifi_pwd_label = NULL;
/* Lable for WiFi status */
static lv_obj_t* g_wifi_status_label = NULL;
/* Lable for IP */
static lv_obj_t* g_wifi_ip_label = NULL;

/* QR code */
static lv_obj_t* g_qr_obj = NULL;

/* Lable for Log File path */
static lv_obj_t* g_log_file_path_label = NULL;

/* LVGL api lock */
static _lock_t* g_api_lock = NULL;

/* LVGL API lock */

/**
 * @brief Acquire LVGL API lock
 * @param
 * @retval
 * @note
 */
void ui_lock_acquire(void) { _lock_acquire(g_api_lock); }

/**
 * @brief Release LVGL API lock
 * @param
 * @retval
 * @note
 */
void ui_lock_release(void) { _lock_release(g_api_lock); }

/**
 * @brief Initialize static styles
 * @param
 * @retval
 * @note
 */
static void _init_styles(void) {
    lv_style_init(&style_obj_primary);
    lv_style_set_border_width(&style_obj_primary, 0);
    lv_style_set_pad_all(&style_obj_primary, 0);
    lv_style_set_radius(&style_obj_primary, 0);
}

/* Header */

/**
 * @brief Refresh header
 * @param[in] page: Page index
 * @retval
 * @note
 */
static void _refresh_header(ui_page_t page) {
    const char* titles[] = {"Term", "WiFi", "QR Code", "Log File"};
    lv_label_set_text(g_header_title, titles[page]);

    if (page == 0) {
        lv_obj_set_hidden(g_header_prev, true);
    } else {
        lv_obj_set_hidden(g_header_prev, false);
    }

    if (page == UI_PAGE_COUNT - 1) {
        lv_obj_set_hidden(g_header_next, true);
    } else {
        lv_obj_set_hidden(g_header_next, false);
    }
}

/**
 * @brief Create header
 * @param[inout] parent: Parent object
 * @retval
 * @note
 */
static void _create_header(lv_obj_t* parent) {
    lv_obj_t* header = lv_obj_create(parent);
    lv_obj_set_size(header, UI_HEADER_W, UI_HEADER_H);
    lv_obj_set_pos(header, UI_HEADER_X, UI_HEADER_Y);
    lv_obj_add_style(header, &style_obj_primary, 0);
    lv_obj_set_style_bg_color(header, COLOR_BG_HEADER, 0);
    lv_obj_set_style_bg_opa(header, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(header, false);

    g_header_prev = lv_btn_create(header);
    lv_obj_set_size(g_header_prev, UI_HEADER_W, 8);
    lv_obj_set_pos(g_header_prev, 0, 0);
    lv_obj_add_style(g_header_prev, &style_obj_primary, 0);
    lv_obj_t* prev_label = lv_label_create(g_header_prev);
    lv_label_set_text(prev_label, "<");
    lv_obj_add_style(prev_label, &style_obj_primary, 0);
    lv_obj_set_style_text_color(prev_label, COLOR_FG_HEADER, 0);
    lv_obj_set_style_text_align(prev_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(prev_label);
    lv_obj_set_hidden(g_header_prev, true);

    g_header_title = lv_label_create(header);
    lv_label_set_text(g_header_title, "");
    lv_obj_set_width(g_header_title, UI_HEADER_H - 20);
    lv_obj_add_style(g_header_title, &style_obj_primary, 0);
    lv_obj_set_style_text_color(g_header_title, COLOR_FG_HEADER, 0);
    lv_obj_set_style_text_align(g_header_title, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(g_header_title, LV_LABEL_LONG_SCROLL);
    lv_obj_center(g_header_title);
    lv_obj_set_style_transform_pivot_x(g_header_title, LV_PCT(50), 0);
    lv_obj_set_style_transform_pivot_y(g_header_title, LV_PCT(50), 0);
    lv_obj_set_style_transform_rotation(g_header_title, 2700, 0);

    g_header_next = lv_btn_create(header);
    lv_obj_set_size(g_header_next, UI_HEADER_W, 8);
    lv_obj_set_pos(g_header_next, 0, UI_HEADER_H - 8);
    lv_obj_add_style(g_header_next, &style_obj_primary, 0);
    lv_obj_t* next_label = lv_label_create(g_header_next);
    lv_label_set_text(next_label, ">");
    lv_obj_add_style(next_label, &style_obj_primary, 0);
    lv_obj_set_style_text_color(next_label, COLOR_FG_HEADER, 0);
    lv_obj_set_style_text_align(next_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(next_label);
    lv_obj_set_hidden(g_header_next, true);
}

/* Page for Term */

static void _cursor_anim_cb(void* var, int32_t value) {
    lv_obj_set_style_opa((lv_obj_t*)var, (lv_opa_t)value, 0);
}

/**
 * @brief Refresh Term page
 * @param
 * @retval
 * @note
 */
static void _refresh_term_page(void) {
    if (!g_term_list) return;

    if (g_term_cursor) {
        lv_anim_del(g_term_cursor, _cursor_anim_cb);
        g_term_cursor = NULL;
    }

    lv_obj_clean(g_term_list);

    int count = g_term_count >= UI_TERM_MAX_LINES ? UI_TERM_MAX_LINES : g_term_count;
    int start = g_term_count >= UI_TERM_MAX_LINES ? g_term_head : 0;

    int i = 0;
    for (; i < count; i++) {
        int idx = (start + i) % UI_TERM_MAX_LINES;
        lv_obj_t* line = lv_label_create(g_term_list);
        lv_obj_set_width(line, UI_CONTENT_W);
        lv_label_set_text(line, g_term_buf[idx]);
        lv_obj_add_style(line, &style_obj_primary, 0);
        lv_obj_set_style_text_color(line, COLOR_TEXT_GRAY, 0);
        lv_label_set_long_mode(line, LV_LABEL_LONG_SCROLL);
        lv_obj_set_pos(line, 0, i * 12);
    }

    lv_obj_t* line = lv_label_create(g_term_list);
    lv_obj_set_width(line, UI_CONTENT_W);
    lv_label_set_text(line, "|");
    lv_obj_add_style(line, &style_obj_primary, 0);
    lv_obj_set_style_text_color(line, COLOR_PRIMARY_DARK, 0);
    lv_obj_set_pos(line, 0, i * 12);

    g_term_cursor = line;
    lv_anim_init(&g_term_cursor_anim);
    lv_anim_set_var(&g_term_cursor_anim, line);
    lv_anim_set_exec_cb(&g_term_cursor_anim, _cursor_anim_cb);
    lv_anim_set_values(&g_term_cursor_anim, LV_OPA_COVER, LV_OPA_20);
    lv_anim_set_time(&g_term_cursor_anim, 400);
    lv_anim_set_playback_time(&g_term_cursor_anim, 400);
    lv_anim_set_repeat_count(&g_term_cursor_anim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&g_term_cursor_anim);
}

/**
 * @brief Create Term page
 * @param[inout] parent: Parent object
 * @retval
 * @note
 */
static void _create_term_page(lv_obj_t* parent) {
    lv_obj_t* page = lv_obj_create(parent);
    lv_obj_set_size(page, UI_CONTENT_W, UI_CONTENT_H);
    lv_obj_set_pos(page, UI_CONTENT_X, UI_CONTENT_Y);
    lv_obj_add_style(page, &style_obj_primary, 0);
    lv_obj_set_style_bg_color(page, COLOR_BG_DARK, 0);
    lv_obj_set_style_bg_opa(page, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(page, false);

    g_term_list = lv_obj_create(page);
    lv_obj_set_size(g_term_list, UI_CONTENT_W, UI_CONTENT_H);
    lv_obj_set_pos(g_term_list, 0, 0);
    lv_obj_add_style(g_term_list, &style_obj_primary, 0);
    lv_obj_set_scrollable(g_term_list, false);

    g_pages[UI_PAGE_TERM] = page;
    _refresh_term_page();
}

/* Page for WiFi */

/**
 * @brief Refresh WiFi page
 * @param
 * @retval
 * @note
 */
static void _refresh_wifi_page(void) {
    if (g_wifi_mode_label) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%s", g_wifi_mode);
        lv_label_set_text(g_wifi_mode_label, buf);
    }
    if (g_wifi_ssid_label) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%s", g_wifi_ssid);
        lv_label_set_text(g_wifi_ssid_label, buf);
    }
    if (g_wifi_pwd_label) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%s", g_wifi_pwd);
        lv_label_set_text(g_wifi_pwd_label, buf);
    }
    if (g_wifi_status_label) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%s", g_wifi_status);
        lv_label_set_text(g_wifi_status_label, buf);
    }
    if (g_wifi_ip_label) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%s", g_wifi_ip);
        lv_label_set_text(g_wifi_ip_label, buf);
    }
}

/**
 * @brief Create WiFi page
 * @param[inout] parent: Parent object
 * @retval
 * @note
 */
static void _create_wifi_page(lv_obj_t* parent) {
    lv_obj_t* page = lv_obj_create(parent);
    lv_obj_set_size(page, UI_CONTENT_W, UI_CONTENT_H);
    lv_obj_set_pos(page, UI_CONTENT_X, UI_CONTENT_Y);
    lv_obj_add_style(page, &style_obj_primary, 0);
    lv_obj_set_style_bg_color(page, COLOR_BG_DARK, 0);
    lv_obj_set_style_bg_opa(page, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(page, false);

    int i = 0;
    lv_obj_t* mode_label = lv_label_create(page);
    lv_label_set_text(mode_label, "Mode:");
    lv_obj_set_width(mode_label, 40);
    lv_obj_set_pos(mode_label, 0, 10 + 12 * i);
    lv_obj_add_style(mode_label, &style_obj_primary, 0);
    lv_obj_set_style_text_align(mode_label, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_color(mode_label, COLOR_TEXT_GRAY, 0);
    g_wifi_mode_label = lv_label_create(page);
    lv_obj_set_width(g_wifi_mode_label, UI_CONTENT_W - 40);
    lv_obj_set_pos(g_wifi_mode_label, 40, 10 + 12 * i);
    lv_obj_add_style(g_wifi_mode_label, &style_obj_primary, 0);
    lv_obj_set_style_text_color(g_wifi_mode_label, COLOR_PRIMARY_LIGHT, 0);
    lv_label_set_long_mode(g_wifi_mode_label, LV_LABEL_LONG_SCROLL);
    

    i = 1;
    lv_obj_t* ssid_label = lv_label_create(page);
    lv_label_set_text(ssid_label, "SSID:");
    lv_obj_set_width(ssid_label, 40);
    lv_obj_set_pos(ssid_label, 0, 10 + 12 * i);
    lv_obj_add_style(ssid_label, &style_obj_primary, 0);
    lv_obj_set_style_text_align(ssid_label, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_color(ssid_label, COLOR_TEXT_GRAY, 0);
    g_wifi_ssid_label = lv_label_create(page);
    lv_obj_set_width(g_wifi_ssid_label, UI_CONTENT_W - 40);
    lv_obj_set_pos(g_wifi_ssid_label, 40, 10 + 12 * i);
    lv_obj_add_style(g_wifi_ssid_label, &style_obj_primary, 0);
    lv_obj_set_style_text_color(g_wifi_ssid_label, COLOR_PRIMARY_LIGHT, 0);
    lv_label_set_long_mode(g_wifi_ssid_label, LV_LABEL_LONG_SCROLL);

    i = 2;
    lv_obj_t* pwd_label = lv_label_create(page);
    lv_label_set_text(pwd_label, "PWD:");
    lv_obj_set_width(pwd_label, 40);
    lv_obj_set_pos(pwd_label, 0, 10 + 12 * i);
    lv_obj_add_style(pwd_label, &style_obj_primary, 0);
    lv_obj_set_style_text_align(pwd_label, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_color(pwd_label, COLOR_TEXT_GRAY, 0);
    g_wifi_pwd_label = lv_label_create(page);
    lv_obj_set_width(g_wifi_pwd_label, UI_CONTENT_W - 40);
    lv_obj_set_pos(g_wifi_pwd_label, 40, 10 + 12 * i);
    lv_obj_add_style(g_wifi_pwd_label, &style_obj_primary, 0);
    lv_obj_set_style_text_color(g_wifi_pwd_label, COLOR_PRIMARY_LIGHT, 0);
    lv_label_set_long_mode(g_wifi_pwd_label, LV_LABEL_LONG_SCROLL);

    i = 3;
    lv_obj_t* status_label = lv_label_create(page);
    lv_label_set_text(status_label, "Stat:");
    lv_obj_set_width(status_label, 40);
    lv_obj_set_pos(status_label, 0, 10 + 12 * i);
    lv_obj_add_style(status_label, &style_obj_primary, 0);
    lv_obj_set_style_text_align(status_label, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_color(status_label, COLOR_TEXT_GRAY, 0);
    g_wifi_status_label = lv_label_create(page);
    lv_obj_set_width(g_wifi_status_label, UI_CONTENT_W - 40);
    lv_obj_set_pos(g_wifi_status_label, 40, 10 + 12 * i);
    lv_obj_add_style(g_wifi_status_label, &style_obj_primary, 0);
    lv_obj_set_style_text_color(g_wifi_status_label, COLOR_PRIMARY_LIGHT, 0);
    lv_label_set_long_mode(g_wifi_status_label, LV_LABEL_LONG_SCROLL);

    i = 4;
    lv_obj_t* ip_label = lv_label_create(page);
    lv_label_set_text(ip_label, "IP:");
    lv_obj_set_width(ip_label, 40);
    lv_obj_set_pos(ip_label, 0, 10 + 12 * i);
    lv_obj_add_style(ip_label, &style_obj_primary, 0);
    lv_obj_set_style_text_align(ip_label, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_color(ip_label, COLOR_TEXT_GRAY, 0);
    g_wifi_ip_label = lv_label_create(page);
    lv_obj_set_width(g_wifi_ip_label, UI_CONTENT_W - 40);
    lv_obj_set_pos(g_wifi_ip_label, 40, 10 + 12 * i);
    lv_obj_add_style(g_wifi_ip_label, &style_obj_primary, 0);
    lv_obj_set_style_text_color(g_wifi_ip_label, COLOR_PRIMARY_LIGHT, 0);
    lv_label_set_long_mode(g_wifi_ip_label, LV_LABEL_LONG_SCROLL);

    g_pages[UI_PAGE_WIFI] = page;
    _refresh_wifi_page();
}

/* Page for QR code*/

/**
 * @brief Refresh QR code page
 * @param
 * @retval
 * @note
 */
static void _refresh_qr_page(void) {
    if (g_qr_obj) {
        lv_qrcode_update(g_qr_obj, g_qr_content, strlen(g_qr_content));
    }
}

/**
 * @brief Create QR code page
 * @param[inout] parent: Parent object
 * @retval
 * @note
 */
static void _create_qr_page(lv_obj_t* parent) {
    lv_obj_t* page = lv_obj_create(parent);
    lv_obj_set_size(page, UI_CONTENT_W, UI_CONTENT_H);
    lv_obj_set_pos(page, UI_CONTENT_X, UI_CONTENT_Y);
    lv_obj_add_style(page, &style_obj_primary, 0);
    lv_obj_set_style_bg_color(page, COLOR_BG_DARK, 0);
    lv_obj_set_style_bg_opa(page, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(page, false);

    g_qr_obj = lv_qrcode_create(page);
    lv_qrcode_set_size(g_qr_obj, UI_CONTENT_H);
    // lv_qrcode_set_dark_color(g_qr_obj, lv_color_white());
    // lv_qrcode_set_light_color(g_qr_obj, lv_color_black());
    lv_qrcode_update(g_qr_obj, g_qr_content, strlen(g_qr_content));
    lv_obj_center(g_qr_obj);

    g_pages[UI_PAGE_QRCODE] = page;
    _refresh_qr_page();
}

/* Page for Log File */

/**
 * @brief Refresh Log File page
 * @param
 * @retval
 * @note
 */
static void _refresh_log_file_page(void) {
    if (g_log_file_path_label) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%s", g_log_file_path);
        lv_label_set_text(g_log_file_path_label, buf);
    }
}

/**
 * @brief Create Log File page
 * @param[inout] parent: Parent object
 * @retval
 * @note
 */
static void _create_log_file_page(lv_obj_t* parent) {
    lv_obj_t* page = lv_obj_create(parent);
    lv_obj_set_size(page, UI_CONTENT_W, UI_CONTENT_H);
    lv_obj_set_pos(page, UI_CONTENT_X, UI_CONTENT_Y);
    lv_obj_add_style(page, &style_obj_primary, 0);
    lv_obj_set_style_bg_color(page, COLOR_BG_DARK, 0);
    lv_obj_set_style_bg_opa(page, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(page, false);

    lv_obj_t* path_label = lv_label_create(page);
    lv_label_set_text(path_label, "Path:");
    lv_obj_set_width(path_label, 40);
    lv_obj_set_pos(path_label, 0, 28);
    lv_obj_add_style(path_label, &style_obj_primary, 0);
    lv_obj_set_style_text_align(path_label, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_color(path_label, COLOR_TEXT_GRAY, 0);
    g_log_file_path_label = lv_label_create(page);
    lv_obj_set_width(g_log_file_path_label, UI_CONTENT_W - 20);
    lv_obj_set_pos(g_log_file_path_label, 20, 28 + 12);
    lv_obj_add_style(g_log_file_path_label, &style_obj_primary, 0);
    lv_obj_set_style_text_color(g_log_file_path_label, COLOR_PRIMARY_LIGHT, 0);
    lv_label_set_long_mode(g_log_file_path_label, LV_LABEL_LONG_SCROLL);

    g_pages[UI_PAGE_LOGFILE] = page;
    _refresh_log_file_page();
}

/* Page switch */

/**
 * @brief Switch page
 * @param[in] page: Index of page
 * @retval
 * @note
 */
static void _switch_page(ui_page_t page) {
    if (page >= UI_PAGE_COUNT || page == g_current_page) return;

    if (g_pages[g_current_page]) {
        lv_obj_set_hidden(g_pages[g_current_page], true);
    }

    g_current_page = page;
    _refresh_header(page);

    if (g_pages[page]) {
        lv_obj_set_hidden(g_pages[page], false);
        switch (page) {
            case UI_PAGE_TERM:
                _refresh_term_page();
                break;
            case UI_PAGE_WIFI:
                _refresh_wifi_page();
                break;
            case UI_PAGE_QRCODE:
                _refresh_qr_page();
                break;
            case UI_PAGE_LOGFILE:
                _refresh_log_file_page();
                break;
            default:
                break;
        }
    }
}

/* Public API */

/**
 * @brief Initialize UI
 * @param[in] disp: Display object
 * @param[in] api_lock: API lock
 * @retval
 * @note
 */
void ui_init(lv_display_t* disp, _lock_t* api_lock) {
    g_api_lock = api_lock;

    lv_obj_t* scr = lv_display_get_screen_active(disp);
    lv_obj_set_style_bg_color(scr, COLOR_BG_DARK, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    _init_styles();

    _create_header(scr);
    _create_term_page(scr);
    _create_wifi_page(scr);
    _create_qr_page(scr);
    _create_log_file_page(scr);

    lv_obj_set_hidden(g_pages[UI_PAGE_WIFI], true);
    lv_obj_set_hidden(g_pages[UI_PAGE_QRCODE], true);
    lv_obj_set_hidden(g_pages[UI_PAGE_LOGFILE], true);
    g_current_page = UI_PAGE_TERM;
    _refresh_header(g_current_page);
}

/**
 * @brief Switch page
 * @param[in] page: Page to switch to
 * @retval
 * @note
 */
void ui_switch_page(ui_page_t page) {
    ui_lock_acquire();
    _switch_page(page);
    ui_lock_release();
}

/**
 * @brief Next page
 * @param
 * @retval
 * @note
 */
void ui_next_page(void) {
    if (g_current_page < UI_PAGE_COUNT - 1) {
        ui_switch_page(g_current_page + 1);
    }
}

/**
 * @brief Previous page
 * @param
 * @retval
 * @note
 */
void ui_prev_page(void) {
    if (g_current_page > 0) {
        ui_switch_page(g_current_page - 1);
    }
}

/**
 * @brief Get current page
 * @param
 * @retval Current page
 * @note
 */
ui_page_t ui_get_current_page(void) { return g_current_page; }

/**
 * @brief Add message to Term page
 * @param[in] msg: message
 * @retval
 * @note
 */
void ui_term_add(const char* msg) {
    ui_lock_acquire();

    strlcpy(g_term_buf[g_term_head], msg, UI_TERM_LINE_MAX_LEN);
    g_term_head = (g_term_head + 1) % UI_TERM_MAX_LINES;
    if (g_term_count < UI_TERM_MAX_LINES) g_term_count++;

    if (g_current_page == UI_PAGE_TERM) {
        _refresh_term_page();
    }

    ui_lock_release();
}

/**
 * @brief Update WiFi status
 * @param[in] mode: WiFi mode, if NULL then no update
 * @param[in] ssid: WiFi SSID, if NULL then no update
 * @param[in] pwd: WiFi password, if NULL then no update
 * @param[in] status: WiFi status, if NULL then no update
 * @param[in] ip: IP, if NULL then no update
 * @retval
 * @note QR code will update synchronously, because QR is an address link
 */
void ui_wifi_update(const char* mode, const char* ssid, const char* pwd, const char* status, const char* ip) {
    ui_lock_acquire();

    if (mode) strlcpy(g_wifi_mode, mode, sizeof(g_wifi_mode));
    if (ssid) strlcpy(g_wifi_ssid, ssid, sizeof(g_wifi_ssid));
    if (pwd) strlcpy(g_wifi_pwd, pwd, sizeof(g_wifi_pwd));
    if (status) strlcpy(g_wifi_status, status, sizeof(g_wifi_status));
    if (ip) strlcpy(g_wifi_ip, ip, sizeof(g_wifi_ip));

    if (g_current_page == UI_PAGE_WIFI) {
        _refresh_wifi_page();
    }

    char proto[] = "http://";
    strlcpy(g_qr_content, proto, sizeof(g_qr_content));
    strlcpy(g_qr_content + strlen(proto), ip, sizeof(g_qr_content) - strlen(proto));

    if (g_current_page == UI_PAGE_QRCODE) {
        _refresh_qr_page();
    }

    ui_lock_release();
}

/**
 * @brief Update QR code
 * @param[in] content: QR code content
 * @retval
 * @note
 */
void ui_qrcode_update(const char* content) {
    ui_lock_acquire();

    if (content) strlcpy(g_qr_content, content, sizeof(g_qr_content) - 1);

    if (g_current_page == UI_PAGE_QRCODE) {
        _refresh_qr_page();
    }

    ui_lock_release();
}

/**
 * @brief Update log file path
 * @param[in] path: log file path
 * @retval
 * @note
 */
void ui_log_file_update(const char* path) {
    ui_lock_acquire();

    strlcpy(g_log_file_path, path, sizeof(g_log_file_path));

    if (g_current_page == UI_PAGE_LOGFILE) {
        _refresh_log_file_page();
    }

    ui_lock_release();
}

/****************EOF****************/
