/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        ccp_type.h
* @author      zyd
* @version     v1.0.0
* @date        2026-09-29
* @brief       Data type definitions and macro definitions
*              used in the CAN Calibration Protocol(CCP)
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#ifndef __CCP_TYPE_H
#define __CCP_TYPE_H

#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "can_wrap.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The current operation session on a ECU and its status */

/* Calibration Status */
#define CCP_STS_CALIBRATING (0x1)
/* Data acquisition Status */
#define CCP_STS_ACQUIRING (0x2)
/* Request resuming */
#define CCP_STS_RESUME_REQUEST (0x4)
/* Request storing */
#define CCP_STS_STORE_REQUEST (0x40)
/* Running status */
#define CCP_STS_RUNNING (0x80)

/* The mode of a data transmission session */

/* Stops the data transmission */
#define CCP_SSM_STOP (0)
/* Starts the data transmission */
#define CCP_SSM_START (1)
/* Prepare for start data transmission */
#define CCP_SSM_PREPARE_START (2)

/* The available ECU resources and their status.

   This value is used to inform about the resources available within an ECU
   as well as to inform about the protection status of each resource.
   Note that the values of the different resources and their protection status
   are able to be bitwise combined. According with the capabilities of an ECU
   it is possible to get more than one resource within a value of this kind.
 */

/* Resource: There are no resources available.
   Protection: All available resources are unlocked. */
#define CCP_RSM_NONE (0x0)
/* Resource: Calibration resource is available.
   Protection: Calibration resource needs to be unlocked. */
#define CCP_RSM_CALIBRATION (0x1)
/* Resource: Data Adquisition resource is available.
   Protection: Data Adquisition resource needs to be unlocked. */
#define CCP_RSM_DATA_ADQUISITION (0x2)
/* Resource: Flashing resource is available.
   Protection: Flashing resource needs to be unlocked. */
#define CCP_RSM_MEMORY_PROGRAMMING (0x40)

/* Data Transmission Object: CRM Type */
#define CCP_DTO_TYPE_CRM (0xFF)
/* Data Transmission Object: EVENT Type */
#define CCP_DTO_TYPE_EVENT (0xFE)

/* CCP command code Enum Type */
typedef enum __CCP_CMD_T {
    CCP_CMD_CONNECT = 0x01,
    CCP_CMD_GET_CCP_VERSION = 0x1B,
    CCP_CMD_EXCHANGE_ID = 0x17,
    CCP_CMD_SET_MEMORY_TRANS_ADDR = 0x02,
    CCP_CMD_DOWNLOAD = 0x03,
    CCP_CMD_UPLOAD = 0x04,
    CCP_CMD_GET_DAQ_LIST_SIZE = 0x14,
    CCP_CMD_SET_DAQ_LIST_PTR = 0x15,
    CCP_CMD_WRITE_DAQ_LIST_ENTRY = 0x16,
    CCP_CMD_START_STOP_DATA_TRANS = 0x06,
    CCP_CMD_DISCONNECT = 0x07,

    CCP_CMD_GET_SEED = 0x12,
    CCP_CMD_UNLOCK = 0x13,
    CCP_CMD_DOWNLOAD_6 = 0x23,
    CCP_CMD_SHORT_UPLOAD = 0x0F,
    CCP_CMD_SELECT_CAL_DATA_PAGE = 0x11,
    CCP_CMD_GET_ACTIVE_CAL_PAGE = 0x09,
    CCP_CMD_SET_SESSION_STATUS = 0x0C,
    CCP_CMD_GET_SESSION_STATUS = 0x0D,
    CCP_CMD_BUILD_CHECKSUM = 0x0E,
    CCP_CMD_CLEAR_MEMORY = 0x10,
    CCP_CMD_PROGRAM = 0x18,
    CCP_CMD_PROGRAM_6 = 0x22,
    CCP_CMD_MOVE = 0x19,
    CCP_CMD_TEST = 0x05,
    CCP_CMD_DIAGNOSTIC_SERVICE = 0x20,
    CCP_CMD_ACTION_SERVICE = 0x21,
    CCP_CMD_START_STOP_SYNC_DATA_TRANS = 0x08,

    /* User-defined, Set program start address */
    CCP_CMD_UD_SET_PROGRAM_START_ADDR = 0x1D,
} ccp_cmd_t;

/* CCP result/error code Enum Type */
typedef enum __CCP_ERR_T {
    /* Acknowledge / no error */
    CCP_ERROR_ACKNOWLEDGE_OK = 0x00,  // CCP Result Level 1
    /* DAQ processor overload */
    CCP_ERROR_DAQ_OVERLOAD = 0x01,
    /* Command processor busy */
    CCP_ERROR_CMD_PROCESSOR_BUSY = 0x10,
    /* DAQ processor busy */
    CCP_ERROR_DAQ_PROCESSOR_BUSY = 0x11,
    /* Internal timeout */
    CCP_ERROR_INTERNAL_TIMEOUT = 0x12,
    /* Key request */
    CCP_ERROR_KEY_REQUEST = 0x18,
    /* Session status request */
    CCP_ERROR_SESSION_STS_REQUEST = 0x19,
    /* Cold start request */
    CCP_ERROR_COLD_START_REQUEST = 0x20,  // CCP Result Level 2
    /* Calibration data initialization request */
    CCP_ERROR_CAL_DATA_INIT_REQUEST = 0x21,
    /* DAQ list initialization request */
    CCP_ERROR_DAQ_LIST_INIT_REQUEST = 0x22,
    /* Code update request */
    CCP_ERROR_CODE_UPDATE_REQUEST = 0x23,
    /* Unknown command */
    CCP_ERROR_UNKNOWN_COMMAND = 0x30,  // CCP Result Level 3 (Errors)
    /* Command syntaxt */
    CCP_ERROR_COMMAND_SYNTAX = 0x31,
    /* Parameter(s) out of range */
    CCP_ERROR_PARAM_OUT_OF_RANGE = 0x32,
    /* Access denied */
    CCP_ERROR_ACCESS_DENIED = 0x33,
    /* Overload */
    CCP_ERROR_OVERLOAD = 0x34,
    /* Access locked */
    CCP_ERROR_ACCESS_LOCKED = 0x35,
    /* Resource/function not available */
    CCP_ERROR_NOT_AVAILABLE = 0x36,

    /* User-defined, wait for response timeout */
    CCP_ERROR_UDWFRT = 0xf0,
    /* User-defined, response not expected */
    CCP_ERROR_UDRNE = 0xf1,
    /* User-defined, argument error */
    CCP_ERROR_UDAE = 0xf2,

    /* User-defined, send request error */
    CCP_ERROR_UDSRE = 0xfa,

    /* User-defined, general error */
    CCP_ERROR_UDGE = 0xff
} ccp_err_t;

/* The category associated with a CCP result/error code Enum Type */
typedef enum __CCP_ERR_CAT_T {
    /* Default/empty value of this enumeration type */
    CCP_ERROR_CATEGORY_NOT_DEFINED = 0,
    /* Category 0. Code represents a warning */
    CCP_ERROR_CATEGORY_WARNING = 1,
    /* Category 1. Code represents a spurious error like comm error, busy, etc */
    CCP_ERROR_CATEGORY_SPURIOUS = 2,
    /* Category 2. Code represents a resolvable error like temporary power loss, etc */
    CCP_ERROR_CATEGORY_RESOLVABLE = 3,
    /* Category 3. Code represents an unresolvable error like an overload */
    CCP_ERROR_CATEGORY_UNRESOLVABLE = 4,
} ccp_err_cat_t;

/*  Represents a data structure used for better handling with the return value of the API functions */
typedef struct __CCP_RESULT_T {
    /* CCP result/error code */
    ccp_err_t error_code;
    /* The category associated with a CCP result/error code */
    ccp_err_cat_t error_category;
} ccp_result_t;

/* Defines the data structure used to get information from an ECU within the function ccp_exchange_id */
typedef struct __CCP_EXCHANGE_DATA_T {
    /* Length of the Slave Device ID */
    uint8_t id_length;
    /* Data type qualifier of the Slave Device ID */
    uint8_t data_type;
    /* Resource Availability Mask */
    uint8_t availability_mask;
    /* Resource Protection Mask */
    uint8_t protection_mask;
} ccp_exchange_data_t;

/* Defines the data structure used to configure data adquisition on an ECU, through ccp_start_stop_data_transmission */
typedef struct __CCP_START_STOP_DATA_T {
    /* Mode */
    uint8_t mode;
    /* DAQ list number to process */
    uint8_t list_number;
    /* ODTs to be transmitted (from 0 to last_odt_number) */
    uint8_t last_odt_number;
    /* Generic signal source for timing determination */
    uint8_t event_channel;
    /* Transmission rate prescaler */
    uint16_t transmission_rate_prescaler;
} ccp_start_stop_data_t;

/* Command Receive Object structure type */
typedef struct __CCP_CRO_T {
    /* Command */
    uint8_t cmd;
    /* Counter */
    uint8_t ctr;
    /* Data */
    uint8_t* data;
} ccp_cro_t;

/* Create a empty CRO of type ccp_cro_t */
#define CCP_EMPTY_CRO() \
    (ccp_cro_t) { .cmd = 0, .ctr = 0, .data = NULL }

/* Data Transmission Object structure type */
typedef struct __CCP_DTO_T {
    /* Data packet ID, 0xFF: CRM-DTO, 0xFE: EVENT-DTO, other: DAQ-DTO */
    uint8_t pid;
    /* Error/result code/ */
    uint8_t err;
    /* Counter */
    uint8_t ctr;
    /* Data */
    uint8_t* data;
} ccp_dto_t;

/* Create a empty DTO of type ccp_dto_t */
#define CCP_EMPTY_DTO() \
    (ccp_dto_t) { .pid = 0, .err = 0, .ctr = 0, .data = NULL }

/* CCP configuration structure type */
typedef struct __CCP_CONFIG_T {
    /* Timeout */
    uint32_t timeout_ms;

    /* TWAI bitrate(bps) */
    uint32_t bitrate;
    /* TWAI ID used for CRO packages */
    uint32_t cro_id;
    /* TWAI ID used for DTO packages */
    uint32_t dto_id;
    /* Station (ECU) address in Intel format */
    uint16_t sta_addr;

    /* Max received frame queue length */
    uint32_t rx_queue_len;
} ccp_config_t;

/* CCP link structure type */
typedef struct __CCP_LINK_T {
    /* CAN wrapper handle */
    can_wrap_handle_t can_wrap;
    /* TWAI received frame queue */
    QueueHandle_t rx_queue;

    /* Timeout, in milliseconds */
    uint32_t timeout_ms;
    /* Max received frame queue length */
    uint32_t rx_queue_len;

    /* TWAI bitrate(bps) */
    uint32_t bitrate;
    /* TWAI ID for transmitting frames  */
    uint32_t tx_id;
    /* TWAI ID for receiving frames */
    uint32_t rx_id;
    /* Station (ECU) address */
    uint16_t sta_addr;

    /* Counter for cro */
    uint8_t ctr;

    /* Transmit buffer */
    uint8_t tx_buffer[TWAI_FRAME_MAX_LEN];
    /* Receive buffer */
    uint8_t rx_buffer[TWAI_FRAME_MAX_LEN];

    /* Amount of data to be flashed*/
    uint32_t flash_data_amount;
    /* Amount of data has Flashed */
    uint32_t flashed_data_amount;
} ccp_link_t;
typedef ccp_link_t* ccp_handle_t;

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
