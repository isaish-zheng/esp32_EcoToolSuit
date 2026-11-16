/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        crc.h
* @author      zyd
* @version     v1.0.0
* @date        2026-07-30
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#ifndef __CRC_H
#define __CRC_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifdef ESP_PLATFORM
#include "esp_rom_crc.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* CRC Check Method Enum Type */
typedef enum __CRC_METHOD_T {
    CRC4_ITU,          /* CRC-4/ITU */
    CRC5_EPC,          /* CRC-5/EPC */
    CRC5_ITU,          /* CRC-5/ITU */
    CRC5_USB,          /* CRC-5/USB */
    CRC6_ITU,          /* CRC-6/ITU */
    CRC7_MMC,          /* CRC-7/MMC */
    CRC8,              /* CRC-8 */
    CRC8_ITU,          /* CRC-8/ITU */
    CRC8_ROHC,         /* CRC-8/ROHC */
    CRC8_MAXIM,        /* CRC-8/MAXIM */
    CRC16_IBM,         /* CRC-16/ITU */
    CRC16_MAXIM,       /* CRC-16/MAXIM */
    CRC16_USB,         /* CRC-16/USB */
    CRC16_MODBUS,      /* CRC-16/MODBUS */
    CRC16_CCITT,       /* CRC-16/CCITT */
    CRC16_CCITT_FALSE, /* CRC-16/CCITT_FALSE */
    CRC16_X25,         /* CRC-16/X25 */
    CRC16_XMODEM,      /* CRC-16/XMODEM */
    CRC16_DNP,         /* CRC-16/DNP */
    CRC32,             /* CRC-32 */
    CRC32_MPEG2,       /* CRC-32/MPEG-2 */
    CRC32_BZIP2,       /* CRC-32/BZIP2/AAL5/DECT-B */

    CRC_CUSTOM,        /* Custom CRC */

    CRC_METHOD_COUNT,  /* Count of CRC Check Methods */
} crc_method_t;

/* CRC check configuration parameter struct type */
typedef struct __CRC_CONFIG_T {
    /* CRC check method */
    crc_method_t crc_method;
    /* CRC check Width Bits */
    uint8_t crc_width;
    /* CRC check input reverse flag */
    bool crc_is_input_inv;
    /* CRC check output reverse flag */
    bool crc_is_output_inv;
    /* CRC check Polynomial */
    uint32_t crc_poly;
    /* CRC check initial value */
    uint32_t crc_init_value;
    /* CRC check output XOR value */
    uint32_t crc_xorout;
} crc_config_t;

/* CRC custom config */
void crc_custom_config(const crc_config_t* config);

/* CRC calculate */
uint32_t crc_calc(crc_method_t crc_method, const uint8_t* data_ptr, uint32_t byte_length);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif
/****************EOF****************/
