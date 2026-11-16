/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        wifi_ctrl.h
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

#ifndef __WIFI_CTRL_H
#define __WIFI_CTRL_H

#include <string.h>
#include <arpa/inet.h>

#include "esp_check.h"
#include "esp_wifi.h"
#include "lwip/ip_addr.h"
#include "rom/ets_sys.h"

#include "nvs_opt.h"

#ifdef __cplusplus
extern "C" {
#endif

/* WiFi SSID (network name) to connect to or empty for Off. */
#define WIFI_CTRL_SSID ""
/* WiFi Password if WEP/WPA/WPA2 or empty if Open. */
#define WIFI_CTRL_PWD ""
/**
 * Set the Maximum retry to avoid station reconnecting to the softAP unlimited
 * when the softAP is really inexistent. Set -1 for no limit.
 */
#define WIFI_CTRL_RETRY_MAX (-1)

/* softAP SSID (network name) to create or empty for Off. */
#define WIFI_CTRL_AP_SSID "Eco-Tool-Suit"
/* softAP password for WPA2 or empty for Open. */
#define WIFI_CTRL_AP_PWD ""
/* Max number of the STA connects to softAP. */
#define WIFI_CTRL_AP_CONN_MAX (5)
/**
 * IP address that the ESP will assign to it's softAP interface.
 * You can use this IP to connect to this device after flashing.
 */
#define WIFI_CTRL_AP_IP_ADDR "192.168.4.1"
/* softAP channel for better connection performance. */
#define WIFI_CTRL_AP_CHANNEL (1)

/* WiFi SSID (network name) length, including null terminator */
#define WIFI_CTRL_SSID_LEN 32
/* WiFi Password length, including null terminator */
#define WIFI_CTRL_PWD_LEN 32

/* Set WiFi */
esp_err_t wifi_ctrl_set(const char* mode, const char* ap_ssid, const char* ap_passwd, const char* sta_ssid,
                        const char* sta_passwd);

/* Start WiFi */
esp_err_t wifi_ctrl_start(void);
/* Stop WiFi */
void wifi_ctrl_stop(void);

/**
 * @brief Update WiFi status function type
 * @param[in] mode: WiFi mode, if NULL then no update
 * @param[in] ssid: WiFi SSID, if NULL then no update
 * @param[in] pwd: WiFi password, if NULL then no update
 * @param[in] status: WiFi status, if NULL then no update
 * @param[in] ip: IP
 * @retval
 * @note For example, update the status on the display
 */
typedef void (*wifi_update_fn_t)(const char* mode, const char* ssid, const char* pwd, const char* status,
                                 const char* ip);

/* Register update Wifi status  function */
void wifi_ctrl_register_update_fn(wifi_update_fn_t fn);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
