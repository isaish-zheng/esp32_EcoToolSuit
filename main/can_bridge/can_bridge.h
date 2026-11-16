/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        can_bridge.h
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

#ifndef __CAN_BRIDGE_H
#define __CAN_BRIDGE_H

#include <string.h>
#include <stdlib.h>

#include "esp_check.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

#include "nvs_opt.h"
#include "utils.h"
#include "can_wrap.h"
#include "remote_log.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Stack size of main task */
#define CAN_BRG_TASK_STACK_SIZE (512 * 6)
/* Priority of main task */
#define CAN_BRG_TASK_PRIORITY (tskIDLE_PRIORITY + 8)
/* Core ID of main task */
#define CAN_BRG_TASK_CORE_ID APP_CPU_NUM
/* Name of main task */
#define CAN_BRG_TASK_NAME "can_brg_task"

/* Transmit frame queue depth */
#define CAN_BRG_TX_FRAME_QUEUE_DEPTH (64)
/* Interval time for receiving CAN frames from the queue */
#define CAN_BRG_RECV_QUEUE_INTERVAL_MS (1)
/* Maximum byte size for CAN frame packets */
#define CAN_BRG_BATCH_BUFFER_SIZE (1024)
/* The number of bytes in each CAN frame */
#define CAN_BRG_BATCH_FRAME_SIZE (13)
/* Maximum CAN frames per packet */
#define CAN_BRG_BATCH_FRAMES_MAX (78)
/* Maximum consecutive send failures.
   The task will automatically stop if triggered. */
#define CAN_BRG_BATCH_SEND_MAX (5)
/* Maximum interval time for Transmiting packets in milliseconds */
#define CAN_BRG_SEND_INTERVAL_MS (10)

/* CAN bridge frame structure type */
typedef struct __attribute__((packed)) {
    union {
        uint8_t head;
        struct {
            /* Message data length code */
            uint8_t dlc : 4;
            /* reserved bits */
            uint8_t rsv : 2;
            /* Message is a Remote Frame */
            uint8_t rtr : 1;
            /* Extended Frame Format (29bit ID) */
            uint8_t ff : 1;
        };
    };
    /* message arbitration identification */
    uint32_t id;
    /* message data field */
    uint8_t data[TWAI_FRAME_MAX_LEN];
} can_brg_frame_t;
_Static_assert(sizeof(can_brg_frame_t) == CAN_BRG_BATCH_FRAME_SIZE, "Type 'can_brg_frame_t' must be 13 bytes");

/* CAN bridge configuration structure type */
typedef struct __CAN_BRG_CONFIG_T {
    /* TWAI bitrate(kbps) */
    uint32_t bitrate_kbps;
} can_brg_config_t;

/**
 * @brief CAN bridge async send data callback function type
 * @param[in] data: Pointer to data
 * @param[in] len: Length of data, in bytes
 * @param[in] is_copy: Whether to copy the data to SPIRAM or not
 * @retval 0: success, -1: error
 * @note If is_copy is true, the data will be copied to SPIRAM,
 *       and the caller is responsible for freeing the memory of parameter 'data'.
 *       If is_copy is false, the data will be used directly,
 *       and the caller need not free the memory of parameter 'data',
 *       due to the data will be freed after sending whether succeed or not,
 *       so 'data' must be allocated.
 */
typedef int (*can_brg_send_data_async_cb_t)(const uint8_t* data, uint32_t len, bool is_copy);

/* Register async send data function */
void can_brg_register_fn(can_brg_send_data_async_cb_t fn);

/* Start main task(CAN bridge task)*/
esp_err_t can_brg_start(const can_brg_config_t* config);
/* Stop CAN bridge task */
void can_brg_stop(void);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
