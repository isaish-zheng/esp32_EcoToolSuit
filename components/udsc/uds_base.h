/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        uds_base.h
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

#ifndef __UDS_BASE_H
#define __UDS_BASE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "esp_heap_caps.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "sdkconfig.h"

#include "utils.h"
#include "can_wrap.h"
#include "uds_type.h"

/* Create UDS object and link it to isotp */
esp_err_t uds_create(const uds_config_t* config, uds_handle_t* out_handle);

/* Delete UDS object */
void uds_delete(uds_handle_t handle);

/* UDS set functional addressing enable or disable */
esp_err_t uds_set_functional_addressing(uds_handle_t handle, bool enable);

/* UDS send request message */
esp_err_t uds_send_request(uds_handle_t handle, uint8_t sid, const uint8_t* sub_func, bool spr, const uint8_t* data,
                           uint32_t size, uds_msg_t* req);

/* UDS wait for response of request */
uds_nrc_t uds_wait_response(uds_handle_t handle, const uds_msg_t* req, uds_msg_t* res);

/* UDS clear message but not free any */
void uds_clear_msg(uds_msg_t* msg);

/* Print data in hex format like [lead] XX XX XX XX ... */
void uds_print_data(const char* lead, const uint8_t* data, uint32_t start, uint32_t len);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
