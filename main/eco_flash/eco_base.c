/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        eco_base.c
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

#include "eco_base.h"

static const uint8_t DATA_START[6] = {0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC};

static const uint8_t SEEDKEY_KEY[256] = {
    0x63, 0x7C, 0x77, 0x7B, 0xF2, 0x6B, 0x6F, 0xC5, 0x30, 0x01, 0x67, 0x2B, 0xFE, 0xD7, 0xAB, 0x76, 0xCA, 0x82, 0xC9,
    0x7D, 0xFA, 0x59, 0x47, 0xF0, 0xAD, 0xD4, 0xA2, 0xAF, 0x9C, 0xA4, 0x72, 0xC0, 0xB7, 0xFD, 0x93, 0x26, 0x36, 0x3F,
    0xF7, 0xCC, 0x34, 0xA5, 0xE5, 0xF1, 0x71, 0xD8, 0x31, 0x15, 0x04, 0xC7, 0x23, 0xC3, 0x18, 0x96, 0x05, 0x9A, 0x07,
    0x12, 0x80, 0xE2, 0xEB, 0x27, 0xB2, 0x75, 0x09, 0x83, 0x2C, 0x1A, 0x1B, 0x6E, 0x5A, 0xA0, 0x52, 0x3B, 0xD6, 0xB3,
    0x29, 0xE3, 0x2F, 0x84, 0x53, 0xD1, 0x00, 0xED, 0x20, 0xFC, 0xB1, 0x5B, 0x6A, 0xCB, 0xBE, 0x39, 0x4A, 0x4C, 0x58,
    0xCF, 0xD0, 0xEF, 0xAA, 0xFB, 0x43, 0x4D, 0x33, 0x85, 0x45, 0xF9, 0x02, 0x7F, 0x50, 0x3C, 0x9F, 0xA8, 0x51, 0xA3,
    0x40, 0x8F, 0x92, 0x9D, 0x38, 0xF5, 0xBC, 0xB6, 0xDA, 0x21, 0x10, 0xFF, 0xF3, 0xD2, 0xCD, 0x0C, 0x13, 0xEC, 0x5F,
    0x97, 0x44, 0x17, 0xC4, 0xA7, 0x7E, 0x3D, 0x64, 0x5D, 0x19, 0x73, 0x60, 0x81, 0x4F, 0xDC, 0x22, 0x2A, 0x90, 0x88,
    0x46, 0xEE, 0xB8, 0x14, 0xDE, 0x5E, 0x0B, 0xDB, 0xE0, 0x32, 0x3A, 0x0A, 0x49, 0x06, 0x24, 0x5C, 0xC2, 0xD3, 0xAC,
    0x62, 0x91, 0x95, 0xE4, 0x79, 0xE7, 0xC8, 0x37, 0x6D, 0x8D, 0xD5, 0x4E, 0xA9, 0x6C, 0x56, 0xF4, 0xEA, 0x65, 0x7A,
    0xAE, 0x08, 0xBA, 0x78, 0x25, 0x2E, 0x1C, 0xA6, 0xB4, 0xC6, 0xE8, 0xDD, 0x74, 0x1F, 0x4B, 0xBD, 0x8B, 0x8A, 0x70,
    0x3E, 0xB5, 0x66, 0x48, 0x03, 0xF6, 0x0E, 0x61, 0x35, 0x57, 0xB9, 0x86, 0xC1, 0x1D, 0x9E, 0xE1, 0xF8, 0x98, 0x11,
    0x69, 0xD9, 0x8E, 0x94, 0x9B, 0x1E, 0x87, 0xE9, 0xCE, 0x55, 0x28, 0xDF, 0x8C, 0xA1, 0x89, 0x0D, 0xBF, 0xE6, 0x42,
    0x68, 0x41, 0x99, 0x2D, 0x0F, 0xB0, 0x54, 0xBB, 0x16,
};

/**
 * @brief Calculate one key from one seed
 * @param[in] seedByte: One byte of the seed
 * @retval One byte of the key(low 8 bits)
 * @note
 */
static uint8_t SeedKey_GetOneKey(uint8_t seedByte) {
    /* int SeedKey_GetOneKey(unsigned __int8 a1) {
     *   int v2;
     *   unsigned __int8 i;
     *
     *   v2 = 0;
     *   for (i = 0; i <= 5u; ++i)
     *      v2 = ((unsigned __int8)SeedKey_Key[a1] + v2) * (unsigned __int8)SeedKey_Key[(unsigned __int8)_data_start__[i]];
     *   return v2;
     * }
     *
     * The original code uses ‘int v2’, doesn’t truncate in the loop, and implicitly converts to uint8_t when returning.
     * Here we use uint32_t to simulate 32-bit multiply accumulation and then take the lower 8 bits.
     *
     * Note: the original int is signed, so overflow is UB(Undefined Behavior). But both x86 and RISC-V
     * wrap around in binary two's complement, so using uint32_t explicitly simulates the same behavior.
     */
    uint32_t v2 = 0;

    for (uint8_t i = 0; i <= 5; i++) {
        v2 = (uint32_t)(SEEDKEY_KEY[seedByte] + v2) * SEEDKEY_KEY[DATA_START[i]];
    }

    return (uint8_t)(v2 & 0xFF);
}

/**
 * @brief Calculate key from seed
 * @param[out] key: Pointer to key data, returning the calculated Key
 * @param[in] seed: Pointer to the Seed data
 * @param[in] sizeSeed Size of the seed data in number of bytes
 * @retval
 * @note The seeds are used in reverse order
 */
static void SeedKey_GetKey(uint8_t* key, const uint8_t* seed, uint8_t sizeSeed) {
    for (uint8_t i = 0; i < sizeSeed; i++) {
        key[i] = SeedKey_GetOneKey(seed[sizeSeed - 1 - i]);
    }
}

/**
 * @brief ASAP1a CCP Seed&Key Algorithm of the ASAM MCD-2C Specifiation Version 1.51
 * @param[in] seed: Pointer to the Seed data, retrieved from ECU’s GET_SEED cmd
 * @param[in] sizeSeed: Size of the seed data in number of bytes
 * @param[out] key: Pointer to key data, returning the calculated Key
 * @param[in] maxSizeKey: Maximum size of the key data in number of bytes
 * @param[out] sizeKey: Size of the key data in number of bytes
 * @retval true on success, false on failure
 * @note
 */
bool ASAP1A_CCP_ComputeKeyFromSeed(const uint8_t* seed, uint16_t sizeSeed, uint8_t* key, uint16_t maxSizeKey,
                                   uint16_t* sizeKey) {
    if (!seed || !key || !sizeKey) {
        return false;
    }

    if (sizeSeed == 0 || sizeSeed > maxSizeKey) {
        return false;
    }

    SeedKey_GetKey(key, seed, (uint8_t)sizeSeed);

    *sizeKey = sizeSeed;
    return true;
}

/**
 * @brief Calculate key from seed for UDS flash
 * @param[inout] sk1: seed/key byte 1
 * @param[inout] sk2: seed/key byte 2
 * @param[inout] sk3: seed/key byte 3
 * @param[inout] sk4: seed/key byte 4
 * @retval
 * @note
 */
void eco_base_uds_seed2key(uint32_t* sk1, uint32_t* sk2, uint32_t* sk3, uint32_t* sk4) {
    // eax
    const uint32_t v4 = *sk4 + ((*sk3 + ((*sk2 + (*sk1 << 8)) << 8)) << 8);

    *sk1 = (((v4 >> 2) & 0x3FFFFFE0) ^ (16 * ((16 * v4) ^ (v4 | 0x7456C81)))) >> 24;
    *sk2 = (((v4 >> 2) & 0x3FFFFFE0) ^ (16 * ((16 * v4) ^ (v4 | 0x7456C81)))) << 8 >> 24;
    *sk3 = (((v4 >> 2) & 0x3FFFFFE0) ^ (16 * ((16 * v4) ^ (v4 | 0x7456C81)))) << 16 >> 24;
    *sk4 = ((v4 >> 2) & 0xE0) ^ (uint8_t)(16 * ((16 * v4) ^ (v4 | 0x81)));
}

/**
 * @brief Try to parse the JSON string for start flash command
 * @param[in] str: JSON string
 * @param[in] len: Length of the JSON string
 * @param[out] config: Pointer to eco_flash_config_t structure to store parsed values
 * @retval 0 on success, -1 on failure
 * @note
 * ```
 * The expected JSON format is:
 * {
 *   "type": "start_flash",
 *   "file": "<file_path>",
 *   "params": {
 *     "proto": "UDS"/"CCP",
 *     "baud": <baud_rate>,
 *     "req_addr": <request_address>,
 *     "resp_addr": <response_address>,
 *     "func_addr": <function_address>
 *   }
 * }
 *
 * The function will parse the JSON string and populate the eco_flash_config_t structure
 * with the corresponding values. If any required field is missing or invalid, the function
 * will return -1 to indicate failure.
 * ```
 */
int try_parse_json_start_flash(const char* str, size_t len, eco_flash_config_t* config) {
    int status = 0;
    const cJSON* j_type = NULL;
    const cJSON* j_file = NULL;
    const cJSON* j_params = NULL;
    const cJSON* j_proto = NULL;
    const cJSON* j_baud = NULL;
    const cJSON* j_req_addr = NULL;
    const cJSON* j_resp_addr = NULL;
    const cJSON* j_func_addr = NULL;
    cJSON* r_json = cJSON_ParseWithLength(str, len);

    if (r_json == NULL) {
        // const char* error_ptr = cJSON_GetErrorPtr();
        // if (error_ptr != NULL) {
        //     ESP_LOGW("", "%s failed: %s\n", __FUNCTION__, error_ptr);
        // }
        status = -1;
        goto parse_json_start_flash_end;
    }

    j_type = cJSON_GetObjectItemCaseSensitive(r_json, "type");
    if (cJSON_IsString(j_type) && (j_type->valuestring != NULL)) {
        if (strcmp(j_type->valuestring, "start_flash") != 0) {
            status = -1;
            goto parse_json_start_flash_end;
        }
    } else {
        status = -1;
        goto parse_json_start_flash_end;
    }

    j_file = cJSON_GetObjectItemCaseSensitive(r_json, "file");
    if (!cJSON_IsString(j_file) || (j_file->valuestring == NULL)) {
        status = -1;
        goto parse_json_start_flash_end;
    }

    j_params = cJSON_GetObjectItemCaseSensitive(r_json, "params");
    if (!cJSON_IsObject(j_params)) {
        status = -1;
        goto parse_json_start_flash_end;
    }

    j_proto = cJSON_GetObjectItemCaseSensitive(j_params, "proto");
    if (cJSON_IsString(j_proto) && (j_proto->valuestring != NULL)) {
        if (strcmp(j_proto->valuestring, "UDS") != 0 && strcmp(j_proto->valuestring, "CCP") != 0) {
            status = -1;
            goto parse_json_start_flash_end;
        }
    } else {
        status = -1;
        goto parse_json_start_flash_end;
    }

    j_baud = cJSON_GetObjectItemCaseSensitive(j_params, "baud");
    if (!cJSON_IsNumber(j_baud)) {
        status = -1;
        goto parse_json_start_flash_end;
    }

    j_req_addr = cJSON_GetObjectItemCaseSensitive(j_params, "req_addr");
    if (!cJSON_IsNumber(j_req_addr)) {
        status = -1;
        goto parse_json_start_flash_end;
    }

    j_resp_addr = cJSON_GetObjectItemCaseSensitive(j_params, "resp_addr");
    if (!cJSON_IsNumber(j_resp_addr)) {
        status = -1;
        goto parse_json_start_flash_end;
    }

    j_func_addr = cJSON_GetObjectItemCaseSensitive(j_params, "func_addr");
    if (!cJSON_IsNumber(j_func_addr)) {
        status = -1;
        goto parse_json_start_flash_end;
    }

    strcpy(config->filepath, FAT_FS_DISK_PATH);
    strlcpy(config->filepath + strlen(FAT_FS_DISK_PATH), j_file->valuestring,
            sizeof(config->filepath) - strlen(FAT_FS_DISK_PATH));
    if (strcmp(j_proto->valuestring, "UDS") == 0) {
        config->proto = ECO_FLASH_PROTO_UDS;
    } else if (strcmp(j_proto->valuestring, "CCP") == 0) {
        config->proto = ECO_FLASH_PROTO_CCP;
    }
    config->bitrate_kbps = (uint32_t)j_baud->valueint;
    config->txid = (uint32_t)j_req_addr->valueint;
    config->rxid = (uint32_t)j_resp_addr->valueint;
    config->auxid = (uint32_t)j_func_addr->valueint;

parse_json_start_flash_end:
    cJSON_Delete(r_json);
    return status;
}

/****************EOF****************/
