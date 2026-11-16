/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        can_bridge.c
* @author      zyd
* @version     v1.0.0
* @date        2026-10-17
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#include "can_bridge.h"
#include "sdo_base.h"

/* Event bits */

/* Bit 4: main task receives notification of stop main task from other */
#define EV_BIT_MAIN_RECV_STOP_FROM_OTHER (1 << 3)

/* Logging tag */
static const char* TAG = "can_bridge";

/* CAN bridge async send data callback function, should register it by can_brg_register_fn */
static can_brg_send_data_async_cb_t s_send_data_async_cb = NULL;

/* Main task handle */
static TaskHandle_t s_main_task_handle = NULL;

/* CAN bridge transmit frame queue */
static QueueHandle_t s_tx_queue = NULL;

/**
 * @brief Fill CAN bridge frame
 * @param[in] frame: CAN frame
 * @param[out] out: CAN bridge frame
 * @retval
 * @note
 */
static void _fill_frame(const can_wrap_frame_t* frame, can_brg_frame_t* out) {
    uint8_t dlc = frame->header.dlc <= TWAI_FRAME_MAX_LEN ? frame->header.dlc : TWAI_FRAME_MAX_LEN;
    out->ff = frame->header.ide;
    out->rtr = frame->header.rtr;
    out->rsv = 0;
    out->dlc = dlc;

    uint32_t id = frame->header.id;
    out->id =
        ((id & 0x000000FF) << 24) | ((id & 0x0000FF00) << 8) | ((id & 0x00FF0000) >> 8) | ((id & 0xFF000000) >> 24);

    if (!frame->header.rtr) {
        memcpy(out->data, frame->buffer, dlc);
    }
}

/**
 * @brief CAN frame received callback
 * @param[in] frame: Pointer to CAN frame received
 * @param[in] user_ctx: User context
 * @retval A value of bool type
 * @note
 */
static esp_err_t _rx_frame(const can_wrap_frame_t* frame, void* user_ctx) {
    can_brg_frame_t item = {0};
    _fill_frame(frame, &item);
    xQueueSend(s_tx_queue, &item, 0);
    return ESP_OK;
}

/**
 * @brief Main task(CAN bridge transmit task)
 * @param[in] pvParameters: Parameters for the task, it's the sdo_client_config_t pointer
 * @retval
 * @note
 */
static void _main_task(void* pvParameters) {
    esp_err_t ret = ESP_OK;
    uint32_t notified_value = 0;
    uint8_t* batch_buf = NULL;

    ESP_LOGW(TAG, "Task '%s' started on core %d", __FUNCTION__, xPortGetCoreID());

    /* Get configuration */
    const can_brg_config_t* config = (can_brg_config_t*)pvParameters;
    ESP_GOTO_ON_FALSE(config, ESP_ERR_INVALID_ARG, main_end, TAG, "Invalid parameters");

    ESP_LOGI(TAG, "CAN bridge bitrate: %ld kbps", config->bitrate_kbps);

    remote_log(REMOTE_LOG_TYPE_MSG, "CAN bridge 参数：波特率 %ldkbps", config->bitrate_kbps);

    /* Allocate batch buffer */
    batch_buf = heap_caps_calloc(CAN_BRG_BATCH_BUFFER_SIZE, sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_GOTO_ON_FALSE(batch_buf, ESP_ERR_NO_MEM, main_end, TAG, "batch_buf malloc failed");

    /* Create tx frame queue */
    s_tx_queue = xQueueCreate(CAN_BRG_TX_FRAME_QUEUE_DEPTH, sizeof(can_wrap_frame_t));
    ESP_GOTO_ON_FALSE(s_tx_queue, ESP_ERR_NO_MEM, main_end, TAG, "Tx frame queue create failed");

    /* Configure CAN wrapper */
    ESP_LOGW(TAG, "Current bitrate is %lu bps, need %lu bps", can_wrap_get_bitrate(), config->bitrate_kbps * 1000);
    if (can_wrap_get_bitrate() != config->bitrate_kbps * 1000) {
        ESP_GOTO_ON_ERROR(can_wrap_reconfig_bitrate(config->bitrate_kbps * 1000), main_end, TAG,
                          "can_reconfig_bitrate failed");
        ESP_LOGW(TAG, "Reconfig bitrate to %lu bps succeed", config->bitrate_kbps * 1000);
    }

    int32_t allowed_ids[] = {
        CAN_WRAP_LISTENER_ID_ALL,
    };
    ret = can_wrap_register_listener(_rx_frame, allowed_ids, sizeof(allowed_ids) / sizeof(allowed_ids[0]), NULL);
    ret = ESP_ERR_NOT_ALLOWED == ret ? ESP_OK : ret;
    ESP_GOTO_ON_FALSE(ESP_OK == ret, ret, main_end, TAG, "can_wrap_register_listener failed");

    /* Send a message to test CAN bus */
    can_wrap_test(false);

    sdo_client_req_t req = {
        .id = 0,
        .cmd = SDO_CLIENT_REQ_CMD_START_CAN_BRG,
    };
    sdo_client_respose(&req, SDO_CLIENT_RES_STATUS_OK, 0);

    /* Store parameter */
    nvs_opt_set(NVS_TYPE_U32, "can_brg_baud", &config->bitrate_kbps, sizeof(uint32_t));

    can_brg_frame_t item = {0};
    uint32_t batch_size = 0;
    uint32_t batch_frames = 0;
    uint32_t batch_send_cnt = 0;
    TickType_t last = xTaskGetTickCount();
    TickType_t now = xTaskGetTickCount();
    while (true) {
        if (xQueueReceive(s_tx_queue, &item, pdMS_TO_TICKS(CAN_BRG_RECV_QUEUE_INTERVAL_MS)) == pdTRUE) {
            if (batch_size > 0 && (batch_frames >= CAN_BRG_BATCH_FRAMES_MAX ||
                                   batch_size + sizeof(can_brg_frame_t) > CAN_BRG_BATCH_BUFFER_SIZE)) {
                if (s_send_data_async_cb && s_send_data_async_cb(batch_buf, batch_size, true) != 0) {
                    ESP_LOGE(TAG, "%s(%d): ws_send_data_async failed, batch_size=%lu, batch_frames=%lu", __FUNCTION__,
                             __LINE__, batch_size, batch_frames);
                    batch_send_cnt++;
                    if (batch_send_cnt >= CAN_BRG_BATCH_SEND_MAX) {
                        ESP_LOGE(TAG, "%s(%d): ws_send_data_async failed too much, stop CAN Bridge task automatically",
                                 __FUNCTION__, __LINE__, batch_size, batch_frames);
                        ret = ESP_FAIL;
                        sdo_client_respose(&req, SDO_CLIENT_RES_STATUS_CANBRGAUTOSTOP, 0);
                        goto main_end;
                    }
                } else {
                    batch_send_cnt = 0;
                }
                batch_size = 0;
                batch_frames = 0;
                last = xTaskGetTickCount();
            }

            memcpy(batch_buf + batch_size, &item, sizeof(can_brg_frame_t));
            batch_size += sizeof(can_brg_frame_t);
            batch_frames += 1;
        }

        now = xTaskGetTickCount();
        if (batch_size > 0 && (now - last) >= pdMS_TO_TICKS(CAN_BRG_SEND_INTERVAL_MS)) {
            if (s_send_data_async_cb && s_send_data_async_cb(batch_buf, batch_size, true) != 0) {
                ESP_LOGE(TAG, "%s(%d): ws_send_data_async failed, batch_size=%lu, batch_frames=%lu", __FUNCTION__,
                         __LINE__, batch_size, batch_frames);
                batch_send_cnt++;
                if (batch_send_cnt >= CAN_BRG_BATCH_SEND_MAX) {
                    ESP_LOGE(TAG, "%s(%d): ws_send_data_async failed too much, stop CAN Bridge task automatically",
                             __FUNCTION__, __LINE__, batch_size, batch_frames);
                    ret = ESP_FAIL;
                    sdo_client_respose(&req, SDO_CLIENT_RES_STATUS_CANBRGAUTOSTOP, 0);
                    goto main_end;
                }
            } else {
                batch_send_cnt = 0;
            }
            batch_size = 0;
            batch_frames = 0;
            last = now;
        }

        /* Wait for notification of stop from other */
        if (pdTRUE == xTaskNotifyWait(0xFFFFFFFF, 0xFFFFFFFF, &notified_value, 0) &&
            notified_value & EV_BIT_MAIN_RECV_STOP_FROM_OTHER) {
            ESP_LOGW(TAG, "%s(%d): Receive stop from other", __FUNCTION__, __LINE__);
            break;
        }
    }

main_end:
    can_wrap_unregister_listener(_rx_frame);

    if (s_tx_queue) {
        vQueueDelete(s_tx_queue);
        s_tx_queue = NULL;
    }

    if (batch_buf) {
        heap_caps_free(batch_buf);
        batch_buf = NULL;
    }

    if (ESP_OK != ret) {
        remote_log(REMOTE_LOG_TYPE_ERR, "CAN bridge 操作失败, 已停止任务");
    }

    UBaseType_t remaining = uxTaskGetStackHighWaterMark(NULL);
    ESP_LOGW(TAG, "Task '%s' exited from core %d, stack remaining: %u bytes", __FUNCTION__, xPortGetCoreID(),
             remaining * sizeof(StackType_t));

    s_main_task_handle = NULL;
    vTaskDelete(NULL);
}

/**
 * @brief Start main task(CAN bridge task)
 * @param[in] config: A pointer to struct 'can_brg_config_t'
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t can_brg_start(const can_brg_config_t* config) {
    esp_err_t ret = ESP_OK;

    ESP_GOTO_ON_FALSE(s_send_data_async_cb, ESP_ERR_INVALID_STATE, start_end, TAG,
                      "Async send data function is not registered");
    ESP_GOTO_ON_FALSE(config, ESP_ERR_INVALID_ARG, start_end, TAG, "Invalid parameters");
    ESP_GOTO_ON_FALSE(!s_main_task_handle, ESP_ERR_NOT_FINISHED, start_end, TAG, "Task '%s' is already running",
                      CAN_BRG_TASK_NAME);

    /* Start main task */
    BaseType_t task_created =
        xTaskCreatePinnedToCore(_main_task, CAN_BRG_TASK_NAME, CAN_BRG_TASK_STACK_SIZE, (can_brg_config_t*)config,
                                CAN_BRG_TASK_PRIORITY, &s_main_task_handle, CAN_BRG_TASK_CORE_ID);
    ESP_GOTO_ON_FALSE(pdTRUE == task_created, ESP_FAIL, start_end, TAG, "Start task '%s' failed", CAN_BRG_TASK_NAME);

start_end:
    sdo_client_req_t req = {
        .id = 0,
        .cmd = SDO_CLIENT_REQ_CMD_START_CAN_BRG,
    };
    if (ESP_OK == ret) {
        ;
    } else if (ESP_ERR_NOT_FINISHED == ret) {
        sdo_client_respose(&req, SDO_CLIENT_RES_STATUS_CANBRGHASRUN, 0);
    } else {
        sdo_client_respose(&req, SDO_CLIENT_RES_STATUS_FAIL, 0);
    }

    return ret;
}

/**
 * @brief Stop CAN bridge task
 * @param
 * @retval
 * @note
 */
void can_brg_stop(void) {
    ESP_LOGW(TAG, "Stop CAN bridge task ...");

    esp_err_t ret = ESP_OK;
    sdo_client_req_t req = {
        .id = 0,
        .cmd = SDO_CLIENT_REQ_CMD_STOP_CAN_BRG,
    };

    ESP_GOTO_ON_FALSE(s_main_task_handle, ESP_ERR_NOT_FINISHED, can_brg_stop_end, TAG, "Task not running");

    /* Notify the main task to stop */
    ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotify(s_main_task_handle, EV_BIT_MAIN_RECV_STOP_FROM_OTHER, eSetBits), ESP_FAIL,
                      can_brg_stop_end, TAG, "Notify task '%s' failed", CAN_BRG_TASK_NAME);

    sdo_client_respose(&req, SDO_CLIENT_RES_STATUS_OK, 0);

can_brg_stop_end:
    if (ESP_ERR_NOT_FINISHED == ret) {
        sdo_client_respose(&req, SDO_CLIENT_RES_STATUS_CANBRGCLOSED, 0);
    } else if (ESP_OK != ret) {
        sdo_client_respose(&req, SDO_CLIENT_RES_STATUS_FAIL, 0);
    }
}

/**
 * @brief Register async send data function
 * @param[in] fn: Fuction of remote log, NULL means unregister
 * @retval
 * @note After register a valid function, it will be called in can_brg
 */
void can_brg_register_fn(can_brg_send_data_async_cb_t fn) { s_send_data_async_cb = fn; }

/*  */

/****************EOF****************/
