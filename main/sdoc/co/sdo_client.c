/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        sdo_client.c
* @author      zyd
* @version     v1.0.0
* @date        2026-09-14
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#include "sdo_client.h"

/* Event bits */

/* Bit 0: poll task receives notification of start poll from main task */
#define EV_BIT_POLL_RECV_START_FROM_MAIN (1 << 0)
/* Bit 2: poll task receives notification of stop from main task */
#define EV_BIT_POLL_RECV_STOP_FROM_MAIN (1 << 1)

/* Bit 0: main task receives notification that poll task has been started */
#define EV_BIT_MAIN_RECV_STARTED_FROM_POLL (1 << 0)
/* Bit 1: main task receives notification that poll task is polling */
#define EV_BIT_MAIN_RECV_POLLING_FROM_POLL (1 << 1)
/* Bit 3: main task receives notification that poll task has been stoped */
#define EV_BIT_MAIN_RECV_STOPED_FROM_POLL (1 << 2)
/* Bit 4: main task receives notification of stop main task from other */
#define EV_BIT_MAIN_RECV_STOP_FROM_OTHER (1 << 3)

/* CANopen local node ID */
#define CANOPEN_LOCAL_NODE_ID (0x01)
/* CANopen service default timeout */
#define CANOPEN_DEFAULT_TIMEOUT_MS (1000)

/* Logging tag */
static const char* TAG = "sdo_client";

/* CANopen object */
static CO_t* s_co = NULL;

/* Main task handle */
static TaskHandle_t s_main_task_handle = NULL;

/* Poll task handle */
static TaskHandle_t s_poll_task_handle = NULL;

/* SDO client request queue */
static QueueHandle_t s_req_queue = NULL;

/* Encrypt module initializing key */
static const uint8_t s_key_for_encrypt[8] = {0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38};
/* The response data from the encrypted node obtained in the storage interrupt context.
   The first byte is dlc, others is the payload data */
static volatile uint8_t s_encrypt_rx_buf[9];
/* Whether the encrypted node has received the response data */
static volatile bool s_encrypt_rx_ready = false;

/**
 * @brief Poll task(CANopen process task)
 * @param[in] pvParameters: A struct 'CO_t'
 * @retval A value of esp_err_t type
 * @note
 */
static void _poll_task(void* pvParameters) {
    esp_err_t ret = ESP_OK;
    uint32_t notified_value = 0;

    /* Notify the main task that this task has been started */
    if (s_main_task_handle) {
        ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotify(s_main_task_handle, EV_BIT_MAIN_RECV_STARTED_FROM_POLL, eSetBits),
                          ESP_FAIL, poll_end, TAG, "Notify task '%s' failed", SDO_CLIENT_TASK_NAME);
    }
    ESP_LOGW(TAG, "Task '%s' started on core %d", __FUNCTION__, xPortGetCoreID());

    CO_t* co = (CO_t*)pvParameters;
    ESP_GOTO_ON_FALSE(co, ESP_ERR_INVALID_ARG, poll_end, TAG, "Invalid parameters");

    /* Wait for notification of start poll from main task, or stop */
    while (xTaskNotifyWait(0xFFFFFFFF, 0xFFFFFFFF, &notified_value, portMAX_DELAY) == pdTRUE) {
        if (notified_value & EV_BIT_POLL_RECV_STOP_FROM_MAIN) {
            goto poll_end;
        } else if (notified_value & EV_BIT_POLL_RECV_START_FROM_MAIN) {
            break;
        }
    }

    /* Notify the main task that this task is polling */
    if (s_main_task_handle) {
        ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotify(s_main_task_handle, EV_BIT_MAIN_RECV_POLLING_FROM_POLL, eSetBits),
                          ESP_FAIL, poll_end, TAG, "Notify task '%s' failed", SDO_CLIENT_TASK_NAME);
    }

    /* Polling */
    int64_t last = utils_get_us();
    while (true) {
        int64_t now = utils_get_us();
        uint32_t diff = (uint32_t)(now - last);
        last = now;
        CO_process(co, false, diff, NULL);
        // vTaskDelay(pdMS_TO_TICKS(CANOPEN_POLL_INTERVAL_MS));

        /* Wait for notification of stop from main task */
        if (pdTRUE ==
                xTaskNotifyWait(0xFFFFFFFF, 0xFFFFFFFF, &notified_value, pdMS_TO_TICKS(CANOPEN_POLL_INTERVAL_MS)) &&
            notified_value & EV_BIT_POLL_RECV_STOP_FROM_MAIN) {
            break;
        }
    }

poll_end:
    /* Notify the main task that this task has been stoped */
    if (s_main_task_handle) {
        ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotify(s_main_task_handle, EV_BIT_MAIN_RECV_STOPED_FROM_POLL, eSetBits),
                          ESP_FAIL, poll_end, TAG, "Notify task '%s' failed", SDO_CLIENT_TASK_NAME);
    }

    (void)ret;
    UBaseType_t remaining = uxTaskGetStackHighWaterMark(NULL);
    ESP_LOGW(TAG, "Task '%s' exited from core %d, stack remaining: %u bytes", __FUNCTION__, xPortGetCoreID(),
             remaining * sizeof(StackType_t));

    vTaskDelete(NULL);
}

/**
 * @brief Setup SDO client
 * @param[in] cli: Pointer to CO_SDOclient_t
 * @param[in] nodeId: Node ID of the SDO server
 * @retval A value of esp_err_t type
 * @note
 */
static esp_err_t _sdo_client_setup(CO_SDOclient_t* cli, uint8_t nodeId) {
    ESP_RETURN_ON_FALSE(cli && nodeId >= 1 && nodeId <= 127, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    if (CO_SDO_RT_ok_communicationEnd ==
        CO_SDOclient_setup(cli, SDO_PROTO_C2S_BASE_ID + nodeId, SDO_PROTO_S2C_BASE_ID + nodeId, nodeId)) {
        return ESP_OK;
    }
    return ESP_FAIL;
}

/**
 * @brief Read data from SDO server
 * @param[in] co: Pointer to CO_t
 * @param[in] index: Index of the object
 * @param[in] subindex: Sub-index of the object
 * @param[out] data: Pointer to the buffer to store the read data
 * @param[in] size: Size of the buffer
 * @retval A value of esp_err_t type
 * @note The data is in big-endian format
 */
static esp_err_t _sdo_client_read(CO_t* co, uint16_t index, uint8_t subindex, uint8_t* data, size_t size) {
    ESP_RETURN_ON_FALSE(co && data && size > 0 && size <= SDO_PROTO_PAYLOAD_SIZE, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid parameters");

    CO_SDOclient_t* cli = &co->SDOclient[0];

    if (SDO_ENCRYPTED_INDEX != index) {
        CO_SDO_return_t sdoRet = CO_SDO_RT_ok_communicationEnd;
        CO_SDO_abortCode_t abortCode = CO_SDO_AB_NONE;
        uint8_t rbuf[SDO_PROTO_PAYLOAD_SIZE] = {0};
        size_t sizeIndicated = 0;
        size_t sizeTransferred = 0;

        sdoRet = CO_SDOclientUploadInitiate(cli, index, subindex, SDO_CLIENT_READ_TIMEOUT_MS, false);
        if (sdoRet != CO_SDO_RT_ok_communicationEnd) {
            return ESP_FAIL;
        }

        int64_t last_time = utils_get_us();
        do {
            int64_t now = utils_get_us();
            uint32_t time_diff_us = (uint32_t)(now - last_time);
            last_time = now;

            sdoRet = CO_SDOclientUpload(cli, time_diff_us, false, &abortCode, &sizeIndicated, &sizeTransferred, NULL);
            if (sdoRet < 0) {
                ESP_LOGE(TAG, "sdoRet: %d, abortCode: 0x%08lX", sdoRet, abortCode);
                if (CO_SDO_AB_TIMEOUT == abortCode) {
                    return ESP_ERR_TIMEOUT;
                }
                return ESP_FAIL;
                if (CO_SDO_AB_TIMEOUT == abortCode) {
                    return ESP_ERR_TIMEOUT;
                }
                return ESP_FAIL;
            }
            vTaskDelay(pdMS_TO_TICKS(SDO_CLIENT_READ_POLL_INTERVAL_MS));
        } while (sdoRet > 0);

        ESP_RETURN_ON_FALSE(size == CO_SDOclientUploadBufRead(cli, rbuf, size), ESP_FAIL, TAG,
                            "Response data size mismatch");

        memcpy(data, rbuf, size);
        return ESP_OK;
    }

    /* Read encrypted node */

    uint8_t ibuf[8] = {0};
    uint8_t obuf[8] = {0};

    ibuf[0] = SDO_PROTO_REQ_READ;
    ibuf[1] = index & 0xFF;
    ibuf[2] = index >> 8 & 0xFF;
    ibuf[3] = subindex;
    encrypt_api_encrypt(ibuf, obuf);

    can_wrap_frame_t tx_frame = {0};
    tx_frame.header.id = cli->nodeIDOfTheSDOServer + SDO_PROTO_C2S_BASE_ID - 1;
    tx_frame.header.dlc = sizeof(obuf);
    memcpy(tx_frame.buffer, obuf, sizeof(obuf));
    if (ESP_OK != can_wrap_transmit(&tx_frame)) {
        return ESP_ERR_TIMEOUT;
    }
    // if (ESP_OK != twai_node_transmit_wait_all_done(s_twai_node_handle, SDO_CLIENT_READ_TIMEOUT_MS)) {
    //     return ESP_ERR_TIMEOUT;
    // }

    // CO_CANtx_t* txBuffer = CO_CANtxBufferInit(co->CANmodule, 0, 0x5FB, false, 8, false);
    // if (txBuffer != NULL) {
    //     for (int i = 0; i < 8; i++) {
    //         txBuffer->data[i] = encrypted_data[i];
    //     }
    //     CO_CANsend(CANmodule, txBuffer);
    // }

    uint32_t cost = 0;
    do {
        if (s_encrypt_rx_ready) {
            s_encrypt_rx_ready = false;

            uint8_t dlc = s_encrypt_rx_buf[0];
            uint8_t buf[8] = {0};
            for (uint8_t i = 0; i < dlc; i++) {
                buf[i] = s_encrypt_rx_buf[i + 1];
            }

            ESP_RETURN_ON_FALSE(4 + size == dlc, ESP_FAIL, TAG, "Response data size mismatch");
            if (4 == size) {
                ESP_RETURN_ON_FALSE(SDO_PROTO_RES_READ_4BYTE == buf[0], ESP_FAIL, TAG, "Response data size mismatch");
            } else if (3 == size) {
                ESP_RETURN_ON_FALSE(SDO_PROTO_RES_READ_3BYTE == buf[0], ESP_FAIL, TAG, "Response data size mismatch");
            } else if (2 == size) {
                ESP_RETURN_ON_FALSE(SDO_PROTO_RES_READ_2BYTE == buf[0], ESP_FAIL, TAG, "Response data size mismatch");
            } else if (1 == size) {
                ESP_RETURN_ON_FALSE(SDO_PROTO_RES_READ_1BYTE == buf[0], ESP_FAIL, TAG, "Response data size mismatch");
            }
            ESP_RETURN_ON_FALSE(buf[1] == ibuf[1] && buf[2] == ibuf[2] && buf[3] == ibuf[3], ESP_FAIL, TAG,
                                "Response index mismatch");

            memcpy(data, buf + 4, size);
            return ESP_OK;
        }

        vTaskDelay(pdMS_TO_TICKS(SDO_CLIENT_READ_POLL_INTERVAL_MS));
        cost += SDO_CLIENT_READ_POLL_INTERVAL_MS;
        if (cost > SDO_CLIENT_READ_TIMEOUT_MS) {
            return ESP_ERR_TIMEOUT;
        }
    } while (1);

    return ESP_FAIL;
}

/**
 * @brief Write data to SDO server
 * @param[in] co: Pointer to CO_t
 * @param[in] index: Index of the object
 * @param[in] subindex: Sub-index of the object
 * @param[in] data: Pointer to the buffer to store the write data
 * @param[in] size: Size of the buffer
 * @retval A value of esp_err_t type
 * @note The data should be in big-endian format
 */
static esp_err_t _sdo_client_write(CO_t* co, uint16_t index, uint8_t subindex, uint8_t* data, size_t size) {
    ESP_RETURN_ON_FALSE(co && data && size > 0 && size <= SDO_PROTO_PAYLOAD_SIZE, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid parameters");

    CO_SDOclient_t* cli = &co->SDOclient[0];

    if (SDO_ENCRYPTED_INDEX != index) {
        CO_SDO_return_t sdoRet = CO_SDO_RT_ok_communicationEnd;
        CO_SDO_abortCode_t abortCode = CO_SDO_AB_NONE;
        size_t sizeTransferred = 0;

        ESP_RETURN_ON_FALSE(
            CO_SDO_RT_ok_communicationEnd ==
                CO_SDOclientDownloadInitiate(cli, index, subindex, size, SDO_CLIENT_WRITE_TIMEOUT_MS, false),
            ESP_FAIL, TAG, "");

        ESP_RETURN_ON_FALSE(size == CO_SDOclientDownloadBufWrite(cli, data, size), ESP_FAIL, TAG,
                            "Write size mismatch");

        do {
            sdoRet = CO_SDOclientDownload(cli, SDO_CLIENT_WRITE_POLL_INTERVAL_MS * 1000, false, false, &abortCode,
                                          &sizeTransferred, NULL);
            if (sdoRet < 0) {
                ESP_LOGE(TAG, "sdoRet: %d, abortCode: 0x%08lX", sdoRet, abortCode);
                if (CO_SDO_AB_TIMEOUT == abortCode) {
                    return ESP_ERR_TIMEOUT;
                }
                return ESP_FAIL;
            }
            vTaskDelay(pdMS_TO_TICKS(SDO_CLIENT_WRITE_POLL_INTERVAL_MS));
        } while (sdoRet > 0);

        return ESP_OK;
    }

    /* Write encrypted node */

    uint8_t ibuf[8] = {0};
    uint8_t obuf[8] = {0};

    if (4 == size) {
        ibuf[0] = SDO_PROTO_REQ_WRITE_4BYTE;
    } else if (3 == size) {
        ibuf[0] = SDO_PROTO_REQ_WRITE_3BYTE;
    } else if (2 == size) {
        ibuf[0] = SDO_PROTO_REQ_WRITE_2BYTE;
    } else if (1 == size) {
        ibuf[0] = SDO_PROTO_REQ_WRITE_1BYTE;
    }
    ibuf[1] = index & 0xFF;
    ibuf[2] = index >> 8 & 0xFF;
    ibuf[3] = subindex;
    memcpy(&ibuf[4], data, size);
    encrypt_api_encrypt(ibuf, obuf);

    can_wrap_frame_t tx_frame = {0};
    tx_frame.header.id = cli->nodeIDOfTheSDOServer + SDO_PROTO_C2S_BASE_ID - 1;
    tx_frame.header.dlc = sizeof(obuf);
    memcpy(tx_frame.buffer, obuf, sizeof(obuf));
    if (ESP_OK != can_wrap_transmit(&tx_frame)) {
        return ESP_ERR_TIMEOUT;
    }
    // if (ESP_OK != twai_node_transmit_wait_all_done(s_twai_node_handle, SDO_CLIENT_WRITE_TIMEOUT_MS)) {
    //     return ESP_ERR_TIMEOUT;
    // }

    uint32_t cost = 0;
    do {
        if (s_encrypt_rx_ready) {
            s_encrypt_rx_ready = false;

            uint8_t dlc = s_encrypt_rx_buf[0];
            uint8_t buf[8] = {0};
            for (uint8_t i = 0; i < dlc; i++) {
                buf[i] = s_encrypt_rx_buf[i + 1];
            }

            ESP_RETURN_ON_FALSE(4 + size == dlc, ESP_FAIL, TAG, "Response data size mismatch");
            ESP_RETURN_ON_FALSE(SDO_PROTO_RES_WRITE_OK == buf[0], ESP_FAIL, TAG, "Response status error");
            ESP_RETURN_ON_FALSE(buf[1] == ibuf[1] && buf[2] == ibuf[2] && buf[3] == ibuf[3], ESP_FAIL, TAG,
                                "Response index mismatch");

            memcpy(data, buf + 4, size);
            return ESP_OK;
        }

        vTaskDelay(pdMS_TO_TICKS(SDO_CLIENT_WRITE_POLL_INTERVAL_MS));
        cost += SDO_CLIENT_WRITE_POLL_INTERVAL_MS;
        if (cost > SDO_CLIENT_WRITE_TIMEOUT_MS) {
            return ESP_ERR_TIMEOUT;
        }
    } while (1);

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
 * @param[in] co: Pointer to CO_t
 * @param[in] req: Pointer to sdo_client_req_t
 * @retval
 * @note
 */
static void _handle_req(CO_t* co, sdo_client_req_t* req) {
    if (!co || !req) {
        return;
    }

    esp_err_t ret = ESP_OK;
    uint16_t index = req->index;
    uint8_t subindex = req->subindex;
    uint8_t* buf = req->data;
    uint32_t val = 0;

    switch (req->cmd) {
        case SDO_CLIENT_REQ_CMD_READ:
            ret = _sdo_client_read(co, index, subindex, buf, SDO_PROTO_PAYLOAD_SIZE);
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
            ret = _sdo_client_write(co, index, subindex, buf, SDO_PROTO_PAYLOAD_SIZE);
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
            sdo_client_respose(req, SDO_CLIENT_RES_STATUS_FAIL, 0);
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
 * @brief Callback function to receive encrypted data from SDO sever 
 * @param[in] object: Customed parameters
 * @param[in] rxMsg: The received message actually refers to a pointer to twai_frame_t
 * @retval
 * @note
 */
static void _encrypted_rx_cb(void* object, void* rxMsg) {
    uint8_t dlc = CO_CANrxMsg_readDLC(rxMsg);
    if (dlc > 8) dlc = 8;
    const uint8_t* data = CO_CANrxMsg_readData(rxMsg);
    s_encrypt_rx_buf[0] = dlc;
    for (uint8_t i = 0; i < 8; i++) {
        s_encrypt_rx_buf[1 + i] = (i < dlc) ? data[i] : 0;
    }
    s_encrypt_rx_ready = true;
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
    uint32_t errInfo = 0;

    ESP_LOGW(TAG, "Task '%s' started on core %d", __FUNCTION__, xPortGetCoreID());

    /* Get configuration */
    const sdo_client_req_t* config = (sdo_client_req_t*)pvParameters;
    ESP_GOTO_ON_FALSE(config, ESP_ERR_INVALID_ARG, main_end, TAG, "Invalid parameters");

    ESP_LOGI(TAG, "SDO client bitrate: %ld kbps, node_id: 0x%X", config->bitrate_kbps, config->nodeid);

    remote_log(REMOTE_LOG_TYPE_MSG, "SDO 参数：波特率 %ldkbps, 节点地址 0x%X", config->bitrate_kbps, config->nodeid);

    /* Create req queue */
    s_req_queue = xQueueCreate(SDO_CLIENT_REQ_QUEUE_LEN, sizeof(sdo_client_req_t));
    ESP_GOTO_ON_FALSE(s_req_queue, ESP_ERR_NO_MEM, main_end, TAG, "Req queue create failed");

    /* Initialize TWAI node */
    // ESP_GOTO_ON_ERROR(twai_init_node(config->bitrate_kbps * 1000, &s_twai_node_handle), main_end, TAG,
    //                   "twai_init_node failed");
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

    /* Create CANopen object */
    s_co = CO_new(NULL, NULL);
    ESP_GOTO_ON_FALSE(s_co, ESP_ERR_NO_MEM, main_end, TAG, "CO_new failed");

    /* Bind TWAI node handle to CANopen object */
    ESP_GOTO_ON_FALSE(CO_ERROR_NO == CO_CANinit(s_co, can_wrap_get_self(), 0), ESP_ERR_NO_MEM, main_end, TAG,
                      "CO_CANinit failed");

    /* Initialize CANopen object (NMT/EM/SDO etc.) */
    ESP_GOTO_ON_FALSE(
        CO_ERROR_NO == CO_CANopenInit(s_co, NULL, NULL, OD, NULL, CO_NMT_ERR_ON_ERR_REG | CO_NMT_ERR_ON_BUSOFF_HB, 0,
                                      CANOPEN_DEFAULT_TIMEOUT_MS, CANOPEN_DEFAULT_TIMEOUT_MS, false,
                                      CANOPEN_LOCAL_NODE_ID, &errInfo),
        ESP_ERR_NO_MEM, main_end, TAG, "CO_CANopenInit failed, errInfo: 0x%08X", errInfo);

    /* Register CAN receive callback */
    int32_t allowed_ids[] = {
        SDO_PROTO_S2C_BASE_ID + config->nodeid,
        SDO_PROTO_S2C_BASE_ID + config->nodeid - 1,
    };
    ret = can_wrap_register_listener(co_twai_rx_done_callback, allowed_ids,
                                     sizeof(allowed_ids) / sizeof(allowed_ids[0]), s_co->CANmodule);
    ret = ESP_ERR_NOT_ALLOWED == ret ? ESP_OK : ret;
    ESP_GOTO_ON_FALSE(ESP_OK == ret, ret, main_end, TAG, "can_wrap_register_listener failed");

    /* Send a message to test CAN bus */
    can_wrap_test(false);

    /* Set CAN module normal */
    CO_CANsetNormalMode(s_co->CANmodule);

    /* Start poll task */
    BaseType_t task_created =
        xTaskCreatePinnedToCore(_poll_task, CANOPEN_POLL_TASK_NAME, CANOPEN_POLL_TASK_STACK_SIZE, &s_co,
                                CANOPEN_POLL_TASK_PRIORITY, &s_poll_task_handle, CANOPEN_POLL_TASK_CORE_ID);
    ESP_GOTO_ON_FALSE(pdTRUE == task_created, ESP_FAIL, main_end, TAG, "Start task '%s' failed",
                      CANOPEN_POLL_TASK_NAME);
    /* Wait for notification that poll task has been started */
    ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotifyWait(0xFFFFFFFF, 0xFFFFFFFF, &notified_value,
                                                pdMS_TO_TICKS(SDO_CLIENT_TASK_WAIT_NOTIFY_TIMEOUT_MS)) &&
                          notified_value & EV_BIT_MAIN_RECV_STARTED_FROM_POLL,
                      ESP_FAIL, main_end, TAG, "Task '%s' execute failed", CANOPEN_POLL_TASK_NAME);
    /* Notify the poll task to start poll */
    ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotify(s_poll_task_handle, EV_BIT_POLL_RECV_START_FROM_MAIN, eSetBits), ESP_FAIL,
                      main_end, TAG, "Notify task '%s' failed", CANOPEN_POLL_TASK_NAME);
    /* Wait for notification that poll task is polling */
    ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotifyWait(0xFFFFFFFF, 0xFFFFFFFF, &notified_value,
                                                pdMS_TO_TICKS(SDO_CLIENT_TASK_WAIT_NOTIFY_TIMEOUT_MS)) &&
                          notified_value & EV_BIT_MAIN_RECV_POLLING_FROM_POLL,
                      ESP_FAIL, main_end, TAG, "Task '%s' started poll failed", CANOPEN_POLL_TASK_NAME);

    /* Setup SDO client */
    CO_SDOclient_t* cli = &s_co->SDOclient[0];
    ESP_GOTO_ON_ERROR(_sdo_client_setup(cli, config->nodeid), main_end, TAG, "_sdo_client_setup failed");

    /* Initialize encrypt for read/write encrypted node, like GPS node */
    ESP_GOTO_ON_FALSE(encrypt_api_init((const uint8_t*)s_key_for_encrypt) == 0, ESP_FAIL, main_end, TAG,
                      "encrypt_api_init failed");

    /* Register a Rx callback for gps, bind specified can id to customed CANtx index */
    ESP_GOTO_ON_FALSE(CO_ERROR_NO == CO_CANrxBufferInit(s_co->CANmodule, 3, SDO_PROTO_S2C_BASE_ID + config->nodeid - 1,
                                                        0x7FF, false, NULL, _encrypted_rx_cb),
                      ESP_ERR_NO_MEM, main_end, TAG, "CO_CANrxBufferInit failed");

    sdo_client_respose(config, SDO_CLIENT_RES_STATUS_OK, 0);

    /* Store parameter */
    nvs_opt_set(NVS_TYPE_U32, "sdo_baud", &config->bitrate_kbps, sizeof(uint32_t));
    nvs_opt_set(NVS_TYPE_U8, "sdo_nodeid", &config->nodeid, sizeof(uint8_t));

    sdo_client_req_t req = {0};
    while (true) {
        memset(&req, 0, sizeof(req));
        if (pdTRUE == xQueueReceive(s_req_queue, (void*)&req, 0)) {
            _handle_req(s_co, &req);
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
    can_wrap_unregister_listener(co_twai_rx_done_callback);

    /* Notify the poll task to stop */
    if (s_poll_task_handle) {
        ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotify(s_poll_task_handle, EV_BIT_POLL_RECV_STOP_FROM_MAIN, eSetBits),
                          ESP_FAIL, main_end, TAG, "Notify task '%s' failed", CANOPEN_POLL_TASK_NAME);

        /* Wait for notification that poll task has been stoped */
        if (pdTRUE != xTaskNotifyWait(0xFFFFFFFF, 0xFFFFFFFF, &notified_value,
                                      pdMS_TO_TICKS(SDO_CLIENT_TASK_WAIT_NOTIFY_TIMEOUT_MS)) ||
            !(notified_value & EV_BIT_MAIN_RECV_STOPED_FROM_POLL)) {
            ret = ESP_FAIL;
            ESP_LOGE(TAG, "%s(%d): Task '%s' stoped failed", __FUNCTION__, __LINE__, CANOPEN_POLL_TASK_NAME);
        }

        s_poll_task_handle = NULL;
    }

    if (s_co) {
        CO_delete(s_co);
        s_co = NULL;
    }

    if (s_req_queue) {
        vQueueDelete(s_req_queue);
        s_req_queue = NULL;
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
    ESP_GOTO_ON_FALSE(!s_poll_task_handle, ESP_ERR_NOT_FINISHED, start_end, TAG, "Task '%s' is already running",
                      CANOPEN_POLL_TASK_NAME);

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

    ESP_GOTO_ON_FALSE(s_main_task_handle && s_poll_task_handle, ESP_ERR_NOT_FINISHED, sdo_client_request_end, TAG,
                      "Task not running");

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
