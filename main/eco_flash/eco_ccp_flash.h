/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        eco_ccp_flash.h
* @author      zyd
* @version     v1.0.0
* @date        2026-10-08
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#ifndef __ECO_CCP_FLASH_H
#define __ECO_CCP_FLASH_H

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
#include "ccp.h"
#include "eco_base.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Preset erase and write sections array capacity for srecord file parsing */
#define ECO_CCP_FLASH_PRESET_EW_SECTIONS_CAPACITY (8)

/* Timeout for CRO, in milliseconds  */
#define ECO_CCP_FLASH_CRO_TIMEOUT_MS (10000)

/* Max received can frame(DTO) queue length */
#define ECO_CCP_FLASH_RX_DTO_QUEUE_LEN (16)

/* Stack size of flash task */
#define ECO_CCP_FLASH_TASK_STACK_SIZE (512 * 6)
/* Priority of flash task */
#define ECO_CCP_FLASH_TASK_PRIORITY (tskIDLE_PRIORITY + 8)
/* Core ID of flash task */
#define ECO_CCP_FLASH_TASK_CORE_ID APP_CPU_NUM
/* Name of flash task */
#define ECO_CCP_FLASH_TASK_NAME "ccp_flash_task"
/* Timeout for flash task to wait for notification */
#define ECO_CCP_FLASH_TASK_WAIT_NOTIFY_TIMEOUT_MS (1000)

/* Start main task(CCP flash task) */
esp_err_t eco_ccp_flash_start(const eco_flash_config_t* config);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
