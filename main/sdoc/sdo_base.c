/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        eco_base.c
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

#include "sdo_base.h"

/**
 * @brief Try to parse the JSON string for SDO request
 * @param[in] str: JSON string
 * @param[in] len: Length of the JSON string
 * @param[out] req: Pointer to sdo_client_req_t structure to store parsed values
 * @retval 0 on success, -1 on failure
 * @note
 * ```
 * The expected JSON format is:
 * {
 *   "type": "start_sdo/rw_sdo",
 *   "params": {
 *     "id": <id>,
 *     "cmd": <cmd>,
 *     "baud": <baud>,
 *     "nodeid": <nodeid>,
 *     "index": <index>,
 *     "subindex": <subindex>,
 *     "data": <data>
 *   }
 * }
 *
 * The function will parse the JSON string and populate the sdo_client_req_t structure
 * with the corresponding values. If any required field is missing or invalid, the function
 * will return -1 to indicate failure.
 * ```
 */
int try_parse_json_sdo_req(const char* str, size_t len, sdo_client_req_t* req) {
    int status = 0;
    const cJSON* j_type = NULL;
    const cJSON* j_params = NULL;
    const cJSON* j_id = NULL;
    const cJSON* j_cmd = NULL;
    const cJSON* j_baud = NULL;
    const cJSON* j_nodeid = NULL;
    const cJSON* j_index = NULL;
    const cJSON* j_subindex = NULL;
    cJSON* r_json = cJSON_ParseWithLength(str, len);

    if (r_json == NULL) {
        // const char* error_ptr = cJSON_GetErrorPtr();
        // if (error_ptr != NULL) {
        //     ESP_LOGW(TAG, "%s failed: %s\n", __FUNCTION__, error_ptr);
        // }
        status = -1;
        goto parse_json_rw_sdo_end;
    }

    j_type = cJSON_GetObjectItemCaseSensitive(r_json, "type");
    if (cJSON_IsString(j_type) && (j_type->valuestring != NULL)) {
        if (strcmp(j_type->valuestring, "sdo") != 0) {
            status = -1;
            goto parse_json_rw_sdo_end;
        }
    } else {
        status = -1;
        goto parse_json_rw_sdo_end;
    }

    j_params = cJSON_GetObjectItemCaseSensitive(r_json, "params");
    if (!cJSON_IsObject(j_params)) {
        status = -1;
        goto parse_json_rw_sdo_end;
    }

    j_id = cJSON_GetObjectItemCaseSensitive(j_params, "id");
    if (!cJSON_IsNumber(j_id)) {
        status = -1;
        goto parse_json_rw_sdo_end;
    }

    j_cmd = cJSON_GetObjectItemCaseSensitive(j_params, "cmd");
    if (!cJSON_IsNumber(j_cmd)) {
        status = -1;
        goto parse_json_rw_sdo_end;
    }

    j_baud = cJSON_GetObjectItemCaseSensitive(j_params, "baud");
    if (!cJSON_IsNumber(j_baud)) {
        status = -1;
        goto parse_json_rw_sdo_end;
    }

    j_nodeid = cJSON_GetObjectItemCaseSensitive(j_params, "nodeid");
    if (!cJSON_IsNumber(j_nodeid)) {
        status = -1;
        goto parse_json_rw_sdo_end;
    }

    j_index = cJSON_GetObjectItemCaseSensitive(j_params, "index");
    if (!cJSON_IsNumber(j_index)) {
        status = -1;
        goto parse_json_rw_sdo_end;
    }

    j_subindex = cJSON_GetObjectItemCaseSensitive(j_params, "subindex");
    if (!cJSON_IsNumber(j_subindex)) {
        status = -1;
        goto parse_json_rw_sdo_end;
    }

    req->id = (uint32_t)j_id->valueint;
    req->cmd = (sdo_client_req_cmd_t)j_cmd->valueint;
    req->bitrate_kbps = (uint32_t)j_baud->valueint;
    req->nodeid = (uint8_t)j_nodeid->valueint;
    req->index = (uint16_t)j_index->valueint;
    req->subindex = (uint8_t)j_subindex->valueint;

    /* If not write cmd, skip parse data */
    if (req->cmd != SDO_CLIENT_REQ_CMD_WRITE) {
        goto parse_json_rw_sdo_end;
    }

    const cJSON* j_data = NULL;
    const cJSON *j_data_item = NULL;
    int data_size = 0;
    int i = 0;

    j_data = cJSON_GetObjectItemCaseSensitive(j_params, "data");
    if (!cJSON_IsArray(j_data)) {
        status = -1;
        goto parse_json_rw_sdo_end;
    }

    data_size = cJSON_GetArraySize(j_data);
    if (SDO_PROTO_PAYLOAD_SIZE != data_size) {
        status = -1;
        goto parse_json_rw_sdo_end;
    }

    cJSON_ArrayForEach(j_data_item, j_data) {
        if (!cJSON_IsNumber(j_data_item)) {
            status = -1;
            goto parse_json_rw_sdo_end;
        }
        req->data[i++] = (uint8_t)j_data_item->valueint;
    }

parse_json_rw_sdo_end:
    cJSON_Delete(r_json);
    return status;
}

/**
 * @brief Response for SDO client request
 * @param[in] req: Pointer to sdo_client_req_t
 * @param[in] status: SDO_CLIENT_STATUS_OK or SDO_CLIENT_STATUS_ERR
 * @param[in] data: Value of the object, only valid when status is SDO_CLIENT_STATUS_OK
 * @retval
 * @note
 * ```
 * The sent JSON format is:
 * {
 *   "type": <type>, like "start_ado/rw_sdo"
 *   "id": <id>, like "0x00000001"
 *   "cmd": <cmd>, like "0x01"
 *   "status": <status>, like "0x00"
 *   "data": <data>, like "0x00000001"
 * }
 *
 * The function will parse the JSON string and populate the sdo_client_config_t structure
 * with the corresponding values. If any required field is missing or invalid, the function
 * will return -1 to indicate failure.
 * ```
 */
void sdo_client_respose(const sdo_client_req_t* req, sdo_client_res_status_t status, uint32_t data) {
    if (!req) {
        return;
    }

    remote_log(REMOTE_LOG_TYPE_JSON,
               "{\"type\":\"sdo\",\"id\":\"0x%08lX\",\"cmd\":\"0x%02X\", "
               "\"status\":\"0x%02X\",\"data\":\"0x%08lX\"}",
               req->id, req->cmd, status, data);
}

/****************EOF****************/
