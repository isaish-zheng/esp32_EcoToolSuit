/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        can_wrap.c
* @author      zyd
* @version     v1.0.0
* @date        2026-10-12
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#include "can_wrap.h"

/* Logging tag */
static DRAM_ATTR const char* TAG = "can_wrap";

/* CAN wrapper handle */
static can_wrap_handle_t s_wrap = NULL;

/**
 * @brief TWAI error callback
 * @param[inout] handle: TWAI node handle
 * @param[in] edata: TWAI error event data
 * @param[in] user_ctx: User context
 * @retval A value of bool type
 * @note Because the ISR is in internal RAM, its context should also be in internal RAM, otherwise it might cause a cache error.
 */
static bool __attribute__((unused)) IRAM_ATTR _on_error_cb(twai_node_handle_t handle,
                                                           const twai_error_event_data_t* edata, void* user_ctx) {
    ESP_EARLY_LOGW(TAG, "CAN bus error: 0x%x", edata->err_flags.val);
    return false;
}

/**
 * @brief TWAI state change callback
 * @param[inout] handle: TWAI node handle
 * @param[in] edata: TWAI state change event data
 * @param[in] user_ctx: User context
 * @retval A value of bool type
 * @note Because the ISR is in internal RAM, its context should also be in internal RAM, otherwise it might cause a cache error.
 */
static bool __attribute__((unused)) IRAM_ATTR _on_state_change_cb(twai_node_handle_t handle,
                                                                  const twai_state_change_event_data_t* edata,
                                                                  void* user_ctx) {
    ESP_EARLY_LOGW(TAG, "CAN bus state changed: %d -> %d", edata->old_sta, edata->new_sta);
    return false;
}

/**
 * @brief TWAI received callback
 * @param[inout] handle: TWAI node handle
 * @param[in] edata: TWAI received event data
 * @param[in] user_ctx: User context
 * @retval A value of bool type
 * @note Because the ISR is in internal RAM, its context should also be in internal RAM, otherwise it might cause a cache error.
 */
static bool IRAM_ATTR _on_rx_done_cb(twai_node_handle_t handle, const twai_rx_done_event_data_t* edata,
                                     void* user_ctx) {
    esp_err_t ret = ESP_OK;
    BaseType_t woken = pdFALSE;
    can_wrap_frame_t rx_frame = {0};
    twai_frame_t frame = {0};
    frame.buffer = rx_frame.buffer;
    frame.buffer_len = sizeof(rx_frame.buffer);

    ret = twai_node_receive_from_isr(handle, &frame);
    if (ESP_OK != ret) {
        ESP_LOGE(TAG, "%s(%d): twai_node_receive_from_isr failed: %s", __FUNCTION__, __LINE__, esp_err_to_name(ret));
        return woken;
    }
    rx_frame.header.id = frame.header.id;
    rx_frame.header.dlc = frame.header.dlc;
    rx_frame.header.ide = frame.header.ide;
    rx_frame.header.rtr = frame.header.rtr;
    rx_frame.header.fdf = frame.header.fdf;
    rx_frame.header.brs = frame.header.brs;
    rx_frame.header.esi = frame.header.esi;

    ESP_EARLY_LOGD(TAG, "Rx %3lx [%d] %x %x %x %x %x %x %x %x", rx_frame.header.id, rx_frame.header.dlc,
                   rx_frame.buffer[0], rx_frame.buffer[1], rx_frame.buffer[2], rx_frame.buffer[3], rx_frame.buffer[4],
                   rx_frame.buffer[5], rx_frame.buffer[6], rx_frame.buffer[7]);

    if (xQueueSendFromISR(s_wrap->rx_queue, &rx_frame, &woken) != pdTRUE) {
        ESP_EARLY_LOGE(TAG, "%s(%d): xQueueSendFromISR failed", __FUNCTION__, __LINE__);
    }

    return (woken == pdTRUE);
}

/**
 * @brief TWAI transmit task
 * @param[in] arg: Task parameter
 * @retval 
 * @note
 */
static void _tx_task(void* arg) {
    esp_err_t ret = ESP_OK;
    can_wrap_frame_t tx_frame = {0};
    twai_frame_t frame = {0};
    twai_node_status_t status = {0};
    while (1) {
        if (xQueueReceive(s_wrap->tx_queue, &tx_frame, portMAX_DELAY) == pdTRUE) {
            ret = twai_node_get_info(s_wrap->twai_node, &status, NULL);
            if (ESP_OK == ret && status.state == TWAI_ERROR_BUS_OFF) {
                ESP_LOGE(TAG, "CAN bus off, recover ...");
                for (;;) {
                    ret = twai_node_recover(s_wrap->twai_node);
                    if (ESP_OK != ret) {
                        ESP_LOGE(TAG, "%s(%d): twai_node_recover failed, will retry: %s", __FUNCTION__, __LINE__,
                                 esp_err_to_name(ret));
                        vTaskDelay(pdMS_TO_TICKS(1000));
                        continue;
                    }
                    break;
                }

                for (;;) {
                    ESP_LOGW(TAG, "Waiting for CAN bus recovery ...");
                    vTaskDelay(pdMS_TO_TICKS(1000));
                    ret = twai_node_get_info(s_wrap->twai_node, &status, NULL);
                    if (ESP_OK == ret && status.state == TWAI_ERROR_ACTIVE) {
                        ESP_LOGI(TAG, "CAN bus recovered!");
                        break;
                    }
                }
            } else if (ESP_OK == ret && status.state != TWAI_ERROR_BUS_OFF && 0 == status.tx_queue_remaining) {
                ret = twai_node_transmit_wait_all_done(s_wrap->twai_node, pdMS_TO_TICKS(10));
                if (ESP_OK != ret) {
                    ESP_LOGE(TAG, "%s(%d): twai_node_transmit_wait_all_done failed: %s", __FUNCTION__, __LINE__,
                             esp_err_to_name(ret));
                }
            }

            frame.header.id = tx_frame.header.id;
            frame.header.ide = tx_frame.header.ide;
            frame.header.rtr = tx_frame.header.rtr;
            frame.header.fdf = tx_frame.header.fdf;
            frame.header.brs = tx_frame.header.brs;
            frame.header.esi = tx_frame.header.esi;
            frame.buffer = tx_frame.buffer;
            frame.buffer_len = tx_frame.header.dlc;

            ret = twai_node_transmit(s_wrap->twai_node, &frame, pdMS_TO_TICKS(0));
            if (ESP_OK != ret) {
                ESP_LOGE(TAG, "%s(%d): twai_node_transmit failed: %s", __FUNCTION__, __LINE__, esp_err_to_name(ret));
            }
        }
    }
}

/**
 * @brief TWAI receive task
 * @param[in] arg: Task parameter
 * @retval 
 * @note
 */
static void _rx_task(void* arg) {
    can_wrap_frame_t rx_frame = {0};
    uint32_t i = 0, j = 0;
    while (1) {
        if (xQueueReceive(s_wrap->rx_queue, &rx_frame, portMAX_DELAY) == pdTRUE &&
            xSemaphoreTake(s_wrap->mutex, portMAX_DELAY) == pdTRUE) {
            for (i = 0; i < CAN_WRAP_LISTENER_MAX; i++) {
                if (s_wrap->listeners[i].callback) {
                    for (j = 0; j < CAN_WRAP_LISTENER_IDS_MAX; j++) {
                        if (s_wrap->listeners[i].allowed_ids[j] == CAN_WRAP_LISTENER_ID_NONE) {
                            break;
                        }
                        if (s_wrap->listeners[i].allowed_ids[j] == CAN_WRAP_LISTENER_ID_ALL) {
                            s_wrap->listeners[i].callback(&rx_frame, s_wrap->listeners[i].user_ctx);
                            break;
                        }
                        if (s_wrap->listeners[i].allowed_ids[j] == (int32_t)rx_frame.header.id) {
                            s_wrap->listeners[i].callback(&rx_frame, s_wrap->listeners[i].user_ctx);
                            break;
                        }
                    }
                }
            }
            xSemaphoreGive(s_wrap->mutex);
        } else {
            ESP_LOGE(TAG, "%s(%d): xQueueReceive failed: %s", __FUNCTION__, __LINE__);
        }
    }
}

/**
 * @brief Create CAN bus wrapper
 * @param[in] bitrate: Bitrate(bps)
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t can_wrap_create(uint32_t bitrate) {
    ESP_RETURN_ON_FALSE(!s_wrap, ESP_ERR_NOT_ALLOWED, TAG, "CAN wrapper already created");
    ESP_RETURN_ON_FALSE(bitrate, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    /* Allocate memory for CAN wrapper handle */
    s_wrap = calloc(1, sizeof(can_wrap_link_t));
    for (uint32_t i = 0; i < CAN_WRAP_LISTENER_MAX; i++) {
        for (uint32_t j = 0; j < CAN_WRAP_LISTENER_IDS_MAX; j++) {
            s_wrap->listeners[i].allowed_ids[j] = CAN_WRAP_LISTENER_ID_NONE;
        }
    }
    ESP_RETURN_ON_FALSE(s_wrap, ESP_ERR_NO_MEM, TAG, "Failed to allocate memory for CAN wrapper handle");

    esp_err_t ret = ESP_OK;

    /* Create mutex for thread safety */
    s_wrap->mutex = xSemaphoreCreateMutex();
    ESP_GOTO_ON_FALSE(s_wrap->mutex, ESP_FAIL, err, TAG, "Failed to create mutex");

    /* Create rx/tx queue */
    s_wrap->rx_queue = xQueueCreate(CAN_WRAP_RX_QUEUE_DEPTH, sizeof(can_wrap_frame_t));
    s_wrap->tx_queue = xQueueCreate(CAN_WRAP_TX_QUEUE_DEPTH, sizeof(can_wrap_frame_t));
    ESP_GOTO_ON_FALSE(s_wrap->rx_queue && s_wrap->tx_queue, ESP_ERR_NO_MEM, err, TAG, "Failed to create rx/tx queue");

    twai_onchip_node_config_t cfg = {
        .io_cfg =
            {
                .tx = CAN_WRAP_NODE_TX_IO,
                .rx = CAN_WRAP_NODE_RX_IO,
                .quanta_clk_out = -1,
                .bus_off_indicator = -1,
            },
        .bit_timing =
            {
                .bitrate = bitrate,
            },
        .fail_retry_cnt = CAN_WRAP_NODE_FAIL_RETRY_CNT,
        .tx_queue_depth = CAN_WRAP_TX_QUEUE_DEPTH,
        // .flags =
        //     {
        //         .enable_self_test = true,
        //     },
    };
    ESP_GOTO_ON_ERROR(twai_new_node_onchip(&cfg, &s_wrap->twai_node), err, TAG, "twai_new_node_onchip failed");

    twai_event_callbacks_t cbs = {
        .on_rx_done = _on_rx_done_cb,
        // .on_error = _on_error_cb,
        .on_state_change = _on_state_change_cb,
    };
    ESP_GOTO_ON_ERROR(twai_node_register_event_callbacks(s_wrap->twai_node, &cbs, NULL), err, TAG,
                      "twai_node_register_event_callbacks failed");

    /* Start rx task */
    BaseType_t task_created =
        xTaskCreatePinnedToCore(_rx_task, CAN_WRAP_RX_TASK_NAME, CAN_WRAP_RX_TASK_STACK_SIZE, NULL,
                                CAN_WRAP_RX_TASK_PRIORITY, &s_wrap->rx_task_handle, CAN_WRAP_RX_TASK_CORE_ID);
    ESP_GOTO_ON_FALSE(pdTRUE == task_created, ESP_FAIL, err, TAG, "Start task '%s' failed", CAN_WRAP_RX_TASK_NAME);

    /* Start tx task */
    task_created =
        xTaskCreatePinnedToCore(_tx_task, CAN_WRAP_TX_TASK_NAME, CAN_WRAP_TX_TASK_STACK_SIZE, NULL,
                                CAN_WRAP_TX_TASK_PRIORITY, &s_wrap->tx_task_handle, CAN_WRAP_TX_TASK_CORE_ID);
    ESP_GOTO_ON_FALSE(pdTRUE == task_created, ESP_FAIL, err, TAG, "Start task '%s' failed", CAN_WRAP_TX_TASK_NAME);

    ESP_GOTO_ON_ERROR(twai_node_enable(s_wrap->twai_node), err, TAG, "twai_node_enable failed");

    s_wrap->bitrate = bitrate;

    return ret;

err:
    if (s_wrap->twai_node) {
        twai_node_disable(s_wrap->twai_node);
        twai_node_delete(s_wrap->twai_node);
    }

    if (s_wrap->rx_task_handle) {
        vTaskDelete(s_wrap->rx_task_handle);
        s_wrap->rx_task_handle = NULL;
    }
    if (s_wrap->tx_task_handle) {
        vTaskDelete(s_wrap->tx_task_handle);
        s_wrap->tx_task_handle = NULL;
    }

    if (s_wrap->tx_queue) {
        vQueueDelete(s_wrap->tx_queue);
        s_wrap->tx_queue = NULL;
    }
    if (s_wrap->rx_queue) {
        vQueueDelete(s_wrap->rx_queue);
        s_wrap->rx_queue = NULL;
    }

    if (s_wrap->mutex) {
        vSemaphoreDelete(s_wrap->mutex);
    }
    free(s_wrap);

    return ret;
}

/**
 * @brief Delete CAN bus wrapper
 * @param
 * @retval
 * @note This function will delete the TWAI node and stop the rx/tx task,
 *       but not clear listener registered through can_wrap_register_listener
 */
void can_wrap_delete(void) {
    if (!s_wrap) {
        return;
    }
    if (s_wrap->twai_node) {
        twai_node_disable(s_wrap->twai_node);
        twai_node_delete(s_wrap->twai_node);
    }

    if (s_wrap->rx_task_handle) {
        vTaskDelete(s_wrap->rx_task_handle);
        s_wrap->rx_task_handle = NULL;
    }
    if (s_wrap->tx_task_handle) {
        vTaskDelete(s_wrap->tx_task_handle);
        s_wrap->tx_task_handle = NULL;
    }

    if (s_wrap->tx_queue) {
        vQueueDelete(s_wrap->tx_queue);
        s_wrap->tx_queue = NULL;
    }
    if (s_wrap->rx_queue) {
        vQueueDelete(s_wrap->rx_queue);
        s_wrap->rx_queue = NULL;
    }

    if (s_wrap->mutex) {
        vSemaphoreDelete(s_wrap->mutex);
    }
    free(s_wrap);
    s_wrap = NULL;
}

/**
 * @brief Send a message to test CAN bus
 * @param[in] blocking: Blocking mode, false: Non-blocking, true: Blocking until message is sent
 * @retval
 * @note
 */
void can_wrap_test(bool blocking) {
#if (CAN_WRAP_TEST_BUS)
    ESP_RETURN_ON_FALSE(s_wrap, , TAG, "CAN wrapper not created");
    /* Send a message to test TWAI node */
    uint8_t test_tx_buff[CAN_WRAP_TEST_BUS_MSG_SIZE] = CAN_WRAP_TEST_BUS_MSG_DATA;
    twai_frame_t test_tx_msg = {
        .header.id = CAN_WRAP_TEST_BUS_ID,
        .header.ide = CAN_WRAP_TEST_BUS_ID_EXTEND,
        .buffer = test_tx_buff,
        .buffer_len = sizeof(test_tx_buff),
    };
    twai_node_transmit(s_wrap->twai_node, &test_tx_msg, 0);
    if (blocking) {
        twai_node_transmit_wait_all_done(s_wrap->twai_node, -1);
    }
#endif
}

/**
 * @brief Reconfigure CAN bus bitrate
 * @param[in] bitrate: Bitrate(bps)
 * @retval A value of esp_err_t type
 * @note This function will reconfig biutrate by re-creating the CAN wrapper, and will clear all registered listeners.
 */
esp_err_t can_wrap_reconfig_bitrate(uint32_t bitrate) {
    // ESP_RETURN_ON_FALSE(s_wrap, ESP_ERR_INVALID_STATE, TAG, "CAN wrapper not created");
    can_wrap_delete();
    return can_wrap_create(bitrate);
}

/**
 * @brief Get CAN wrapper handle
 * @param
 * @retval CAN wrapper handle
 * @note
 */
can_wrap_handle_t can_wrap_get_self(void) {
    ESP_RETURN_ON_FALSE(s_wrap, NULL, TAG, "CAN wrapper not created");
    return s_wrap;
}

/**
 * @brief Get TWAI node handle
 * @param
 * @retval TWAI node handle
 * @note
 */
twai_node_handle_t can_wrap_get_twai_node(void) {
    ESP_RETURN_ON_FALSE(s_wrap, NULL, TAG, "CAN wrapper not created");
    return s_wrap->twai_node;
}

/**
 * @brief Get CAN bus bitrate(bps)
 * @param
 * @retval Bitrate(bps)
 * @note
 */
uint32_t can_wrap_get_bitrate(void) {
    ESP_RETURN_ON_FALSE(s_wrap, 0, TAG, "CAN wrapper not created");
    return s_wrap->bitrate;
}

/**
 * @brief Queues a CAN message for transmission, then transmitted by the transmit task
 * @param[in] frame: CAN frame to be transmitted
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t can_wrap_transmit(can_wrap_frame_t* frame) {
    ESP_RETURN_ON_FALSE(s_wrap, ESP_ERR_INVALID_STATE, TAG, "CAN wrapper not created");
    if (xQueueSend(s_wrap->tx_queue, frame, pdMS_TO_TICKS(0)) != pdTRUE) {
        ESP_LOGE(TAG, "%s(%d): xQueueSend failed: %s", __FUNCTION__, __LINE__);
        return ESP_FAIL;
    }

    return ESP_OK;
}

/**
 * @brief Register a listener for CAN messages received
 * @param[in] callback: Callback function to be called when a CAN message is received
 * @param[in] allowed_ids: Array of allowed CAN message IDs
 * @param[in] size: Size of the allowed_ids array
 * @param[in] user_ctx: User context to be passed to the callback function
 * @retval
 * - ESP_OK: Listener registered successfully
 * 
 * - ESP_ERR_NOT_ALLOWED: Listener already registered
 * 
 * - ESP_ERR_INVALID_STATE: CAN wrapper not created
 * 
 * - ESP_ERR_INVALID_ARG: Invalid parameters
 * 
 * - ESP_ERR_NO_MEM: Too many listeners
 * @note
 */
esp_err_t can_wrap_register_listener(can_wrap_listener_cb_t callback, const int32_t* allowed_ids, uint32_t size,
                                     void* user_ctx) {
    ESP_RETURN_ON_FALSE(s_wrap, ESP_ERR_INVALID_STATE, TAG, "CAN wrapper not created");
    ESP_RETURN_ON_FALSE(callback && allowed_ids && size > 0 && size <= CAN_WRAP_LISTENER_IDS_MAX, ESP_ERR_INVALID_ARG,
                        TAG, "Invalid parameters");

    uint32_t i = 0;
    for (; i < CAN_WRAP_LISTENER_MAX; i++) {
        ESP_RETURN_ON_FALSE(s_wrap->listeners[i].callback != callback, ESP_ERR_NOT_ALLOWED, TAG,
                            "Listener already registered, index: %lu", i);
    }

    if (xSemaphoreTake(s_wrap->mutex, portMAX_DELAY) == pdTRUE) {
        for (i = 0; i < CAN_WRAP_LISTENER_MAX; i++) {
            if (s_wrap->listeners[i].callback == NULL) {
                s_wrap->listeners[i].callback = callback;
                s_wrap->listeners[i].user_ctx = user_ctx;
                memcpy(s_wrap->listeners[i].allowed_ids, allowed_ids, size * sizeof(int32_t));
                break;
            }
        }
        xSemaphoreGive(s_wrap->mutex);
    }

    if (CAN_WRAP_LISTENER_MAX > i) {
        char buf[128];
        size_t offset = 0;

        for (int j = 0; j < CAN_WRAP_LISTENER_IDS_MAX; j++) {
            if (offset >= sizeof(buf) - 1) break;

            int n = snprintf(buf + offset, sizeof(buf) - offset, "%s%ld", (j == 0) ? "" : ", ",
                             s_wrap->listeners[i].allowed_ids[j]);
            if (n < 0 || (size_t)n >= sizeof(buf) - offset) {
                offset = sizeof(buf) - 1;
                break;
            }
            offset += n;
        }

        buf[offset] = '\0';
        ESP_LOGI(TAG, "Listener registered: callback=%p, user_ctx=%p, index=%lu, allowed_ids: [%s]", callback, user_ctx,
                 i, buf);
        return ESP_OK;
    }

    ESP_RETURN_ON_FALSE(false, ESP_ERR_NO_MEM, TAG, "Too many listeners");
}

/**
 * @brief Unregister a listener for CAN messages received
 * @param[in] callback: Callback function to be unregistered
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t can_wrap_unregister_listener(can_wrap_listener_cb_t callback) {
    ESP_RETURN_ON_FALSE(s_wrap, ESP_ERR_INVALID_STATE, TAG, "CAN wrapper not created");
    ESP_RETURN_ON_FALSE(callback, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    uint32_t i = 0;
    if (xSemaphoreTake(s_wrap->mutex, portMAX_DELAY) == pdTRUE) {
        for (; i < CAN_WRAP_LISTENER_MAX; i++) {
            if (s_wrap->listeners[i].callback == callback) {
                s_wrap->listeners[i].callback = NULL;
                s_wrap->listeners[i].user_ctx = NULL;
                for (uint32_t j = 0; j < CAN_WRAP_LISTENER_IDS_MAX; j++) {
                    s_wrap->listeners[i].allowed_ids[j] = CAN_WRAP_LISTENER_ID_NONE;
                }
                break;
            }
        }
        xSemaphoreGive(s_wrap->mutex);
    }

    if (CAN_WRAP_LISTENER_MAX > i) {
        ESP_LOGI(TAG, "Listener unregistered: callback=%p, index=%lu", callback, i);
        return ESP_OK;
    }

    ESP_RETURN_ON_FALSE(false, ESP_ERR_NOT_FOUND, TAG, "Listener not found %p", callback);
}

/**
 * @brief Clear all registered listeners for CAN messages received
 * @param
 * @retval
 * @note
 */
void can_wrap_clear_all_listener(void) {
    ESP_RETURN_ON_FALSE(s_wrap, , TAG, "CAN wrapper not created");
    if (xSemaphoreTake(s_wrap->mutex, portMAX_DELAY) == pdTRUE) {
        memset(s_wrap->listeners, 0, sizeof(s_wrap->listeners));
        for (uint32_t i = 0; i < CAN_WRAP_LISTENER_MAX; i++) {
            for (uint32_t j = 0; j < CAN_WRAP_LISTENER_IDS_MAX; j++) {
                s_wrap->listeners[i].allowed_ids[j] = CAN_WRAP_LISTENER_ID_NONE;
            }
        }
        xSemaphoreGive(s_wrap->mutex);
    }
    ESP_LOGI(TAG, "All listeners unregistered");
}

/****************EOF****************/
