/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        nvs_opt.h
* @author      zyd
* @version     v1.0.0
* @date        2026-08-15
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#ifndef __NVS_OPT_H
#define __NVS_OPT_H

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "esp_check.h"
#include "nvs_flash.h"
#include "esp_system.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize NVS */
esp_err_t nvs_opt_init(void);
/* Erase NVS partition, then restart the system */
void nvs_opt_erase(void* arg);

/* Set value for given key */
esp_err_t nvs_opt_set(nvs_type_t nvs_type, const char* key, const void* value, size_t len);
/* Get value of given key */
esp_err_t nvs_opt_get(nvs_type_t nvs_type, const char* key, void* out_value, size_t* len);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
