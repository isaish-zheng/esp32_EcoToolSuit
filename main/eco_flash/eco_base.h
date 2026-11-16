/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        eco_base.h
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

#ifndef __ECO_BASE_H
#define __ECO_BASE_H

#include <stdint.h>
#include <string.h>

#include "esp_vfs.h"

#include "cJSON.h"

#include "fat_fs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Flash protocol Enum Type */
typedef enum __ECO_FLASH_PROTO_T {
    /* Flash protocol: UDS */
    ECO_FLASH_PROTO_UDS = 0,
    /* Flash protocol: CCP */
    ECO_FLASH_PROTO_CCP = 1,
} eco_flash_proto_t;

/* ECO Flash configuration struct */
typedef struct __ECO_FLASH_CONFIG_T {
    /* File path for target file, include NULL termination */
    char filepath[FAT_FS_FILE_PATH_MAX];
    /* Flash protocol */
    eco_flash_proto_t proto;
    /* TWAI bitrate kbps */
    uint32_t bitrate_kbps;
    /* TWAI ID for transmitting frames */
    uint32_t txid;
    /* TWAI ID for receiving frames */
    uint32_t rxid;
    /* TWAI ID for auxiliary, it is function addressing for ISO-TP frames, or station id for CCP */
    uint32_t auxid;
} eco_flash_config_t;

/*  ASAP1a CCP Seed&Key Algorithm of the ASAM MCD-2C Specifiation Version 1.51 */
bool ASAP1A_CCP_ComputeKeyFromSeed(const uint8_t* seed, uint16_t sizeSeed, uint8_t* key, uint16_t maxSizeKey,
                                   uint16_t* sizeKey);

/* Calculate key from seed for UDS flash*/
void eco_base_uds_seed2key(uint32_t* sk1, uint32_t* sk2, uint32_t* sk3, uint32_t* sk4);

/* Try to parse the JSON string for start flash command */
int try_parse_json_start_flash(const char* str, size_t len, eco_flash_config_t* config);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
