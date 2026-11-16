/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        ccp_base.c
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

#include "ccp_base.h"

/* Logging tag */
static const char* TAG = "ccp_base";

/**
 * @brief CAN frame received callback
 * @param[in] frame: Pointer to CAN frame received
 * @param[in] user_ctx: User context
 * @retval A value of bool type
 * @note
 */
static esp_err_t _rx_frame(const can_wrap_frame_t* frame, void* user_ctx) {
    ccp_handle_t ccp = (ccp_handle_t)user_ctx;
    xQueueSend(ccp->rx_queue, frame, 0);
    return ESP_OK;
}

/**
 * @brief Create CCP object
 * @param[in] config: Pointer to CCP configuration
 * @param[out] out_handle: CCP handle if success
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t ccp_create(const ccp_config_t* config, ccp_handle_t* out_handle) {
    ESP_RETURN_ON_FALSE(config && out_handle, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    /* Allocate memory for CCP handle */
    ccp_handle_t ccp = calloc(1, sizeof(ccp_link_t));
    ESP_RETURN_ON_FALSE(ccp, ESP_ERR_NO_MEM, TAG, "Failed to allocate memory for CCP handle");

    esp_err_t ret = ESP_OK;

    /* Create rx frame queue */
    ccp->rx_queue_len = config->rx_queue_len;
    ccp->rx_queue = xQueueCreate(ccp->rx_queue_len, sizeof(can_wrap_frame_t));
    ESP_GOTO_ON_FALSE(ccp->rx_queue, ESP_FAIL, err, TAG, "Failed to create rx frame queue");

    /* Initialize timeout values */
    ccp->timeout_ms = config->timeout_ms;

    /* Initialize IDs and bitrate */
    ccp->bitrate = config->bitrate;
    ccp->tx_id = config->cro_id;
    ccp->rx_id = config->dto_id;
    ccp->sta_addr = config->sta_addr;

    /* Configure CAN wrapper */
    ESP_LOGW(TAG, "Current bitrate is %lu bps, need %lu bps", can_wrap_get_bitrate(), ccp->bitrate);
    if (can_wrap_get_bitrate() != ccp->bitrate) {
        ESP_GOTO_ON_ERROR(can_wrap_reconfig_bitrate(ccp->bitrate), err, TAG, "can_reconfig_bitrate failed");
        ESP_LOGW(TAG, "Reconfig bitrate to %lu bps succeed", ccp->bitrate);
    }
    ccp->can_wrap = can_wrap_get_self();

    int32_t allowed_ids[] = {ccp->rx_id};
    ret = can_wrap_register_listener(_rx_frame, allowed_ids, sizeof(allowed_ids) / sizeof(allowed_ids[0]), ccp);
    ret = ESP_ERR_NOT_ALLOWED == ret ? ESP_OK : ret;
    ESP_GOTO_ON_FALSE(ESP_OK == ret, ret, err, TAG, "can_wrap_register_listener failed");

    *out_handle = ccp;

    return ret;

err:
    if (ccp->rx_queue) {
        vQueueDelete(ccp->rx_queue);
    }
    free(ccp);

    return ret;
}

/**
 * @brief Delete CCP object
 * @param[inout] handle: CCP handle
 * @retval None
 * @note
 */
void ccp_delete(ccp_handle_t handle) {
    can_wrap_unregister_listener(_rx_frame);

    if (!handle) {
        return;
    }

    if (handle->rx_queue) {
        vQueueDelete(handle->rx_queue);
    }

    free(handle);
}

/**
 * @brief CCP send request message(CRO)
 * @param[inout] handle: CCP handle
 * @param[in] cmd: Command code
 * @param[in] data: Pointer to appended data
 * @param[in] size: Size of appended data
 * @param[out] cro: Pointer to request message(CRO), if return OK will fill it
 * @retval A value of ccp_err_t type
 * @note
 */
ccp_err_t ccp_send_cro(ccp_handle_t handle, ccp_cmd_t cmd, const uint8_t* data, uint8_t size, ccp_cro_t* cro) {
    ESP_RETURN_ON_FALSE(handle && size <= 6 && cro, CCP_ERROR_UDAE, TAG, "Invalid parameters");
    if (size > 0) {
        ESP_RETURN_ON_FALSE(data, CCP_ERROR_UDAE, TAG, "Invalid parameters");
    }

    memset(handle->tx_buffer, 0, sizeof(handle->tx_buffer));
    handle->tx_buffer[0] = cmd;
    handle->tx_buffer[1] = handle->ctr;
    if (size > 0) {
        memcpy(handle->tx_buffer + 2, data, size);
    }

    can_wrap_frame_t tx_frame = {0};
    tx_frame.header.id = handle->tx_id, tx_frame.header.dlc = sizeof(handle->tx_buffer),
    memcpy(tx_frame.buffer, handle->tx_buffer, sizeof(handle->tx_buffer));
    ESP_RETURN_ON_FALSE(ESP_OK == can_wrap_transmit(&tx_frame), CCP_ERROR_UDSRE, TAG, "Failed to send cro");

    /* Counter increment */
    if (handle->ctr >= 0xFF) {
        handle->ctr = 0;
    } else {
        handle->ctr++;
    }

    /* Fill request message */
    cro->cmd = handle->tx_buffer[0];
    cro->ctr = handle->tx_buffer[1];
    cro->data = handle->tx_buffer + 2;

    return CCP_ERROR_ACKNOWLEDGE_OK;
}

/**
 * @brief CCP wait for response message(CRM-DTO)
 * @param[inout] handle: CCP handle
 * @param[in] cro: Pointer to request message(CRO)
 * @param[out] dto: Pointer to response message(DTO)
 * @note
 * @retval A value of ccp_err_t type
 */
ccp_err_t ccp_wait_dto(ccp_handle_t handle, const ccp_cro_t* cro, ccp_dto_t* dto) {
    ESP_RETURN_ON_FALSE(handle && cro && dto, CCP_ERROR_UDAE, TAG, "Invalid parameters");

    can_wrap_frame_t rx_frame = {0};
    uint32_t start = utils_get_ms();
    uint32_t elapsed = 0;
    uint32_t remain = 0;
    while (1) {
        elapsed = utils_get_ms() - start;
        if (elapsed > handle->timeout_ms) {
            return CCP_ERROR_UDWFRT;
        }

        remain = handle->timeout_ms - elapsed;
        if (xQueueReceive(handle->rx_queue, &rx_frame, pdMS_TO_TICKS(remain)) != pdTRUE) {
            return CCP_ERROR_UDWFRT;
        }

        if (rx_frame.header.id == handle->rx_id) {
            break;
        }
    }

    ESP_RETURN_ON_FALSE(TWAI_FRAME_MAX_LEN == rx_frame.header.dlc, CCP_ERROR_UDRNE, TAG, "DTO data size mismatch");
    ESP_RETURN_ON_FALSE(CCP_DTO_TYPE_CRM == rx_frame.buffer[0], CCP_ERROR_UDRNE, TAG, "DTO PID mismatch");
    ESP_RETURN_ON_FALSE(cro->ctr == rx_frame.buffer[2], CCP_ERROR_UDRNE, TAG, "DTO counter mismatch");

    memcpy(handle->rx_buffer, rx_frame.buffer, rx_frame.header.dlc);

    dto->pid = rx_frame.buffer[0];
    dto->err = rx_frame.buffer[1];
    dto->ctr = rx_frame.buffer[2];
    dto->data = handle->rx_buffer + 3;

    return dto->err;
}

/**
 * @brief CCP clear CRO/DTO but not free any
 * @param[inout] cro: Pointer to CRO, set NULL if not need
 * @param[inout] dto: Pointer to DTO, set NULL if not need
 * @note
 * @retval
 */
void ccp_clear_msg(ccp_cro_t* cro, ccp_dto_t* dto) {
    if (cro) *cro = CCP_EMPTY_CRO();
    if (dto) *dto = CCP_EMPTY_DTO();
}

/**
 * @brief Print data in hex format like [lead] XX XX XX XX ...
 * @param[in] lead: Leading string
 * @param[in] data: Pointer to data
 * @param[in] start: Start index in data to print
 * @param[in] len: Length want to print
 * @note Print each byte as a hexadecimal number, upper-case, start + len must be less than actual length of data
 * @retval
 */
void ccp_print_data(const char* lead, const uint8_t* data, uint32_t start, uint32_t len) {
    if (lead == NULL || data == NULL || len == 0) {
        printf("[%s] %s\n", __func__, "Invalid parameters");
        return;
    }

    char* buf = heap_caps_calloc(len * 3 + 2, sizeof(char), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!buf) {
        printf("[%s] %s\n", __func__, "Calloc buffer failed");
        return;
    }

    for (uint32_t i = 0; i < len; i++) {
        sprintf(&buf[i * 3], "%02X ", data[i + start]);
    }
    strcat(buf, "\n\0");

    printf("[%s] ", lead);
    printf("%s", buf);
    free(buf);
}

/****************EOF****************/
