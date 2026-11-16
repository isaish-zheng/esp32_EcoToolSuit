/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        sdo_base.h
* @author      zyd
* @version     v1.0.0
* @date        2026-09-16
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#ifndef __SDO_BASE_H
#define __SDO_BASE_H

#include <stdint.h>
#include <string.h>

#include "esp_vfs.h"

#include "cJSON.h"

#include "fat_fs.h"
#include "remote_log.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SDO_PROTO_C2S_BASE_ID (0x600)
#define SDO_PROTO_S2C_BASE_ID (0x580)

#define SDO_PROTO_REQ_READ (0x40)
#define SDO_PROTO_RES_READ_1BYTE (0x4F)
#define SDO_PROTO_RES_READ_2BYTE (0x4B)
#define SDO_PROTO_RES_READ_3BYTE (0x47)
#define SDO_PROTO_RES_READ_4BYTE (0x43)

#define SDO_PROTO_REQ_WRITE_1BYTE (0x2F)
#define SDO_PROTO_REQ_WRITE_2BYTE (0x2B)
#define SDO_PROTO_REQ_WRITE_3BYTE (0x27)
#define SDO_PROTO_REQ_WRITE_4BYTE (0x23)
/* Custom Command 'Quick Write', the data being written is determined by the SDO server */
#define SDO_PROTO_REQ_QWRITE (0x20)
#define SDO_PROTO_RES_WRITE_OK (0x60)

#define SDO_PROTO_RES_ERR (0x80)

#define SDO_PROTO_PAYLOAD_SIZE (4)

#define SDO_ENCRYPTED_INDEX (0x6520)

/* SDO client request command enum, these cmd received from WebSocket client */
typedef enum __SDO_CLIENT_REQ_CMD_T : uint8_t {
    /* Read data from SDO server */
    SDO_CLIENT_REQ_CMD_READ = 0x00,
    /* Write data to SDO server */
    SDO_CLIENT_REQ_CMD_WRITE = 0x01,
    /* Quick write data to SDO server, refer to SDO_PROTO_REQ_QUICK_WRITE */
    SDO_CLIENT_REQ_CMD_QWRITE = 0x02,
    /* Start SDO client task */
    SDO_CLIENT_REQ_CMD_START = 0x10,
    /* Stop SDO client task */
    SDO_CLIENT_REQ_CMD_STOP = 0x11,
    /* Start CAN bridge to allow the WebSocket client to receive all can frames */
    SDO_CLIENT_REQ_CMD_START_CAN_BRG = 0x20,
    /* Stop CAN bridge */
    SDO_CLIENT_REQ_CMD_STOP_CAN_BRG = 0x21,
} sdo_client_req_cmd_t;

/* SDO client response status enum, these status sent to WebSocket client */
typedef enum __SDO_CLIENT_RES_STATUS_T : uint8_t {
    /* Execute cmd finished normally */
    SDO_CLIENT_RES_STATUS_OK = 0x00,
    /* Execute cmd failed */
    SDO_CLIENT_RES_STATUS_FAIL = 0x01,
    /* Execute cmd result, it could be a bus error or the SDO server is shut down */
    SDO_CLIENT_RES_STATUS_TIMEOUT = 0x02,
    /* Execute cmd result, it could be sdo client task has been closed */
    SDO_CLIENT_RES_STATUS_SDOCLOSED = 0xA0,
    /* Execute cmd result, it could be sdo client task has been running */
    SDO_CLIENT_RES_STATUS_SDOHASRUN = 0xA1,
    /* Execute cmd result, it could be can bridge task has been closed */
    SDO_CLIENT_RES_STATUS_CANBRGCLOSED = 0xB0,
    /* Execute cmd result, it could be can bridge task has been running */
    SDO_CLIENT_RES_STATUS_CANBRGHASRUN = 0xB1,
    /* Execute cmd result, it could be can bridge task has been stoped automatically because error */
    SDO_CLIENT_RES_STATUS_CANBRGAUTOSTOP = 0xB2,
} sdo_client_res_status_t;

/* SDO Client request struct, this received from WebSocket client */
#pragma pack(push, 1)
typedef struct __SDO_CLIENT_REQ_T {
    /* Request id, used to match request and response, Greater than 0 means read and write */
    uint32_t id;
    /* Command type */
    sdo_client_req_cmd_t cmd;
    /* Baudrate for TWAI, use it when start SDO client task */
    uint32_t bitrate_kbps;
    /* Baudrate for TWAI, use it when start SDO client task */
    uint8_t nodeid;
    /* Index of the data object, use it when read/write */
    uint16_t index;
    /* Sub-index of the data object, use it when read/write */
    uint8_t subindex;
    /* Data buffer, store the data to be written, or use it as a read buffer */
    uint8_t data[SDO_PROTO_PAYLOAD_SIZE];
} sdo_client_req_t;
#pragma pack(pop)

/* Try to parse the JSON string for SDO request */
int try_parse_json_sdo_req(const char* str, size_t len, sdo_client_req_t* req);

/* Response for SDO client request */
void sdo_client_respose(const sdo_client_req_t* req, sdo_client_res_status_t status, uint32_t val);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
