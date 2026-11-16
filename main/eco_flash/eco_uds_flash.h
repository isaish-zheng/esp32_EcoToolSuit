/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        eco_uds_flash.h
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

#ifndef __ECO_UDS_FLASH_H
#define __ECO_UDS_FLASH_H

#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

#include "nvs_opt.h"
#include "utils.h"
#include "can_wrap.h"
#include "remote_log.h"
#include "srecord.h"
#include "uds_svc.h"
#include "eco_base.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Preset erase and write sections array capacity for srecord file parsing */
#define ECO_UDS_FLASH_PRESET_EW_SECTIONS_CAPACITY (8)

/* Timeout for sending messages, in milliseconds */
#define ECO_UDS_FLASH_SEND_MSG_TIMEOUT_MS (5000)
/* Timeout for receiving messages, in milliseconds  */
#define ECO_UDS_FLASH_RECV_MSG_TIMEOUT_MS (10000)

/* Max size of an UDS request message as a copy of TP layer, in bytes.
   TP layer will also create sending buffer of this size */
#define ECO_UDS_FLASH_TX_BUFFER_MAX (4096)
/* Max size of an UDS response message as a copy of TP layer, in bytes.
   TP layer will also create receiving buffer of this size */
#define ECO_UDS_FLASH_RX_BUFFER_MAX (4096)

/* Stack size of flash task */
#define ECO_UDS_FLASH_TASK_STACK_SIZE (512 * 6)
/* Priority of flash task */
#define ECO_UDS_FLASH_TASK_PRIORITY (tskIDLE_PRIORITY + 8)
/* Core ID of flash task */
#define ECO_UDS_FLASH_TASK_CORE_ID APP_CPU_NUM
/* Name of flash task */
#define ECO_UDS_FLASH_TASK_NAME "uds_flash_task"
/* Timeout for flash task to wait for notification */
#define ECO_UDS_FLASH_TASK_WAIT_NOTIFY_TIMEOUT_MS (1000)

/* Stack size of isotp poll task */
#define ECO_ISOTP_POLL_TASK_STACK_SIZE (512 * 5)
/* Priority of isotp poll task */
#define ECO_ISOTP_POLL_TASK_PRIORITY (tskIDLE_PRIORITY + 10)
/* Core ID of isotp poll task */
#define ECO_ISOTP_POLL_TASK_CORE_ID APP_CPU_NUM
/* Name of isotp poll task */
#define ECO_ISOTP_POLL_TASK_NAME "isotp_poll_task"
/* Interval between ISO-TP poll */
#define ECO_ISOTP_POLL_INTERVAL_MS (1)

/* Start main task(UDS flash task) */
esp_err_t eco_uds_flash_start(const eco_flash_config_t* config);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
