/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        sdo_client.h
* @author      zyd
* @version     v1.0.0
* @date        2026-09-29
* @brief       Implement a simple and fast SDO client
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#ifndef __SDO_CLIENT_H
#define __SDO_CLIENT_H

#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"

#include "nvs_opt.h"
#include "can_wrap.h"
#include "utils.h"
#include "remote_log.h"
#include "sdo_base.h"
#include "encrypt_api.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Timeout for sending messages, in milliseconds */
#define SDO_CLIENT_READ_TIMEOUT_MS (1000)
/* Timeout for receiving messages, in milliseconds  */
#define SDO_CLIENT_WRITE_TIMEOUT_MS (1000)

/* Stack size of main task */
#define SDO_CLIENT_TASK_STACK_SIZE (512 * 6)
/* Priority of main task */
#define SDO_CLIENT_TASK_PRIORITY (tskIDLE_PRIORITY + 8)
/* Core ID of main task */
#define SDO_CLIENT_TASK_CORE_ID APP_CPU_NUM
/* Name of main task */
#define SDO_CLIENT_TASK_NAME "sdo_client_task"

#define SDO_CLIENT_REQ_QUEUE_DEPTH (5)
#define SDO_CLIENT_REQ_QUEUE_INTERVAL_MS (10)

#define SDO_CLIENT_RX_FRAME_QUEUE_DEPTH (8)

/* Start main task(SDO client task) */
esp_err_t sdo_client_start(const sdo_client_req_t* config);
/* Request to read or write by SDO client */
esp_err_t sdo_client_request(const sdo_client_req_t* req);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
