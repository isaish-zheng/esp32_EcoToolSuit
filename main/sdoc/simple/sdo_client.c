/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        sdo_client.c
* @author      zyd
* @version     v1.0.0
* @date        2026-09-29
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#include "sdo_client.h"

/* Event bits */

/* Bit 4: main task receives notification of stop main task from other */
#define EV_BIT_MAIN_RECV_STOP_FROM_OTHER (1 << 3)

/* Logging tag */
static const char* TAG = "sdo_simple";

/* Main task handle */
static TaskHandle_t s_main_task_handle = NULL;

/* SDO client request queue */
static QueueHandle_t s_req_queue = NULL;

/* TWAI received frame queue */
static QueueHandle_t s_rx_queue = NULL;

/* Encrypt module initializing key */
static const uint8_t s_key_for_encrypt[8] = {0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38};

/**
 * @brief CAN frame received callback
 * @param[in] frame: Pointer to CAN frame received
 * @param[in] user_ctx: User context
 * @retval A value of bool type
 * @note
 */
static esp_err_t _rx_frame(const can_wrap_frame_t* frame, void* user_ctx) {
    xQueueSend(s_rx_queue, frame, 0);
    return ESP_OK;
}

/**
 * @brief Read data from SDO server
 * @param[in] nodeid: Node ID of the SDO server
 * @param[in] index: Index of the object
 * @param[in] subindex: Sub-index of the object
 * @param[in] timeout_ms: Timeout in milliseconds
 * @param[out] data: Pointer to the buffer to store the read data
 * @param[in] size: Size of the buffer
 * @retval A value of esp_err_t type
 * @note The data is in big-endian format
 */
static esp_err_t _sdo_client_read(uint8_t nodeid, uint16_t index, uint8_t subindex, uint32_t timeout_ms, uint8_t* data,
                                  size_t size) {
    ESP_RETURN_ON_FALSE(0 < nodeid && 128 > nodeid && data && size > 0 && size <= SDO_PROTO_PAYLOAD_SIZE,
                        ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    uint32_t tx_cobid = SDO_PROTO_C2S_BASE_ID + nodeid;
    uint32_t rx_cobid = SDO_PROTO_S2C_BASE_ID + nodeid;
    uint8_t ibuf[TWAI_FRAME_MAX_LEN] = {0};
    uint8_t obuf[TWAI_FRAME_MAX_LEN] = {0};
    uint8_t* tx_buf = ibuf;

    ibuf[0] = SDO_PROTO_REQ_READ;
    ibuf[1] = index & 0xFF;
    ibuf[2] = index >> 8 & 0xFF;
    ibuf[3] = subindex;
    if (SDO_ENCRYPTED_INDEX == index) {
        encrypt_api_encrypt(ibuf, obuf);
        tx_buf = obuf;
        tx_cobid -= 1;
        rx_cobid -= 1;
    }

    can_wrap_frame_t rx_frame = {0};
    if (s_rx_queue) {
        while (xQueueReceive(s_rx_queue, &rx_frame, 0) == pdTRUE) {
        }
    }
    memset(&rx_frame, 0, sizeof(rx_frame));

    can_wrap_frame_t tx_frame = {0};
    tx_frame.header.id = tx_cobid;
    tx_frame.header.dlc = sizeof(ibuf);
    memcpy(tx_frame.buffer, tx_buf, sizeof(ibuf));
    if (ESP_OK != can_wrap_transmit(&tx_frame)) {
        return ESP_ERR_TIMEOUT;
    }
    // if (ESP_OK != twai_node_transmit_wait_all_done(s_twai_node_handle, SDO_CLIENT_READ_TIMEOUT_MS)) {
    //     return ESP_ERR_TIMEOUT;
    // }

    uint32_t start = utils_get_ms();
    uint32_t elapsed = 0;
    uint32_t remain = 0;
    while (1) {
        elapsed = utils_get_ms() - start;
        if (elapsed > timeout_ms) {
            return ESP_ERR_TIMEOUT;
        }

        remain = timeout_ms - elapsed;
        if (xQueueReceive(s_rx_queue, &rx_frame, pdMS_TO_TICKS(remain)) != pdTRUE) {
            return ESP_ERR_TIMEOUT;
        }

        if (rx_frame.header.id != rx_cobid) {
            continue;
        }

        ESP_RETURN_ON_FALSE(4 + size == rx_frame.header.dlc, ESP_FAIL, TAG, "Response data size mismatch");
        if (4 == size) {
            ESP_RETURN_ON_FALSE(SDO_PROTO_RES_READ_4BYTE == rx_frame.buffer[0], ESP_FAIL, TAG,
                                "Response data size mismatch");
        } else if (3 == size) {
            ESP_RETURN_ON_FALSE(SDO_PROTO_RES_READ_3BYTE == rx_frame.buffer[0], ESP_FAIL, TAG,
                                "Response data size mismatch");
        } else if (2 == size) {
            ESP_RETURN_ON_FALSE(SDO_PROTO_RES_READ_2BYTE == rx_frame.buffer[0], ESP_FAIL, TAG,
                                "Response data size mismatch");
        } else if (1 == size) {
            ESP_RETURN_ON_FALSE(SDO_PROTO_RES_READ_1BYTE == rx_frame.buffer[0], ESP_FAIL, TAG,
                                "Response data size mismatch");
        }
        ESP_RETURN_ON_FALSE(
            rx_frame.buffer[1] == ibuf[1] && rx_frame.buffer[2] == ibuf[2] && rx_frame.buffer[3] == ibuf[3], ESP_FAIL,
            TAG, "Response index mismatch");

        memcpy(data, rx_frame.buffer + 4, size);
        return ESP_OK;
    }

    return ESP_FAIL;
}

/**
 * @brief Write data to SDO server
 * @param[in] nodeid: Node ID of the SDO server
 * @param[in] index: Index of the object
 * @param[in] subindex: Sub-index of the object
 * @param[in] timeout_ms: Timeout in milliseconds
 * @param[in] data: Pointer to the buffer to store the write data
 * @param[in] size: Size of the buffer
 * @param[in] isQuick: Whether to use quick write or not
 * @retval A value of esp_err_t type
 * @note The data should be in big-endian format
 */
static esp_err_t _sdo_client_write(uint8_t nodeid, uint16_t index, uint8_t subindex, uint32_t timeout_ms, uint8_t* data,
                                   size_t size, bool isQuick) {
    ESP_RETURN_ON_FALSE(0 < nodeid && 128 > nodeid && data && size > 0 && size <= SDO_PROTO_PAYLOAD_SIZE,
                        ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    uint32_t tx_cobid = SDO_PROTO_C2S_BASE_ID + nodeid;
    uint32_t rx_cobid = SDO_PROTO_S2C_BASE_ID + nodeid;
    uint8_t ibuf[TWAI_FRAME_MAX_LEN] = {0};
    uint8_t obuf[TWAI_FRAME_MAX_LEN] = {0};
    uint8_t* tx_buf = ibuf;

    if (isQuick) {
        ibuf[0] = SDO_PROTO_REQ_QWRITE;
    } else {
        if (4 == size) {
            ibuf[0] = SDO_PROTO_REQ_WRITE_4BYTE;
        } else if (3 == size) {
            ibuf[0] = SDO_PROTO_REQ_WRITE_3BYTE;
        } else if (2 == size) {
            ibuf[0] = SDO_PROTO_REQ_WRITE_2BYTE;
        } else if (1 == size) {
            ibuf[0] = SDO_PROTO_REQ_WRITE_1BYTE;
        }
    }

    ibuf[1] = index & 0xFF;
    ibuf[2] = index >> 8 & 0xFF;
    ibuf[3] = subindex;
    memcpy(&ibuf[4], data, size);

    if (SDO_ENCRYPTED_INDEX == index) {
        encrypt_api_encrypt(ibuf, obuf);
        tx_buf = obuf;
        tx_cobid -= 1;
        rx_cobid -= 1;
    }

    can_wrap_frame_t rx_frame = {0};
    if (s_rx_queue) {
        while (xQueueReceive(s_rx_queue, &rx_frame, 0) == pdTRUE) {
        }
    }
    memset(&rx_frame, 0, sizeof(rx_frame));

    can_wrap_frame_t tx_frame = {0};
    tx_frame.header.id = tx_cobid;
    tx_frame.header.dlc = sizeof(ibuf);
    memcpy(tx_frame.buffer, tx_buf, sizeof(ibuf));
    if (ESP_OK != can_wrap_transmit(&tx_frame)) {
        return ESP_ERR_TIMEOUT;
    }
    // if (ESP_OK != twai_node_transmit_wait_all_done(s_twai_node_handle, SDO_CLIENT_WRITE_TIMEOUT_MS)) {
    //     return ESP_ERR_TIMEOUT;
    // }

    uint32_t start = utils_get_ms();
    uint32_t elapsed = 0;
    uint32_t remain = 0;
    while (1) {
        elapsed = utils_get_ms() - start;
        if (elapsed > timeout_ms) {
            return ESP_ERR_TIMEOUT;
        }

        remain = timeout_ms - elapsed;
        if (xQueueReceive(s_rx_queue, &rx_frame, pdMS_TO_TICKS(remain)) != pdTRUE) {
            return ESP_ERR_TIMEOUT;
        }
        // ESP_LOGW(TAG, "Rx %3lx [%d] %x %x %x %x %x %x %x %x", rx_frame.header.id, rx_frame.header.dlc,
        //          rx_frame.buffer[0], rx_frame.buffer[1], rx_frame.buffer[2], rx_frame.buffer[3], rx_frame.buffer[4],
        //          rx_frame.buffer[5], rx_frame.buffer[6], rx_frame.buffer[7]);

        if (rx_frame.header.id != rx_cobid) {
            continue;
        }

        ESP_RETURN_ON_FALSE(4 + size == rx_frame.header.dlc, ESP_FAIL, TAG, "Response data size mismatch");
        ESP_RETURN_ON_FALSE(SDO_PROTO_RES_WRITE_OK == rx_frame.buffer[0], ESP_FAIL, TAG, "Response status error");
        ESP_RETURN_ON_FALSE(
            rx_frame.buffer[1] == ibuf[1] && rx_frame.buffer[2] == ibuf[2] && rx_frame.buffer[3] == ibuf[3], ESP_FAIL,
            TAG, "Response index mismatch");

        memcpy(data, rx_frame.buffer + 4, size);
        return ESP_OK;
    }

    return ESP_FAIL;
}

/**
 * @brief Stop SDO client
 * @param
 * @retval
 * @note
 */
void _sdo_client_stop(const sdo_client_req_t* req) {
    ESP_LOGW(TAG, "Stop SDO client task ...");
    /* Notify the main task to stop */
    ESP_RETURN_VOID_ON_FALSE(s_main_task_handle, TAG, "Stop SDO client failed, task handle is NULL");
    ESP_RETURN_VOID_ON_FALSE(pdTRUE == xTaskNotify(s_main_task_handle, EV_BIT_MAIN_RECV_STOP_FROM_OTHER, eSetBits), TAG,
                             "Notify task '%s' failed", SDO_CLIENT_TASK_NAME);
    sdo_client_respose(req, SDO_CLIENT_RES_STATUS_OK, 0);
}

/**
 * @brief Handle SDO client request
 * @param[in] nodeid: Node ID of the SDO server
 * @param[in] req: Pointer to sdo_client_req_t
 * @retval
 * @note
 */
static void _handle_req(uint8_t nodeid, sdo_client_req_t* req) {
    ESP_RETURN_VOID_ON_FALSE(req, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    uint16_t index = req->index;
    uint8_t subindex = req->subindex;
    uint8_t* buf = req->data;
    uint32_t val = 0;

    switch (req->cmd) {
        case SDO_CLIENT_REQ_CMD_READ:
            ret = _sdo_client_read(nodeid, index, subindex, SDO_CLIENT_READ_TIMEOUT_MS, buf, SDO_PROTO_PAYLOAD_SIZE);
            if (ESP_OK == ret) {
                val = (buf[0]) | (buf[1] << 8) | (buf[2] << 16) | (buf[3] << 24);
                sdo_client_respose(req, SDO_CLIENT_RES_STATUS_OK, val);
                ESP_LOGI(TAG, "SDO read succeed: 0x%04X-0x%02X, val=0x%08lX", index, subindex, val);
            } else if (ESP_ERR_TIMEOUT == ret) {
                sdo_client_respose(req, SDO_CLIENT_RES_STATUS_TIMEOUT, 0);
                ESP_LOGE(TAG, "SDO read timeout: 0x%04X-0x%02X", index, subindex);
            } else {
                sdo_client_respose(req, SDO_CLIENT_RES_STATUS_FAIL, 0);
                ESP_LOGE(TAG, "SDO read failed: 0x%04X-0x%02X", index, subindex);
            }
            break;

        case SDO_CLIENT_REQ_CMD_WRITE:
            ret = _sdo_client_write(nodeid, index, subindex, SDO_CLIENT_WRITE_TIMEOUT_MS, buf, SDO_PROTO_PAYLOAD_SIZE,
                                    false);
            if (ESP_OK == ret) {
                val = (buf[0]) | (buf[1] << 8) | (buf[2] << 16) | (buf[3] << 24);
                sdo_client_respose(req, SDO_CLIENT_RES_STATUS_OK, val);
                ESP_LOGI(TAG, "SDO write succeed: 0x%04X-0x%02X, val=0x%08lX", index, subindex, val);
            } else if (ESP_ERR_TIMEOUT == ret) {
                sdo_client_respose(req, SDO_CLIENT_RES_STATUS_TIMEOUT, 0);
                ESP_LOGE(TAG, "SDO write timeout: 0x%04X-0x%02X", index, subindex);
            } else {
                sdo_client_respose(req, SDO_CLIENT_RES_STATUS_FAIL, 0);
                ESP_LOGE(TAG, "SDO write failed: 0x%04X-0x%02X", index, subindex);
            }
            break;

        case SDO_CLIENT_REQ_CMD_QWRITE:
            ret = _sdo_client_write(nodeid, index, subindex, SDO_CLIENT_WRITE_TIMEOUT_MS, buf, SDO_PROTO_PAYLOAD_SIZE,
                                    true);
            if (ESP_OK == ret) {
                val = (buf[0]) | (buf[1] << 8) | (buf[2] << 16) | (buf[3] << 24);
                sdo_client_respose(req, SDO_CLIENT_RES_STATUS_OK, val);
                ESP_LOGI(TAG, "SDO quick write succeed: 0x%04X-0x%02X, val=0x%08lX", index, subindex, val);
            } else if (ESP_ERR_TIMEOUT == ret) {
                sdo_client_respose(req, SDO_CLIENT_RES_STATUS_TIMEOUT, 0);
                ESP_LOGE(TAG, "SDO quick write timeout: 0x%04X-0x%02X", index, subindex);
            } else {
                sdo_client_respose(req, SDO_CLIENT_RES_STATUS_FAIL, 0);
                ESP_LOGE(TAG, "SDO quick write failed: 0x%04X-0x%02X", index, subindex);
            }
            break;

        case SDO_CLIENT_REQ_CMD_STOP:
            _sdo_client_stop(req);
            break;

        default:
            sdo_client_respose(req, SDO_CLIENT_RES_STATUS_FAIL, 0);
            break;
    }
}

/**
 * @brief Main task(SDO client task)
 * @param[in] pvParameters: Parameters for the task, it's the sdo_client_config_t pointer
 * @retval
 * @note
 */
static void _main_task(void* pvParameters) {
    esp_err_t ret = ESP_OK;
    uint32_t notified_value = 0;

    ESP_LOGW(TAG, "Task '%s' started on core %d", __FUNCTION__, xPortGetCoreID());

    /* Get configuration */
    const sdo_client_req_t* config = (sdo_client_req_t*)pvParameters;
    ESP_GOTO_ON_FALSE(config, ESP_ERR_INVALID_ARG, main_end, TAG, "Invalid parameters");

    ESP_LOGI(TAG, "SDO client bitrate: %ld kbps, node_id: 0x%X", config->bitrate_kbps, config->nodeid);

    remote_log(REMOTE_LOG_TYPE_MSG, "SDO 参数：波特率 %ldkbps, 节点地址 0x%X", config->bitrate_kbps, config->nodeid);

    /* Create rx frame queue */
    s_rx_queue = xQueueCreate(SDO_CLIENT_RX_FRAME_QUEUE_DEPTH, sizeof(can_wrap_frame_t));
    ESP_GOTO_ON_FALSE(s_rx_queue, ESP_ERR_NO_MEM, main_end, TAG, "Rx frame queue create failed");

    /* Create req queue */
    s_req_queue = xQueueCreate(SDO_CLIENT_REQ_QUEUE_DEPTH, sizeof(sdo_client_req_t));
    ESP_GOTO_ON_FALSE(s_req_queue, ESP_ERR_NO_MEM, main_end, TAG, "Req queue create failed");

    /* Initialize TWAI node */
    // ESP_GOTO_ON_ERROR(twai_init_node(config->bitrate_kbps * 1000, &s_twai_node_handle), main_end, TAG,
    //                   "twai_init_node failed");
    /* Configure acceptance filter */
    // twai_mask_filter_config_t data_filter = {
    //     .id = SDO_PROTO_S2C_BASE_ID,
    //     .mask = 0x780,
    //     .is_ext = false,
    // };
    // ESP_GOTO_ON_ERROR(twai_node_config_mask_filter(s_twai_node_handle, 0, &data_filter), main_end, TAG,
    //                   "twai_node_config_mask_filter failed");

    /* Configure CAN wrapper */
    ESP_LOGW(TAG, "Current bitrate is %lu bps, need %lu bps", can_wrap_get_bitrate(), config->bitrate_kbps * 1000);
    if (can_wrap_get_bitrate() != config->bitrate_kbps * 1000) {
        ESP_GOTO_ON_ERROR(can_wrap_reconfig_bitrate(config->bitrate_kbps * 1000), main_end, TAG,
                          "can_reconfig_bitrate failed");
        ESP_LOGW(TAG, "Reconfig bitrate to %lu bps succeed", config->bitrate_kbps * 1000);
    }

    int32_t allowed_ids[] = {
        SDO_PROTO_S2C_BASE_ID + config->nodeid,
        SDO_PROTO_S2C_BASE_ID + config->nodeid - 1,
    };
    ret = can_wrap_register_listener(_rx_frame, allowed_ids, sizeof(allowed_ids) / sizeof(allowed_ids[0]), NULL);
    ret = ESP_ERR_NOT_ALLOWED == ret ? ESP_OK : ret;
    ESP_GOTO_ON_FALSE(ESP_OK == ret, ret, main_end, TAG, "can_wrap_register_listener failed");

    /* Send a message to test CAN bus */
    can_wrap_test(false);

    /* Initialize encrypt for read/write encrypted node, like GPS node */
    ESP_GOTO_ON_FALSE(encrypt_api_init((const uint8_t*)s_key_for_encrypt) == 0, ESP_FAIL, main_end, TAG,
                      "encrypt_api_init failed");

    sdo_client_respose(config, SDO_CLIENT_RES_STATUS_OK, 0);

    /* Store parameter */
    nvs_opt_set(NVS_TYPE_U32, "sdo_baud", &config->bitrate_kbps, sizeof(uint32_t));
    nvs_opt_set(NVS_TYPE_U8, "sdo_nodeid", &config->nodeid, sizeof(uint8_t));

    sdo_client_req_t req = {0};
    while (true) {
        memset(&req, 0, sizeof(req));
        if (pdTRUE == xQueueReceive(s_req_queue, (void*)&req, 0)) {
            _handle_req(config->nodeid, &req);
        }

        /* Wait for notification of stop from other */
        if (pdTRUE == xTaskNotifyWait(0xFFFFFFFF, 0xFFFFFFFF, &notified_value,
                                      pdMS_TO_TICKS(SDO_CLIENT_REQ_QUEUE_INTERVAL_MS)) &&
            notified_value & EV_BIT_MAIN_RECV_STOP_FROM_OTHER) {
            ESP_LOGW(TAG, "%s(%d): Receive stop from other", __FUNCTION__, __LINE__);
            break;
        }
    }

main_end:
    can_wrap_unregister_listener(_rx_frame);

    if (s_req_queue) {
        vQueueDelete(s_req_queue);
        s_req_queue = NULL;
    }

    if (s_rx_queue) {
        vQueueDelete(s_rx_queue);
        s_rx_queue = NULL;
    }

    if (ESP_OK != ret) {
        remote_log(REMOTE_LOG_TYPE_ERR, "SDO 操作失败，已停止任务");
    }

    UBaseType_t remaining = uxTaskGetStackHighWaterMark(NULL);
    ESP_LOGW(TAG, "Task '%s' exited from core %d, stack remaining: %u bytes", __FUNCTION__, xPortGetCoreID(),
             remaining * sizeof(StackType_t));

    s_main_task_handle = NULL;
    vTaskDelete(NULL);
}

/**
 * @brief Start main task(SDO client task)
 * @param[in] config: A pointer to struct 'sdo_client_req_t'
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t sdo_client_start(const sdo_client_req_t* config) {
    esp_err_t ret = ESP_OK;

    ESP_GOTO_ON_FALSE(config, ESP_ERR_INVALID_ARG, start_end, TAG, "Invalid parameters");

    ESP_GOTO_ON_FALSE(!s_main_task_handle, ESP_ERR_NOT_FINISHED, start_end, TAG, "Task '%s' is already running",
                      SDO_CLIENT_TASK_NAME);

    /* Start main task */
    BaseType_t task_created =
        xTaskCreatePinnedToCore(_main_task, SDO_CLIENT_TASK_NAME, SDO_CLIENT_TASK_STACK_SIZE, (sdo_client_req_t*)config,
                                SDO_CLIENT_TASK_PRIORITY, &s_main_task_handle, SDO_CLIENT_TASK_CORE_ID);
    ESP_GOTO_ON_FALSE(pdTRUE == task_created, ESP_FAIL, start_end, TAG, "Start task '%s' failed", SDO_CLIENT_TASK_NAME);

start_end:
    if (ESP_OK == ret) {
        ;
    } else if (ESP_ERR_NOT_FINISHED == ret) {
        sdo_client_respose(config, SDO_CLIENT_RES_STATUS_SDOHASRUN, 0);
    } else {
        sdo_client_respose(config, SDO_CLIENT_RES_STATUS_FAIL, 0);
    }

    return ret;
}

/**
 * @brief Request to read or write by SDO client
 * @param[in] req: Pointer to struct 'sdo_client_config_t'
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t sdo_client_request(const sdo_client_req_t* req) {
    esp_err_t ret = ESP_OK;
    ESP_GOTO_ON_FALSE(req, ESP_ERR_INVALID_ARG, sdo_client_request_end, TAG, "Invalid parameters");

    ESP_GOTO_ON_FALSE(s_main_task_handle, ESP_ERR_NOT_FINISHED, sdo_client_request_end, TAG, "Task not running");

    ESP_GOTO_ON_FALSE(s_req_queue, ESP_ERR_NOT_FINISHED, sdo_client_request_end, TAG, "Req queue not initialized");

    ESP_GOTO_ON_FALSE(pdTRUE == xQueueSend(s_req_queue, (void*)req, portMAX_DELAY), ESP_FAIL, sdo_client_request_end,
                      TAG, "Send req failed");
    ESP_LOGI(TAG, "%s(%d): Sent req (id=%lu, cmd=0x%02X)", __FUNCTION__, __LINE__, req->id, req->cmd);

sdo_client_request_end:
    if (ESP_ERR_NOT_FINISHED == ret) {
        sdo_client_respose(req, SDO_CLIENT_RES_STATUS_SDOCLOSED, 0);
    } else if (ESP_OK != ret) {
        sdo_client_respose(req, SDO_CLIENT_RES_STATUS_FAIL, 0);
    }

    return ret;
}

/****************EOF****************/
