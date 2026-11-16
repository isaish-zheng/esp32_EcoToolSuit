/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        ccp_base.h
* @author      zyd
* @version     v1.0.0
* @date        2026-09-30
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#ifndef __CCP_BASE_H
#define __CCP_BASE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "esp_heap_caps.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "sdkconfig.h"

#include "utils.h"
#include "can_wrap.h"
#include "ccp_type.h"

/* Create CCP object */
esp_err_t ccp_create(const ccp_config_t* config, ccp_handle_t* out_handle);
/* Delete CCP object */
void ccp_delete(ccp_handle_t handle);

/* CCP send request message(CRO) */
ccp_err_t ccp_send_cro(ccp_handle_t handle, ccp_cmd_t cmd, const uint8_t* data, uint8_t size, ccp_cro_t* cro);
/* CCP wait for response message(CRM-DTO) */
ccp_err_t ccp_wait_dto(ccp_handle_t handle, const ccp_cro_t* cro, ccp_dto_t* dto);

/* CCP clear CRO/DTO but not free any */
void ccp_clear_msg(ccp_cro_t* cro, ccp_dto_t* dto);

/* Print data in hex format like [lead] XX XX XX XX ... */
void ccp_print_data(const char* lead, const uint8_t* data, uint32_t start, uint32_t len);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
