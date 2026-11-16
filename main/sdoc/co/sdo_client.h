/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        sdo_client.h
* @author      zyd
* @version     v1.0.0
* @date        2026-09-14
* @brief       Used CANopennode to create a simple and fast SDO client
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

#include "CANopen.h"
#include "301/CO_SDOclient.h"
#include "OD.h"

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
/* Interval between SDO read poll */
#define SDO_CLIENT_READ_POLL_INTERVAL_MS (5)
/* Timeout for receiving messages, in milliseconds  */
#define SDO_CLIENT_WRITE_TIMEOUT_MS (1000)
/* Interval between SDO write poll */
#define SDO_CLIENT_WRITE_POLL_INTERVAL_MS (5)

/* Stack size of main task */
#define SDO_CLIENT_TASK_STACK_SIZE (1024 * 3)
/* Priority of main task */
#define SDO_CLIENT_TASK_PRIORITY (tskIDLE_PRIORITY + 8)
/* Core ID of main task */
#define SDO_CLIENT_TASK_CORE_ID APP_CPU_NUM
/* Name of main task */
#define SDO_CLIENT_TASK_NAME "sdo_client_task"
/* Timeout for main task to wait for notification */
#define SDO_CLIENT_TASK_WAIT_NOTIFY_TIMEOUT_MS (1000)

/* Stack size of poll task */
#define CANOPEN_POLL_TASK_STACK_SIZE (1024 * 3)
/* Priority of canopen poll task */
#define CANOPEN_POLL_TASK_PRIORITY (tskIDLE_PRIORITY + 10)
/* Core ID of canopen poll task */
#define CANOPEN_POLL_TASK_CORE_ID APP_CPU_NUM
/* Name of canopen poll task */
#define CANOPEN_POLL_TASK_NAME "co_poll_task"
/* Interval between canopen poll */
#define CANOPEN_POLL_INTERVAL_MS (5)

#define SDO_CLIENT_REQ_QUEUE_LEN (5)
#define SDO_CLIENT_REQ_QUEUE_INTERVAL_MS (10)

/* Start main task(SDO client task) */
esp_err_t sdo_client_start(const sdo_client_req_t* config);
/* Request to read or write by SDO client */
esp_err_t sdo_client_request(const sdo_client_req_t* req);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
