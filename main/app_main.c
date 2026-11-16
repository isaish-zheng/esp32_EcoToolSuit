/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        app_main.c
* @author      zyd
* @version     v1.0.0
* @date        2026-07-27
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#include "esp_heap_caps.h"
#include "esp_chip_info.h"
#include "esp_system.h"
#include "esp_rom_sys.h"

#include "log_router.h"

#include "http_server.h"
#include "nvs_opt.h"
#include "wifi_ctrl.h"
#include "fat_fs.h"
#include "usb_callback.h"
#include "lvgl_port.h"
#include "ui.h"
#include "btn.h"
#include "led.h"
#include "sdo_client.h"
#include "can_wrap.h"
#include "can_bridge.h"

#if CONFIG_HEAP_TRACING_STANDALONE
#include "esp_heap_trace.h"
#define NUM_RECORDS 100
static heap_trace_record_t trace_record[NUM_RECORDS];
void init_heap_trace(void) {
    heap_trace_init_standalone(trace_record, NUM_RECORDS);
    heap_trace_start(HEAP_TRACE_LEAKS);
}
void print_heap_trace(void) {
    heap_trace_stop();
    heap_trace_dump();
}
#endif

/* Logging tag */
static const char* TAG = "app_main";

/* Log file path */
static char s_log_file_path[64] = {0};

static QueueHandle_t power_off_evt_queue = NULL;
static volatile bool s_is_power_off = false;

/* Maximum number of log rotation files, with IDs from 1 to this value */
#define LOG_MAX_FILES (3)
/* Mount path for the partition */
#define LOG_PATH_PREFIX FAT_FS_DISK_PATH ""

/* GPIO for check negative edge to power off */
#define POWER_OFF_PIN_NUM (14)

static void __attribute__((unused)) _test_sdo_client(void) {
#if CONFIG_HEAP_TRACING_STANDALONE
    init_heap_trace();
#endif

    remote_log_register_fn(ws_send_msg_async);

    for (int i = 0; i < 10; i++) {
        ESP_LOGW(TAG, "%d", i);

        /* Start SDO client */
        sdo_client_req_t sdo_client_cfg = {
            .id = 0,
            .cmd = SDO_CLIENT_REQ_CMD_START,
            .bitrate_kbps = 500,
            .nodeid = 0x7C,
        };
        if (ESP_OK != sdo_client_start(&sdo_client_cfg)) {
            ui_term_add("SDO client err.");
            ESP_LOGE(TAG, "Failed to start SDO client");
            continue;
        }
        ui_term_add("SDO client ok.");

        vTaskDelay(pdMS_TO_TICKS(2000));
        sdo_client_req_t sdo_client_req = {
            .id = 1,
            .cmd = SDO_CLIENT_REQ_CMD_READ,
            .nodeid = 0x7C,
            .index = 0x6440,
            .subindex = 0x02,
            .data = {0x00, 0x00, 0x00, 0x00},
        };
        sdo_client_request(&sdo_client_req);

        sdo_client_req.cmd = SDO_CLIENT_REQ_CMD_WRITE;
        sdo_client_req.data[0] = 0x90;
        sdo_client_req.data[1] = 0x11;
        sdo_client_req.data[2] = 0x00;
        sdo_client_req.data[3] = 0x00;
        sdo_client_request(&sdo_client_req);

        sdo_client_req.cmd = SDO_CLIENT_REQ_CMD_READ;
        sdo_client_request(&sdo_client_req);

        vTaskDelay(pdMS_TO_TICKS(5000));

        /* Print memory status information at startup */
        size_t internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        size_t internal_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
        ESP_LOGI(TAG, "Memory status:");
        ESP_LOGI(TAG, "  Internal RAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", internal_free,
                 internal_free / 1024.0, internal_largest, internal_largest / 1024.0);

#if CONFIG_SPIRAM
        size_t psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
        size_t psram_largest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
        ESP_LOGI(TAG, "  PSRAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", psram_free,
                 psram_free / 1024.0, psram_largest, psram_largest / 1024.0);
#endif
        
        
        sdo_client_req.id = 0;
        sdo_client_req.cmd = SDO_CLIENT_REQ_CMD_STOP;
        sdo_client_request(&sdo_client_req);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

#if CONFIG_HEAP_TRACING_STANDALONE
    print_heap_trace();
#endif
}

static void __attribute__((unused)) _test_uds_flash() {
#if CONFIG_HEAP_TRACING_STANDALONE
    init_heap_trace();
#endif

    remote_log_register_fn(ws_send_msg_async);

    for (int i = 0; i < 10; i++) {
        ESP_LOGW(TAG, "%d", i);

        /* Start flash */
        static eco_flash_config_t flash_cfg = {
            .filepath = "/disk/ccp/SC_KZQ_EV2274A_4_1.mot",
            .bitrate_kbps = 500,
            .txid = 0x791,
            .rxid = 0x799,
            .auxid = 0x7DF,
        };
        if (ESP_OK != eco_uds_flash_start(&flash_cfg)) {
            ui_term_add("Flash err.");
            ESP_LOGE(TAG, "Failed to start flash");
            continue;
        }
        ui_term_add("Flash ok.");

        /* Print memory status information at startup */
        size_t internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        size_t internal_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
        ESP_LOGI(TAG, "Memory status:");
        ESP_LOGI(TAG, "  Internal RAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", internal_free,
                 internal_free / 1024.0, internal_largest, internal_largest / 1024.0);

#if CONFIG_SPIRAM
        size_t psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
        size_t psram_largest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
        ESP_LOGI(TAG, "  PSRAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", psram_free,
                 psram_free / 1024.0, psram_largest, psram_largest / 1024.0);
#endif

        vTaskDelay(pdMS_TO_TICKS(12000));
    }

#if CONFIG_HEAP_TRACING_STANDALONE
    print_heap_trace();
#endif
}

static void __attribute__((unused)) _test_ccp_flash() {
#if CONFIG_HEAP_TRACING_STANDALONE
    init_heap_trace();
#endif

    remote_log_register_fn(ws_send_msg_async);

    for (int i = 0; i < 10; i++) {
        ESP_LOGW(TAG, "%d", i);

        /* Start flash */
        static eco_flash_config_t flash_cfg = {
            .filepath = "/disk/ccp/SC_KZQ_EV2274A_4_1.mot",
            .bitrate_kbps = 500,
            .txid = 0x100,
            .rxid = 0x101,
            .auxid = 0x235,
        };
        if (ESP_OK != eco_ccp_flash_start(&flash_cfg)) {
            ui_term_add("Flash err.");
            ESP_LOGE(TAG, "Failed to start flash");
            continue;
        }
        ui_term_add("Flash ok.");

        /* Print memory status information at startup */
        size_t internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        size_t internal_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
        ESP_LOGI(TAG, "Memory status:");
        ESP_LOGI(TAG, "  Internal RAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", internal_free,
                 internal_free / 1024.0, internal_largest, internal_largest / 1024.0);

#if CONFIG_SPIRAM
        size_t psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
        size_t psram_largest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
        ESP_LOGI(TAG, "  PSRAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", psram_free,
                 psram_free / 1024.0, psram_largest, psram_largest / 1024.0);
#endif

        vTaskDelay(pdMS_TO_TICKS(12000));
    }

#if CONFIG_HEAP_TRACING_STANDALONE
    print_heap_trace();
#endif
}

static void __attribute__((unused)) _test_http_server() {
#if CONFIG_HEAP_TRACING_STANDALONE
    init_heap_trace();
#endif

    remote_log_register_fn(ws_send_msg_async);

    for (int i = 0; i < 10; i++) {
        ESP_LOGW(TAG, "%d", i);

        /* Start the http server */
        if (ESP_OK != http_server_start(FAT_FS_DISK_PATH)) {
            ui_term_add("HTTP server err.");
            ESP_LOGE(TAG, "Failed to start HTTP server");
            http_server_stop();
            continue;
        }
        ui_term_add("HTTP server ok.");

        /* Print memory status information at startup */
        size_t internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        size_t internal_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
        ESP_LOGI(TAG, "Memory status:");
        ESP_LOGI(TAG, "  Internal RAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", internal_free,
                 internal_free / 1024.0, internal_largest, internal_largest / 1024.0);

#if CONFIG_SPIRAM
        size_t psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
        size_t psram_largest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
        ESP_LOGI(TAG, "  PSRAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", psram_free,
                 psram_free / 1024.0, psram_largest, psram_largest / 1024.0);
#endif

        vTaskDelay(pdMS_TO_TICKS(2000));
        http_server_stop();
    }

#if CONFIG_HEAP_TRACING_STANDALONE
    print_heap_trace();
#endif
}

static void __attribute__((unused)) _test_can_wrap() {
#if CONFIG_HEAP_TRACING_STANDALONE
    init_heap_trace();
#endif

    for (int i = 0; i < 10; i++) {
        ESP_LOGW(TAG, "%d", i);

        /* Create the CAN wrapper */
        if (ESP_OK != can_wrap_create(250000)) {
            ui_term_add("CAN wrapper err.");
            ESP_LOGE(TAG, "Failed to create CAN wrapper");
            can_wrap_delete();
            continue;
        }
        ui_term_add("CAN wrapper ok.");

        /* Print memory status information at startup */
        size_t internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        size_t internal_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
        ESP_LOGI(TAG, "Memory status:");
        ESP_LOGI(TAG, "  Internal RAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", internal_free,
                 internal_free / 1024.0, internal_largest, internal_largest / 1024.0);

#if CONFIG_SPIRAM
        size_t psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
        size_t psram_largest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
        ESP_LOGI(TAG, "  PSRAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", psram_free,
                 psram_free / 1024.0, psram_largest, psram_largest / 1024.0);
#endif

        vTaskDelay(pdMS_TO_TICKS(2000));
        can_wrap_delete();
    }

#if CONFIG_HEAP_TRACING_STANDALONE
    print_heap_trace();
#endif
}

static void __attribute__((unused)) _test_ws_send_msg_async() {
#if CONFIG_HEAP_TRACING_STANDALONE
    init_heap_trace();
#endif

    for (int i = 0; i < 100; i++) {
        ESP_LOGW(TAG, "%d", i);

        const char *msg = "Hello, world!";
        ws_send_msg_async(msg);

        /* Print memory status information at startup */
        size_t internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        size_t internal_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
        ESP_LOGI(TAG, "Memory status:");
        ESP_LOGI(TAG, "  Internal RAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", internal_free,
                 internal_free / 1024.0, internal_largest, internal_largest / 1024.0);

#if CONFIG_SPIRAM
        size_t psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
        size_t psram_largest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
        ESP_LOGI(TAG, "  PSRAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", psram_free,
                 psram_free / 1024.0, psram_largest, psram_largest / 1024.0);
#endif

        vTaskDelay(pdMS_TO_TICKS(2));
    }

#if CONFIG_HEAP_TRACING_STANDALONE
    print_heap_trace();
#endif
}

static void __attribute__((unused)) _test_ws_send_data_async() {
#if CONFIG_HEAP_TRACING_STANDALONE
    init_heap_trace();
#endif
    const char* msg = "Hello, world!";
    
    for (int i = 0; i < 100000; i++) {
        // ESP_LOGW(TAG, "%d", i);

        char* buf = heap_caps_calloc(2048, sizeof(char), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        memcpy(buf, msg, strlen(msg));
        buf[998] = 'E';
        buf[999] = '\0';
        ws_send_data_async((uint8_t*)buf, 1000, false);
        // free(buf);

        /* Print memory status information at startup */
//         size_t internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
//         size_t internal_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
//         ESP_LOGI(TAG, "Memory status:");
//         ESP_LOGI(TAG, "  Internal RAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", internal_free,
//                  internal_free / 1024.0, internal_largest, internal_largest / 1024.0);

// #if CONFIG_SPIRAM
//         size_t psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
//         size_t psram_largest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
//         ESP_LOGI(TAG, "  PSRAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", psram_free,
//                  psram_free / 1024.0, psram_largest, psram_largest / 1024.0);
// #endif

        vTaskDelay(pdMS_TO_TICKS(10));
    }

#if CONFIG_HEAP_TRACING_STANDALONE
    print_heap_trace();
#endif
}

static void __attribute__((unused)) _test_can_brg() {
#if CONFIG_HEAP_TRACING_STANDALONE
    init_heap_trace();
#endif

    for (int i = 0; i < 10; i++) {
        ESP_LOGW(TAG, "%d", i);

        static can_brg_config_t cfg = {
            .bitrate_kbps = 500,
        };
        remote_log_register_fn(ws_send_msg_async);
        can_brg_start(&cfg);
        vTaskDelay(pdMS_TO_TICKS(1000));
        can_brg_stop();
        remote_log_register_fn(NULL);
        vTaskDelay(pdMS_TO_TICKS(1000));

        /* Print memory status information at startup */
        size_t internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        size_t internal_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
        ESP_LOGI(TAG, "Memory status:");
        ESP_LOGI(TAG, "  Internal RAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", internal_free,
                 internal_free / 1024.0, internal_largest, internal_largest / 1024.0);

#if CONFIG_SPIRAM
        size_t psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
        size_t psram_largest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
        ESP_LOGI(TAG, "  PSRAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", psram_free,
                 psram_free / 1024.0, psram_largest, psram_largest / 1024.0);
#endif
    }

#if CONFIG_HEAP_TRACING_STANDALONE
    print_heap_trace();
#endif
}

static void IRAM_ATTR _power_off_handler(void* arg) {
    s_is_power_off = true;
    uint32_t value = 1;
    xQueueSendFromISR(power_off_evt_queue, &value, NULL);
}

static void _power_off_task(void* arg) {
    ESP_LOGW(TAG, "Task '%s' started on core %d", __FUNCTION__, xPortGetCoreID());

    for (;;) {
        uint32_t value = 0;
        if (xQueueReceive(power_off_evt_queue, &value, portMAX_DELAY)) {
            if (value == 1) {
                led_status_preempt_start(LED_STATUS_BLINK_POWER_OFF);
                ESP_LOGI(TAG, "Power off");
                ui_switch_page(UI_PAGE_TERM);
                ui_term_add("Power off! Don't  operate!");
                http_server_stop();
                wifi_ctrl_stop();
                esp_log_delete_router(s_log_file_path);
                fat_fs_unmount();
            }
        }
    }
}

void app_main(void) {
    /* Power off event handle */

    power_off_evt_queue = xQueueCreate(1, sizeof(uint32_t));
    if (!power_off_evt_queue) {
        ESP_LOGE(TAG, "Failed to create power off event queue");
        return;
    }
    if (pdTRUE != xTaskCreatePinnedToCore(_power_off_task, "power_off_task", 1024 * 3, NULL, 10, NULL, APP_CPU_NUM)) {
        ESP_LOGE(TAG, "Failed to create power off task");
        return;
    }

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << POWER_OFF_PIN_NUM),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE,
    };
    gpio_config(&io_conf);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(POWER_OFF_PIN_NUM, _power_off_handler, NULL);

    /* LED status */

    if (ESP_OK != led_init()) {
        return;
    }
    led_status_start(LED_STATUS_BLINK_STARTING);
    vTaskDelay(pdMS_TO_TICKS(2000));
    led_status_stop(LED_STATUS_BLINK_STARTING);

    if (s_is_power_off) {
        return;
    }

    led_status_start(LED_STATUS_BLINK_RUNNING);

    // esp_log_level_set("*", ESP_LOG_DEBUG);
    // esp_log_level_set("*", ESP_LOG_INFO);

    ESP_LOGW(TAG, "Task '%s' started on core %d", __FUNCTION__, xPortGetCoreID());

    /* Start info */

    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);
    ESP_LOGI(TAG, "Chip model: %d, Cores: %d", chip_info.model, chip_info.cores);

    soc_reset_reason_t reason = esp_rom_get_reset_reason(0);
    ESP_LOGI(TAG, "Reset reason: 0x%02X", reason);

    /* Start system */

    esp_err_t ret = ESP_OK;

    /* Initialize LVGL port */
    if (ESP_OK != lvgl_port_init()) {
        ESP_LOGE(TAG, "Failed to initialize LVGL port, exit");
        return;
    }
    ui_init(lvgl_get_display(), lvgl_get_api_lock());
    ui_term_add("Start system ...");

    /* Initialize buttons */
    if (ESP_OK != btn_init()) {
        ESP_LOGE(TAG, "Failed to initialize buttons, exit");
        ui_term_add("Buttons err.");
        return;
    }
    ui_term_add("Buttons ok.");

    /* Initialize NVS */
    if (ESP_OK != nvs_opt_init()) {
        ESP_LOGE(TAG, "Failed to initialize NVS, exit");
        ui_term_add("NVS err.");
        return;
    }
    ui_term_add("NVS ok.");

    /* Initialize fatfs */
    if (ESP_OK != fat_fs_init()) {
        ESP_LOGE(TAG, "Failed to initialize fatfs, exit");
        ui_term_add("FatFS err.");
        return;
    }
    uint32_t invalid = 0;
    if (0 == fs_scan_root(&invalid) && invalid > 0) {
        ESP_LOGE(TAG, "Found %lu invalid entries in fatfs root directory, will format", invalid);
        ui_term_add("FatFS err. formating");
        if (ESP_OK != fat_fs_format()) {
            ui_term_add("FatFS err.");
            return;
        }
    }
    ui_term_add("FatFS ok.");

    /* Log to file */
    if (false) {
        uint8_t logid = 0;
        size_t logid_len = sizeof(logid);
        ret = nvs_opt_get(NVS_TYPE_U8, "logid", &logid, &logid_len);
        if (ret == ESP_OK) {
            if (logid >= LOG_MAX_FILES) {
                logid = 1;
            } else {
                logid++;
            }
        } else {
            logid = 1;
        }

        snprintf(s_log_file_path, sizeof(s_log_file_path), LOG_PATH_PREFIX "/log%d.txt", logid);

        ret = esp_log_router_to_file(s_log_file_path, NULL, ESP_LOG_INFO);
        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "Log to file: %s", s_log_file_path);
            nvs_opt_set(NVS_TYPE_U8, "logid", &logid, sizeof(logid));
            ui_log_file_update(s_log_file_path + strlen(LOG_PATH_PREFIX));

            char temp[64] = {0};
            snprintf(temp, sizeof(temp), "Log file %d ok.", logid);
            ui_term_add(temp);
        } else {
            ESP_LOGW(TAG, "Failed to log to file: (%s)", esp_err_to_name(ret));
            ui_term_add("Log file err.");
        }
    } else {
        ui_term_add("Log file disabled.");
    }

    /* Start Wi-Fi*/
    wifi_ctrl_register_update_fn(ui_wifi_update);
    if (ESP_OK != wifi_ctrl_start()) {
        ESP_LOGE(TAG, "Failed to start WiFi, exit");
        ui_term_add("WiFi err.");
        return;
    }
    ui_term_add("WiFi ok.");

    /* Start the http server */
    if (ESP_OK != http_server_start(FAT_FS_DISK_PATH)) {
        ui_term_add("HTTP server err.");
        ESP_LOGE(TAG, "Failed to start HTTP server, exit");
        return;
    }
    ui_term_add("HTTP server ok.");

    /* USB MSC initialization */
    if (btn_is_en_msc()) {
        ui_term_add("USB MSC enabled.");
        usb_msc_init();
    } else {
        ui_term_add("USB MSC disabled.");
    }

    /* Print memory status information at startup */
    size_t internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    size_t internal_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
    ESP_LOGI(TAG, "Memory status:");
    ESP_LOGI(TAG, "  Internal RAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", internal_free,
             internal_free / 1024.0, internal_largest, internal_largest / 1024.0);

#if CONFIG_SPIRAM
    size_t psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    size_t psram_largest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
    ESP_LOGI(TAG, "  PSRAM: free %u bytes (%.1f KB), largest block: %u bytes (%.1f KB)", psram_free,
             psram_free / 1024.0, psram_largest, psram_largest / 1024.0);
#endif
    
    vTaskDelay(pdMS_TO_TICKS(10000));
    // _test_sdo_client();
    // _test_uds_flash();
    // _test_ccp_flash();
    // _test_http_server();
    // _test_can_wrap();
    // _test_ws_send_msg_async();
    // _test_ws_send_data_async();
    // _test_can_brg();
}

/****************EOF****************/
