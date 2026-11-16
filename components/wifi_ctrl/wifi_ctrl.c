/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        wifi_ctrl.c
* @author      zyd
* @version     v1.0.0
* @date        2026-07-27
* @brief       Config the Wi-Fi and start
******************************************************************************
* @note
*   2026-07-27 v1.0.0 zyd:
      - Initial version, add unlimited reconnection feature.
      - Add .h file.
******************************************************************************
* @attention
*   Modified from the Espressif example
******************************************************************************
*/

/* SPDX-FileCopyrightText: 2022-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "wifi_ctrl.h"

/* Logging tag */
static const char* TAG = "wifi_ctrl";

/* Wifi status update function, should register it by wifi_ctrl_register_update_fn */
static wifi_update_fn_t s_wifi_update_fn = NULL;

/* Number of reconnections to the AP */
static int s_retry_num = 0;

/**
 * @brief Call it to update the WiFi status
 * @param[in] mode: WiFi mode, if NULL then no update
 * @param[in] ssid: WiFi SSID, if NULL then no update
 * @param[in] pwd: WiFi password, if NULL then no update
 * @param[in] status: WiFi status, if NULL then no update
 * @param[in] ip: IP, if NULL then no update
 * @retval
 * @note If s_wifi_update_fn is valid, cound update the status about WiFi, e.g. on the display
 */
static void _update_wifi_status(const char* mode, const char* ssid, const char* pwd, const char* status,
                                const char* ip) {
    if (s_wifi_update_fn) {
        s_wifi_update_fn(mode, ssid, pwd, status, ip);
    }
}

/**
 * @brief Handle WiFi events
 * @param[in] arg: The event handler argument
 * @param[in] event_base: The event base
 * @param[in] event_id: The event ID
 * @param[in] event_data: The event data
 * @retval
 * @note
 */
static void _event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        // ESP_LOGI(TAG, "connect to the AP fail");
        _update_wifi_status("STA", NULL, NULL, "Disconnected", "");
        if (WIFI_CTRL_RETRY_MAX <= 0) {
            esp_wifi_connect();
            s_retry_num = 0;
            // ESP_LOGI(TAG, "retry to connect to the AP");
            _update_wifi_status("STA", NULL, NULL, "Reconnecting", "");
        } else if (s_retry_num < WIFI_CTRL_RETRY_MAX) {
            esp_wifi_connect();
            s_retry_num++;
            // ESP_LOGI(TAG, "retry to connect to the AP");
            _update_wifi_status("STA", NULL, NULL, "Reconnecting", "");
        }
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_AP_STACONNECTED) {
        wifi_event_ap_staconnected_t* event = (wifi_event_ap_staconnected_t*)event_data;
        ESP_LOGI(TAG, "station " MACSTR " join, AID=%d", MAC2STR(event->mac), event->aid);
        _update_wifi_status("AP", NULL, NULL, "Connected", WIFI_CTRL_AP_IP_ADDR);
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_AP_STADISCONNECTED) {
        wifi_event_ap_stadisconnected_t* event = (wifi_event_ap_stadisconnected_t*)event_data;
        ESP_LOGI(TAG, "station " MACSTR " leave, AID=%d", MAC2STR(event->mac), event->aid);
        _update_wifi_status("AP", NULL, NULL, "Waiting for connection", "");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*)event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        char ip[16] = {0};
        inet_ntoa_r(event->ip_info.ip, ip, sizeof(ip));
        _update_wifi_status("STA", NULL, NULL, "Connected", ip);
    }
}

/**
 * @brief Initialize WiFi softAP and set ip
 * @param[in] wifi_netif: Network interface
 * @param[in] ssid: WiFi SSID
 * @param[in] password: WiFi password
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _init_softap(esp_netif_t* wifi_netif, char* ssid, char* password) {
    esp_err_t ret = ESP_OK;

    if (strcmp(WIFI_CTRL_AP_IP_ADDR, "192.168.4.1")) {
        esp_netif_ip_info_t ip;
        memset(&ip, 0, sizeof(esp_netif_ip_info_t));
        ip.ip.addr = ipaddr_addr(WIFI_CTRL_AP_IP_ADDR);
        ip.gw.addr = ipaddr_addr(WIFI_CTRL_AP_IP_ADDR);
        ip.netmask.addr = ipaddr_addr("255.255.255.0");
        ESP_GOTO_ON_ERROR(esp_netif_dhcps_stop(wifi_netif), init_softap_end, TAG, "esp_netif_dhcps_stop failed");
        ESP_GOTO_ON_ERROR(esp_netif_set_ip_info(wifi_netif, &ip), init_softap_end, TAG, "esp_netif_set_ip_info failed");
        ESP_GOTO_ON_ERROR(esp_netif_dhcps_start(wifi_netif), init_softap_end, TAG, "esp_netif_dhcps_start failed");
    }
    wifi_config_t wifi_config;
    memset(&wifi_config, 0, sizeof(wifi_config_t));
    snprintf((char*)wifi_config.ap.ssid, WIFI_CTRL_SSID_LEN, "%s", ssid);
    wifi_config.ap.ssid_len = strlen((char*)wifi_config.ap.ssid);
    snprintf((char*)wifi_config.ap.password, WIFI_CTRL_PWD_LEN, "%s", password);
    wifi_config.ap.max_connection = WIFI_CTRL_AP_CONN_MAX;
    wifi_config.ap.authmode = WIFI_AUTH_WPA_WPA2_PSK;
    if (strlen(password) == 0) {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }
    if (WIFI_CTRL_AP_CHANNEL > 0) {
        int channel = WIFI_CTRL_AP_CHANNEL;
        wifi_config.ap.channel = channel;
    }

    ESP_GOTO_ON_ERROR(esp_wifi_set_config(ESP_IF_WIFI_AP, &wifi_config), init_softap_end, TAG, "esp_wifi_set_config failed");

    ESP_LOGI(TAG, "wifi_init_softap finished. SSID:%s password:%s", ssid, password);
    _update_wifi_status("AP", ssid, password, "Waiting for connection", WIFI_CTRL_AP_IP_ADDR);

init_softap_end:
    return ret;
}

/**
 * @brief Initialize WiFi station 
 * @param[in] wifi_netif: Network interface
 * @param[in] ssid: WiFi SSID to connect to
 * @param[in] password: WiFi password
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _init_sta(esp_netif_t* wifi_netif, char* ssid, char* password) {
    esp_err_t ret = ESP_OK;

    wifi_config_t wifi_config;
    memset(&wifi_config, 0, sizeof(wifi_config_t));
    snprintf((char*)wifi_config.sta.ssid, WIFI_CTRL_SSID_LEN, "%s", ssid);
    snprintf((char*)wifi_config.sta.password, WIFI_CTRL_PWD_LEN, "%s", password);

    ESP_GOTO_ON_ERROR(esp_wifi_set_config(ESP_IF_WIFI_STA, &wifi_config), init_sta_end, TAG, "esp_wifi_set_config failed");

    ESP_LOGI(TAG, "wifi_init_sta finished.");
    ESP_LOGI(TAG, "connect to ap SSID:%s password:%s", ssid, password);
    _update_wifi_status("STA", ssid, password, "Connecting", "");

init_sta_end:
    return ret;
}

/**
 * @brief Set WiFi
 * @param[in] mode: String of WiFi mode, "ap", "sta", "apsta"
 * @param[in] ap_ssid: String of WiFi AP SSID to create or empty for Off
 * @param[in] ap_passwd: String of WiFi AP password or empty for Open
 * @param[in] sta_ssid: String of WiFi STA SSID to connect to or empty for Off
 * @param[in] sta_passwd: String of WiFi STA password or empty if Open
 * @retval A value of type esp_err_t
 * @note If this function called, have to restart to take effect.
 */
esp_err_t wifi_ctrl_set(const char* mode, const char* ap_ssid, const char* ap_passwd, const char* sta_ssid,
                        const char* sta_passwd) {
    if (!strcmp(mode, "ap")) {
        nvs_opt_set(NVS_TYPE_STR, "wifimode", "ap", strlen("ap"));
    } else if (!strcmp(mode, "sta")) {
        nvs_opt_set(NVS_TYPE_STR, "wifimode", "sta", strlen("sta"));
    } else if (!strcmp(mode, "apsta")) {
        nvs_opt_set(NVS_TYPE_STR, "wifimode", "apsta", strlen("apsta"));
    } else {
        return ESP_FAIL;
    }

    nvs_opt_set(NVS_TYPE_STR, "apssid", ap_ssid, strlen(ap_ssid));
    nvs_opt_set(NVS_TYPE_STR, "appasswd", ap_passwd, strlen(ap_passwd));
    nvs_opt_set(NVS_TYPE_STR, "stassid", sta_ssid, strlen(sta_ssid));
    nvs_opt_set(NVS_TYPE_STR, "stapasswd", sta_passwd, strlen(sta_passwd));
    return ESP_OK;
}

/**
 * @brief Start WiFi
 * @param
 * @retval A value of type esp_err_t
 * @note
 */
esp_err_t wifi_ctrl_start(void) {
    esp_err_t ret = ESP_OK;
    
    // Initialize networking stack
    ESP_GOTO_ON_ERROR(esp_netif_init(), wifi_ctrl_run_end, TAG, "esp_netif_init failed");
    // Create default event loop needed by the  main app
    ESP_GOTO_ON_ERROR(esp_event_loop_create_default(), wifi_ctrl_run_end, TAG, "esp_event_loop_create_default failed");

    wifi_mode_t mode = WIFI_MODE_NULL;
    esp_netif_t* wifi_ap_netif = NULL;
    esp_netif_t* wifi_sta_netif = NULL;

    char str[WIFI_CTRL_PWD_LEN] = "";
    size_t str_size = sizeof(str);
    char ap_ssid[WIFI_CTRL_SSID_LEN] = "";
    char ap_passwd[WIFI_CTRL_PWD_LEN] = "";
    char sta_ssid[WIFI_CTRL_SSID_LEN] = "";
    char sta_passwd[WIFI_CTRL_PWD_LEN] = "";

    ret = nvs_opt_get(NVS_TYPE_STR, "wifimode", str, &str_size);
    if (ret == ESP_OK) {
        if (!strcmp(str, "ap")) {
            mode = WIFI_MODE_AP;
        } else if (!strcmp(str, "sta")) {
            mode = WIFI_MODE_STA;
        } else if (!strcmp(str, "apsta")) {
            mode = WIFI_MODE_APSTA;
        }
    } else {
        strcpy(ap_ssid, WIFI_CTRL_AP_SSID);
        strcpy(ap_passwd, WIFI_CTRL_AP_PWD);
        strcpy(sta_ssid, WIFI_CTRL_SSID);
        strcpy(sta_passwd, WIFI_CTRL_PWD);
    }

    if (mode & WIFI_MODE_AP) {
        str_size = sizeof(str);
        ret = nvs_opt_get(NVS_TYPE_STR, "apssid", str, &str_size);
        if (ret == ESP_OK) {
            strcpy(ap_ssid, str);
        }

        str_size = sizeof(str);
        ret = nvs_opt_get(NVS_TYPE_STR, "appasswd", str, &str_size);
        if (ret == ESP_OK) {
            strcpy(ap_passwd, str);
        }
    }

    if (mode & WIFI_MODE_STA) {
        str_size = sizeof(str);
        ret = nvs_opt_get(NVS_TYPE_STR, "stassid", str, &str_size);
        if (ret == ESP_OK) {
            strcpy(sta_ssid, str);
        }

        str_size = sizeof(str);
        ret = nvs_opt_get(NVS_TYPE_STR, "stapasswd", str, &str_size);
        if (ret == ESP_OK) {
            strcpy(sta_passwd, str);
        }
    }

    if (strlen(ap_ssid) && strlen(sta_ssid)) {
        mode = WIFI_MODE_APSTA;
        wifi_ap_netif = esp_netif_create_default_wifi_ap();
        wifi_sta_netif = esp_netif_create_default_wifi_sta();
        ESP_GOTO_ON_FALSE(wifi_ap_netif && wifi_sta_netif, ESP_FAIL, wifi_ctrl_run_end, TAG,
                          "Failed to create AP or STA netif");
    } else if (strlen(ap_ssid)) {
        mode = WIFI_MODE_AP;
        wifi_ap_netif = esp_netif_create_default_wifi_ap();
        ESP_GOTO_ON_FALSE(wifi_ap_netif, ESP_FAIL, wifi_ctrl_run_end, TAG, "Failed to create AP netif");
    } else if (strlen(sta_ssid)) {
        mode = WIFI_MODE_STA;
        wifi_sta_netif = esp_netif_create_default_wifi_sta();
        ESP_GOTO_ON_FALSE(wifi_sta_netif, ESP_FAIL, wifi_ctrl_run_end, TAG, "Failed to create STA netif");
    }

    ret = ESP_OK;

    ESP_GOTO_ON_FALSE(mode != WIFI_MODE_NULL, ESP_FAIL, wifi_ctrl_run_end, TAG,
                      "Neither AP or STA have been configured. WiFi will be off.");

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_GOTO_ON_ERROR(esp_wifi_init(&cfg), wifi_ctrl_run_end, TAG, "esp_wifi_init failed");
    ESP_GOTO_ON_ERROR(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &_event_handler, NULL), wifi_ctrl_run_end, TAG, "esp_event_handler_register failed");
    ESP_GOTO_ON_ERROR(esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, &_event_handler, NULL), wifi_ctrl_run_end, TAG, "esp_event_handler_register failed");
    ESP_GOTO_ON_ERROR(esp_wifi_set_mode(mode), wifi_ctrl_run_end, TAG, "esp_wifi_set_mode failed");
    ESP_GOTO_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_FLASH), wifi_ctrl_run_end, TAG, "esp_wifi_set_storage failed");
    if (mode & WIFI_MODE_AP) {
        ESP_GOTO_ON_ERROR(_init_softap(wifi_ap_netif, ap_ssid, ap_passwd), wifi_ctrl_run_end, TAG, "_init_softap failed");
    }

    if (mode & WIFI_MODE_STA) {
        ESP_GOTO_ON_ERROR(_init_sta(wifi_sta_netif, sta_ssid, sta_passwd), wifi_ctrl_run_end, TAG, "_init_sta failed");
    }
    ESP_GOTO_ON_ERROR(esp_wifi_start(), wifi_ctrl_run_end, TAG, "esp_wifi_start failed");

wifi_ctrl_run_end:
    return ret;
}

/**
 * @brief Stop WiFi
 * @param
 * @retval
 * @note
 */
void wifi_ctrl_stop(void) { esp_wifi_stop(); }

/**
 * @brief Register update Wifi status  function
 * @param[in] fn: Fuction of update WiFi status, NULL means unregister
 * @retval
 * @note After register a valid function, it will be called in _update_wifi_status
 */
void wifi_ctrl_register_update_fn(wifi_update_fn_t fn) {
    s_wifi_update_fn = fn;
}

/****************EOF****************/
