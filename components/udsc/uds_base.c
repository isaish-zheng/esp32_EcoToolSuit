/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        uds_base.c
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

#include "uds_base.h"

/* Logging tag */
static const char* TAG = "uds_base";

/**
 * @brief Create UDS object and link it to isotp
 * @param[in] config: Pointer to UDS configuration
 * @param[out] out_handle: UDS handle if success
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t uds_create(const uds_config_t* config, uds_handle_t* out_handle) {
    ESP_RETURN_ON_FALSE(config && out_handle, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    /* Allocate memory for UDS handle */
    uds_handle_t uds = heap_caps_calloc(1, sizeof(uds_link_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_RETURN_ON_FALSE(uds, ESP_ERR_NO_MEM, TAG, "Failed to allocate memory for UDS handle");

    esp_err_t ret = ESP_OK;

    /* Create mutex for thread safety */
    uds->mutex = xSemaphoreCreateMutex();
    ESP_GOTO_ON_FALSE(uds->mutex, ESP_FAIL, err, TAG, "Failed to create mutex");

    /* Allocate memory for buffers */
    uds->tx_buffer = heap_caps_calloc(config->tx_buffer_size, sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    uds->rx_buffer = heap_caps_calloc(config->rx_buffer_size, sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_GOTO_ON_FALSE(uds->rx_buffer && uds->tx_buffer, ESP_ERR_NO_MEM, err, TAG, "Failed to allocate buffer memory");
    uds->tx_buffer_size = config->tx_buffer_size;
    uds->rx_buffer_size = config->rx_buffer_size;

    /* Initialize timeout values */
    uds->send_timeout = config->timeout_config.send_timeout;
    uds->recv_timeout = config->timeout_config.recv_timeout;

    /* Initialize IDs and bitrate */
    uds->bitrate = config->bitrate;
    uds->tx_id = config->tx_id;
    uds->rx_id = config->rx_id;
    uds->func_id = config->func_id;

    /* Configure CAN wrapper */
    ESP_LOGW(TAG, "Current bitrate is %lu bps, need %lu bps", can_wrap_get_bitrate(), uds->bitrate);
    if (can_wrap_get_bitrate() != uds->bitrate) {
        ESP_GOTO_ON_ERROR(can_wrap_reconfig_bitrate(uds->bitrate), err, TAG, "can_reconfig_bitrate failed");
        ESP_LOGW(TAG, "Reconfig bitrate to %lu bps succeed", uds->bitrate);
    }
    uds->can_wrap = can_wrap_get_self();

    // Link ISO-TP
    esp_isotp_config_t isotp_cfg = {.tx_id = uds->tx_id,
                                    .rx_id = uds->rx_id,
                                    .tx_buffer_size = config->tx_buffer_size,
                                    .rx_buffer_size = config->rx_buffer_size};
    ESP_GOTO_ON_ERROR(esp_isotp_new_transport(uds->can_wrap, &isotp_cfg, &uds->isotp_handle), err, TAG,
                      "Failed to create ISO-TP transport");

    int32_t allowed_ids[] = {uds->rx_id};
    ret = can_wrap_register_listener(esp_isotp_rx_frame_cb, allowed_ids, sizeof(allowed_ids) / sizeof(allowed_ids[0]),
                                     uds->isotp_handle);
    ret = ESP_ERR_NOT_ALLOWED == ret ? ESP_OK : ret;
    ESP_GOTO_ON_FALSE(ESP_OK == ret, ret, err, TAG, "can_wrap_register_listener failed");

    *out_handle = uds;

    return ret;

err:
    if (uds->isotp_handle) {
        esp_isotp_delete(uds->isotp_handle);
    }

    if (uds->rx_buffer) {
        free(uds->rx_buffer);
    }
    if (uds->tx_buffer) {
        free(uds->tx_buffer);
    }

    if (uds->mutex) {
        vSemaphoreDelete(uds->mutex);
    }
    free(uds);

    return ret;
}

/**
 * @brief Delete UDS object
 * @param[inout] handle: UDS handle
 * @retval None
 * @note
 */
void uds_delete(uds_handle_t handle) {
    can_wrap_unregister_listener(esp_isotp_rx_frame_cb);

    if (!handle) {
        return;
    }

    if (handle->isotp_handle) {
        esp_isotp_delete(handle->isotp_handle);
    }

    if (handle->rx_buffer) {
        free(handle->rx_buffer);
    }
    if (handle->tx_buffer) {
        free(handle->tx_buffer);
    }

    if (handle->mutex) {
        vSemaphoreDelete(handle->mutex);
    }

    free(handle);
}

/**
 * @brief UDS set functional addressing enable or disable
 * @param[inout] handle: UDS handle
 * @param[in] enable: Set true to enable functional addressing, false to disable
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t uds_set_functional_addressing(uds_handle_t handle, bool enable) {
    ESP_RETURN_ON_FALSE(handle, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    ESP_RETURN_ON_FALSE(pdTRUE == xSemaphoreTake(handle->mutex, pdMS_TO_TICKS(handle->send_timeout)), ESP_ERR_TIMEOUT,
                        TAG, "Mutex take timeout");
    esp_isotp_set_tx_id(handle->isotp_handle, enable ? handle->func_id : handle->tx_id);
    xSemaphoreGive(handle->mutex);

    return ESP_OK;
}

/**
 * @brief UDS send request message
 * @param[inout] handle: UDS handle
 * @param[in] sid: Service ID
 * @param[in] sub_func: Pointer to sub-function ID, set NULL if no sub function
 * @param[in] spr: If have sub function, set true to suppress positive response
 * @param[in] data: Pointer to appended data
 * @param[in] size: Size of appended data
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t uds_send_request(uds_handle_t handle, uint8_t sid, const uint8_t* sub_func, bool spr, const uint8_t* data,
                           uint32_t size, uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(handle, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");
    if (size > 0) {
        ESP_RETURN_ON_FALSE(data, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");
    }

    esp_err_t ret = ESP_OK;
    uint32_t send_size = 0;
    uint8_t* send_buf = handle->tx_buffer;

    if (!sub_func) {
        /* No sub-function */
        send_size = size + 1;
        send_buf[0] = sid;
        if (size > 0) memcpy(send_buf + 1, data, size);
    } else {
        /* Have sub-function */
        if (spr) {
            send_size = size + 2;
            send_buf[0] = sid;
            send_buf[1] = UDS_SPR_ENABLE | (*sub_func & UDS_SUB_FUNCTION_MASK);
            if (size > 0) memcpy(send_buf + 2, data, size);
        } else {
            send_size = size + 2;
            send_buf[0] = sid;
            send_buf[1] = UDS_SPR_DISABLE | (*sub_func & UDS_SUB_FUNCTION_MASK);
            if (size > 0) memcpy(send_buf + 2, data, size);
        }
    }

    // uds_print_data("UDS TX", send_buf, 0, send_size);

    ESP_RETURN_ON_FALSE(pdTRUE == xSemaphoreTake(handle->mutex, pdMS_TO_TICKS(handle->send_timeout)), ESP_ERR_TIMEOUT,
                        TAG, "Mutex take timeout");
    ret = esp_isotp_send(handle->isotp_handle, send_buf, send_size);
    xSemaphoreGive(handle->mutex);

    /* Fill request message */
    if (ESP_OK == ret) {
        req->service_id = send_buf[0];
        req->first_param = !sub_func ? 0 : send_buf[1];
        req->nrc = 0;
        req->tp_data_buffer = send_buf;
        req->tp_data_size = send_size;
    }

    return ret;
}

/**
 * @brief UDS wait for response of request
 * @param[inout] handle: UDS handle
 * @param[in] req: Pointer to request message
 * @param[out] res: Pointer to response message, if return UDS_NRC_PR will fill it
 * @note
 * @retval A value of uds_nrc_t type
 */
uds_nrc_t uds_wait_response(uds_handle_t handle, const uds_msg_t* req, uds_msg_t* res) {
    ESP_RETURN_ON_FALSE(handle && req && res, UDS_NRC_UDAE, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    uint32_t recv_size = 0;
    uint8_t* recv_buf = handle->rx_buffer;
    uint32_t interval = 2;
    uint32_t start_time = utils_get_ms();
    uint32_t timeout_ms = handle->recv_timeout;

    /* Wiat fot TP layer data */
    for (;;) {
        if (pdTRUE == xSemaphoreTake(handle->mutex, pdMS_TO_TICKS(interval))) {
            ret = esp_isotp_receive(handle->isotp_handle, recv_buf, handle->rx_buffer_size, &recv_size);
            xSemaphoreGive(handle->mutex);
        } else {
            if (utils_get_ms() - start_time >= timeout_ms) {
                return UDS_NRC_UDWFRT;
            } else {
                continue;
            }
        }

        if (ret != ESP_OK) {
            if (utils_get_ms() - start_time >= timeout_ms) {
                return UDS_NRC_UDWFRT;
            }
            vTaskDelay(pdMS_TO_TICKS(interval));
            continue;
        }

        // uds_print_data("UDS RX", recv_buf, 0, recv_size);

        if (recv_buf[0] == req->service_id + UDS_SI_POSITIVE_RESPONSE) {
            /* If the TP layer receives a postive response, parse the data */

            /* No sub-function */
            if (req->first_param == 0) {
                res->service_id = recv_buf[0] - UDS_SI_POSITIVE_RESPONSE;
                res->first_param = 0;
                res->nrc = UDS_NRC_PR;
                res->tp_data_buffer = recv_buf;
                res->tp_data_size = recv_size;
                return UDS_NRC_PR;
            }

            /* Match sub-function */
            if (recv_buf[1] == req->first_param) {
                res->service_id = recv_buf[0] - UDS_SI_POSITIVE_RESPONSE;
                res->first_param = recv_buf[1];
                res->nrc = UDS_NRC_PR;
                res->tp_data_buffer = recv_buf;
                res->tp_data_size = recv_size;
                return UDS_NRC_PR;
            }

            /* Response Not Expected */
            return UDS_NRC_UDRNE;

        } else if (recv_buf[0] == UDS_NR_SI && recv_buf[1] == req->service_id &&
                   recv_buf[2] != UDS_NRC_EXTENDED_TIMING) {
            /* If the TP layer receives a non-delayed negative response,
               return the negative response code. */
            return recv_buf[2];

        } else if (recv_buf[0] == UDS_NR_SI && recv_buf[1] == req->service_id &&
                   recv_buf[2] == UDS_NRC_EXTENDED_TIMING) {
            /* If the TP layer receives a delayed negative response,
               keep waiting for the next message */
            start_time = utils_get_ms();
            recv_size = 0;
            continue;

        } else {
            /* The TP layer received other messages */
            return UDS_NRC_UDRNE;  // Response not expected
        }
    }
}

/**
 * @brief UDS clear message but not free any
 * @param[inout] msg: Pointer to message
 * @note
 * @retval
 */
void uds_clear_msg(uds_msg_t* msg) { *msg = UDS_EMPTY_MSG(); }

/**
 * @brief Print data in hex format like [lead] XX XX XX XX ...
 * @param[in] lead: Leading string
 * @param[in] data: Pointer to data
 * @param[in] start: Start index in data to print
 * @param[in] len: Length want to print
 * @note Print each byte as a hexadecimal number, upper-case, start + len must be less than actual length of data
 * @retval
 */
void uds_print_data(const char* lead, const uint8_t* data, uint32_t start, uint32_t len) {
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
