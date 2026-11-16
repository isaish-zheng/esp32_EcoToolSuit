/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        can_wrap.h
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

#ifndef __CAN_WRAP_H
#define __CAN_WRAP_H

#include <stdint.h>
#include <stdbool.h>

#include "esp_check.h"
#include "esp_twai.h"
#include "esp_twai_onchip.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Test CAN configuration, set 1 to send a test message to CAN bus */
#define CAN_WRAP_TEST_BUS (1)
#if (CAN_WRAP_TEST_BUS)
#define CAN_WRAP_TEST_BUS_ID (0x1)
#define CAN_WRAP_TEST_BUS_ID_EXTEND (0)
#define CAN_WRAP_TEST_BUS_MSG_SIZE (8)
#define CAN_WRAP_TEST_BUS_MSG_DATA {0, 0, 0, 0, 0, 0, 0, 0}
#endif

/* Tx io for TWAI NODE */
#define CAN_WRAP_NODE_TX_IO CONFIG_TWAI_NODE_TX_GPIO
/* Rx io for TWAI NODE */
#define CAN_WRAP_NODE_RX_IO CONFIG_TWAI_NODE_RX_GPIO
/* Retry limit if fail */
#define CAN_WRAP_NODE_FAIL_RETRY_CNT CONFIG_TWAI_NODE_FAIL_RETRY_CNT
/* Depth of the transmit queue */
#define CAN_WRAP_TX_QUEUE_DEPTH CONFIG_TWAI_NODE_TX_QUEUE_DEPTH
/* Depth of the receive queue */
#define CAN_WRAP_RX_QUEUE_DEPTH (32)

/* Max number of CAN listener */
#define CAN_WRAP_LISTENER_MAX (4)
/* Max number of CAN listener's allowed id */
#define CAN_WRAP_LISTENER_IDS_MAX (4)
/* This is a placeholder for the CAN listener ID, skip the following when see it */
#define CAN_WRAP_LISTENER_ID_NONE (-2)
/* This is a placeholder for the CAN listener ID, listen to all id if the first position is it*/
#define CAN_WRAP_LISTENER_ID_ALL (-1)

/* Stack size of rx task */
#define CAN_WRAP_RX_TASK_STACK_SIZE (512 * 6)
/* Priority of rx task */
#define CAN_WRAP_RX_TASK_PRIORITY (tskIDLE_PRIORITY + 10)
/* Core ID of rx task */
#define CAN_WRAP_RX_TASK_CORE_ID APP_CPU_NUM
/* Name of rx task */
#define CAN_WRAP_RX_TASK_NAME "can_rx_task"

/* Stack size of tx task */
#define CAN_WRAP_TX_TASK_STACK_SIZE (512 * 6)
/* Priority of tx task */
#define CAN_WRAP_TX_TASK_PRIORITY (tskIDLE_PRIORITY + 10)
/* Core ID of tx task */
#define CAN_WRAP_TX_TASK_CORE_ID APP_CPU_NUM
/* Name of tx task */
#define CAN_WRAP_TX_TASK_NAME "can_tx_task"

/* CAN frame header/format struct type */
typedef struct __CAN_WRAP_FRAME_HEADER_T {
    /* Message arbitration identification */
    uint32_t id;
    /* Message data length */
    uint16_t dlc;
    struct {
        /* Extended Frame Format (29bit ID) */
        uint8_t ide: 1;
        /* Message is a Remote Frame */
        uint8_t rtr: 1;
        /* Message is FD format, allow max 64 byte of data */
        uint8_t fdf: 1;
        /* Transmit message with Bit Rate Shift */
        uint8_t brs: 1;
        /* Transmit side error indicator for received frame */
        uint8_t esi: 1;
    };
} can_wrap_frame_header_t;

/* CAN transaction frame param struct type */
typedef struct __CAN_WRAP_FRAME_T {
    /* message attribute/metadata, exclude data buffer */
    can_wrap_frame_header_t header;
    /* message data buffer field */
    uint8_t buffer[TWAI_FRAME_MAX_LEN];
} can_wrap_frame_t;

/**
 * @brief CAN listener callback function
 * @param[in] frame: Pointer to CAN frame
 * @param[in] user_ctx: User context
 * @note
 * @retval A value of ccp_err_t type
 */
typedef esp_err_t (*can_wrap_listener_cb_t)(const can_wrap_frame_t* frame, void* user_ctx);

/* CAN listener callback and context struct type */
typedef struct __CAN_WRAP_LISTENER_T {
    can_wrap_listener_cb_t callback;
    void* user_ctx;
    int32_t allowed_ids[CAN_WRAP_LISTENER_IDS_MAX];
} can_wrap_listener_t;

/* CAN wrapper link structure type */
typedef struct __CAN_WRAP_LINK_T {
    /* TWAI handle */
    twai_node_handle_t twai_node;
    /* Receive frame queue */
    QueueHandle_t rx_queue;
    /* Transmit frame queue */
    QueueHandle_t tx_queue;
    /* Receive task handle */
    TaskHandle_t rx_task_handle;
    /* Transmit task handle */
    TaskHandle_t tx_task_handle;
    /* Mutex for (Un)register listener */
    SemaphoreHandle_t mutex;
    /* Bitrate(bps) */
    uint32_t bitrate;
    /* Registered CAN message listeners */
    can_wrap_listener_t listeners[CAN_WRAP_LISTENER_MAX];
} can_wrap_link_t;
typedef can_wrap_link_t* can_wrap_handle_t;

/* Create CAN bus wrapper */
esp_err_t can_wrap_create(uint32_t bitrate);
/* Delete CAN bus wrapper */
void can_wrap_delete(void);

/* Send a message to test CAN bus */
void can_wrap_test(bool blocking);
/* Reconfigure CAN bus bitrate */
esp_err_t can_wrap_reconfig_bitrate(uint32_t bitrate);
/* Get CAN wrapper handle */
can_wrap_handle_t can_wrap_get_self(void);
/* Get TWAI node handle */
twai_node_handle_t can_wrap_get_twai_node(void);
/* Get CAN bus bitrate(bps) */
uint32_t can_wrap_get_bitrate(void);
/* Queues a CAN message for transmission, then transmitted by the transmit task */
esp_err_t can_wrap_transmit(can_wrap_frame_t* frame);

/* Register a listener for CAN messages received */
esp_err_t can_wrap_register_listener(can_wrap_listener_cb_t callback, const int32_t* allowed_ids, uint32_t size,
                                     void* user_ctx);
/* Unregister a listener for CAN messages received */
esp_err_t can_wrap_unregister_listener(can_wrap_listener_cb_t callback);
/* Clear all registered listeners for CAN messages received */
void can_wrap_clear_all_listener(void);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
