/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        nvs_opt.c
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

#include "nvs_opt.h"

/* Logging tag */
static const char* TAG = "nvs_opt";

/* NVS namespace name  */
#define NVS_NAMESPACE_NAME "nvsmem"

/**
 * @brief Print nvs operation result
 * @param[in] is_set: True for set operation; False for get operation
 * @param[in] nvs_type: NVS type
 * @param[in] ret: Error code
 * @param[in] key: Key name
 * @param[in] value: Pointer to value corresponding to the key
 * @param[in] len: Length of value, in bytes
 * @retval
 * @note
 */
static void _opt_log(bool is_set, nvs_type_t nvs_type, esp_err_t ret, const char* key, const void* value, size_t len) {
    ESP_RETURN_VOID_ON_FALSE(key && value, TAG, "Invalid argument");

    (void)len;
    const char* op = is_set ? "Set" : "Get";
    if (ret == ESP_OK) {
        switch (nvs_type) {
            case NVS_TYPE_U8:
                ESP_LOGI(TAG, "%s %s = %" PRIu8, op, key, *(const uint8_t*)value);
                break;
            case NVS_TYPE_I8:
                ESP_LOGI(TAG, "%s %s = %" PRId8, op, key, *(const int8_t*)value);
                break;
            case NVS_TYPE_U16:
                ESP_LOGI(TAG, "%s %s = %" PRIu16, op, key, *(const uint16_t*)value);
                break;
            case NVS_TYPE_I16:
                ESP_LOGI(TAG, "%s %s = %" PRId16, op, key, *(const int16_t*)value);
                break;
            case NVS_TYPE_U32:
                ESP_LOGI(TAG, "%s %s = %" PRIu32, op, key, *(const uint32_t*)value);
                break;
            case NVS_TYPE_I32:
                ESP_LOGI(TAG, "%s %s = %" PRId32, op, key, *(const int32_t*)value);
                break;
            case NVS_TYPE_U64:
                ESP_LOGI(TAG, "%s %s = %" PRIu64, op, key, *(const uint64_t*)value);
                break;
            case NVS_TYPE_I64:
                ESP_LOGI(TAG, "%s %s = %" PRId64, op, key, *(const int64_t*)value);
                break;
            case NVS_TYPE_STR:
                ESP_LOGI(TAG, "%s %s = %s", op, key, (const char*)value);
                break;
            case NVS_TYPE_BLOB:
                ESP_LOGI(TAG, "%s %s = BLOB(%zu bytes), ", op, key, len);
                break;
            case NVS_TYPE_ANY:
                ESP_LOGI(TAG, "%s %s = ANY(%zu bytes)", op, key, len);
                break;
            default:
                ESP_LOGW(TAG, "%s unknown type for key '%s'", op, key);
                break;
        }
    } else {
        ESP_LOGW(TAG, "%s failed: %s (key: %s)", op, esp_err_to_name(ret), key);
    }
}

/**
 * @brief Initialize NVS
 * @param
 * @retval
 * @note Should be called before any other NVS operation
 */
esp_err_t nvs_opt_init(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    return ret;
}

/**
 * @brief Erase NVS partition, then restart the system
 * @param[in] arg: Not used
 * @retval
 * @note
 */
void nvs_opt_erase(void* arg) {
    ESP_LOGI(TAG, "Erasing NVS partition");
    nvs_flash_erase();
    esp_restart();
}

/**
 * @brief Set value for given key
 * @param[in] nvs_type: NVS type
 * @param[in] key: Key name
 * @param[in] value: Pointer to value corresponding to the key
 * @param[in] len: Length of value, in bytes
 * @retval A value of type esp_err_t
 * @note
 */
esp_err_t nvs_opt_set(nvs_type_t nvs_type, const char* key, const void* value, size_t len) {
    ESP_RETURN_ON_FALSE(key && value, ESP_ERR_INVALID_ARG, TAG, "Invalid argument");

    (void)len;
    esp_err_t ret = ESP_OK;
    nvs_handle_t hd;

    ret = nvs_open(NVS_NAMESPACE_NAME, NVS_READWRITE, &hd);
    ESP_RETURN_ON_ERROR(ret, TAG, "Open NVS failed: %s", esp_err_to_name(ret));

    switch (nvs_type) {
        case NVS_TYPE_U8:
            ret = nvs_set_u8(hd, key, *(const uint8_t*)value);
            break;
        case NVS_TYPE_I8:
            ret = nvs_set_i8(hd, key, *(const int8_t*)value);
            break;
        case NVS_TYPE_U16:
            ret = nvs_set_u16(hd, key, *(const uint16_t*)value);
            break;
        case NVS_TYPE_I16:
            ret = nvs_set_i16(hd, key, *(const int16_t*)value);
            break;
        case NVS_TYPE_U32:
            ret = nvs_set_u32(hd, key, *(const uint32_t*)value);
            break;
        case NVS_TYPE_I32:
            ret = nvs_set_i32(hd, key, *(const int32_t*)value);
            break;
        case NVS_TYPE_U64:
            ret = nvs_set_u64(hd, key, *(const uint64_t*)value);
            break;
        case NVS_TYPE_I64:
            ret = nvs_set_i64(hd, key, *(const int64_t*)value);
            break;
        case NVS_TYPE_STR:
            ret = nvs_set_str(hd, key, (const char*)value);
            break;
        case NVS_TYPE_BLOB:
            ret = ESP_ERR_NOT_SUPPORTED;
            break;
        case NVS_TYPE_ANY:
            ret = ESP_ERR_NOT_SUPPORTED;
            break;
        default:
            ret = ESP_ERR_NOT_SUPPORTED;
            break;
    }

    if (ret == ESP_OK) {
        ret = nvs_commit(hd);
    }
    nvs_close(hd);

    _opt_log(true, nvs_type, ret, key, value, len);

    return ret;
}

/**
 * @brief Get value of given key
 * @param[in] nvs_type: NVS type
 * @param[in] key: Key name
 * @param[out] out_value: Pointer to out_value corresponding to the key
 * @param[inout] len: A non-zero pointer to the variable holding the length of out_value. 
 * @retval A out_value of type esp_err_t
 * @note
 */
esp_err_t nvs_opt_get(nvs_type_t nvs_type, const char* key, void* out_value, size_t* len) {
    ESP_RETURN_ON_FALSE(key && out_value, ESP_ERR_INVALID_ARG, TAG, "Invalid argument");

    (void)len;
    esp_err_t ret = ESP_OK;
    nvs_handle_t hd;

    ret = nvs_open(NVS_NAMESPACE_NAME, NVS_READWRITE, &hd);
    ESP_RETURN_ON_ERROR(ret, TAG, "Open NVS failed: %s", esp_err_to_name(ret));

    switch (nvs_type) {
        case NVS_TYPE_U8:
            ret = nvs_get_u8(hd, key, (uint8_t*)out_value);
            break;
        case NVS_TYPE_I8:
            ret = nvs_get_i8(hd, key, (int8_t*)out_value);
            break;
        case NVS_TYPE_U16:
            ret = nvs_get_u16(hd, key, (uint16_t*)out_value);
            break;
        case NVS_TYPE_I16:
            ret = nvs_get_i16(hd, key, (int16_t*)out_value);
            break;
        case NVS_TYPE_U32:
            ret = nvs_get_u32(hd, key, (uint32_t*)out_value);
            break;
        case NVS_TYPE_I32:
            ret = nvs_get_i32(hd, key, (int32_t*)out_value);
            break;
        case NVS_TYPE_U64:
            ret = nvs_get_u64(hd, key, (uint64_t*)out_value);
            break;
        case NVS_TYPE_I64:
            ret = nvs_get_i64(hd, key, (int64_t*)out_value);
            break;
        case NVS_TYPE_STR:
            ret = nvs_get_str(hd, key, (char*)out_value, len);
            break;
        case NVS_TYPE_BLOB:
            ret = nvs_get_blob(hd, key, out_value, len);
            break;
        case NVS_TYPE_ANY:
            ret = ESP_ERR_NOT_SUPPORTED;
            break;
        default:
            ret = ESP_ERR_NOT_SUPPORTED;
            break;
    }

    nvs_close(hd);

    _opt_log(false, nvs_type, ret, key, out_value, *len);

    return ret;
}

/****************EOF****************/
