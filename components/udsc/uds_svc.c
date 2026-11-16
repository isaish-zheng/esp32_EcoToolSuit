/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        uds_svc.c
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
#include "uds_svc.h"

/* Logging tag */
static const char* TAG = "uds_svc";

/**
 * @brief UDS Service - diagnostic session control
 * @param[inout] handle: UDS handle
 * @param[in] session_type: Session type
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @note
 * @retval A value of esp_err_t type
 */
esp_err_t uds_svc_diagnostic_session_control(uds_handle_t handle, uint8_t session_type, uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(handle && req, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    uint8_t sub_func = session_type;
    bool spr = false;
    uint8_t* data = NULL;
    uint32_t size = 0;

    return uds_send_request(handle, UDS_SI_DiagnosticSessionControl, &sub_func, spr, data, size, req);
}

/**
 * @brief UDS Service - ecu reset
 * @param[inout] handle: UDS handle
 * @param[in] reset_type: Reset type
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @note
 * @retval A value of esp_err_t type
 */
esp_err_t uds_svc_ecu_reset(uds_handle_t handle, uint8_t reset_type, uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(handle && req, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    uint8_t sub_func = reset_type;
    bool spr = false;
    uint8_t* data = NULL;
    uint32_t size = 0;

    return uds_send_request(handle, UDS_SI_ECUReset, &sub_func, spr, data, size, req);
}

/**
 * @brief UDS Service - security access
 * @param[inout] handle: UDS handle
 * @param[in] security_access_type: Security access type and level
 * @param[in] security_access_data: Identifying information sent to the target ECU, generally not used
 * @param[in] security_access_data_size: Size of data
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @note
 * @retval A value of esp_err_t type
 */
esp_err_t uds_svc_security_access(uds_handle_t handle, uint8_t security_access_type,
                                  const uint8_t* security_access_data, uint16_t security_access_data_size,
                                  uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(handle && req, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");
    if (security_access_data_size > 0) {
        ESP_RETURN_ON_FALSE(security_access_data, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");
    }

    uint8_t sub_func = security_access_type;
    bool spr = false;
    const uint8_t* data = security_access_data;
    uint32_t size = security_access_data_size;

    return uds_send_request(handle, UDS_SI_SecurityAccess, &sub_func, spr, data, size, req);
}

/**
 * @brief UDS Service - communication control
 * @param[inout] handle: UDS handle
 * @param[in] control_type: Control_type
 * @param[in] communication_type: Type of communication message to control
 * @param[in] node_identification_number: Addressing node ID (high and low bytes),
 *                                        used to identify vehicle subnetwork nodes,
 *                                        and can only be used when control_type is 0x04 or 0x05
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @note
 * @retval A value of esp_err_t type
 */
esp_err_t uds_svc_communication_control(uds_handle_t handle, uint8_t control_type, uint8_t communication_type,
                                        uint16_t node_identification_number, uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(handle && req, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    uint8_t sub_func = control_type;
    bool spr = false;
    uint32_t size = 3;
    uint8_t data[3] = {communication_type, 0, 0};
    if (UDS_SVC_PARAM_CC_ERXDTXWEAI == communication_type || UDS_SVC_PARAM_CC_ERXTXWEAI == communication_type) {
        if (node_identification_number != 0) {
            data[1] = (uint8_t)(node_identification_number >> 8);
            data[2] = (uint8_t)(node_identification_number & 0xff);
        }
    } else {
        size = 1;
    }
    return uds_send_request(handle, UDS_SI_CommunicationControl, &sub_func, spr, data, size, req);
}

/**
 * @brief UDS Service - tester present
 * @param[inout] handle: UDS handle
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @note Standby handshake, do not switch session state
 * @retval A value of esp_err_t type
 */
esp_err_t uds_svc_tester_present(uds_handle_t handle, uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(handle && req, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    uint8_t sub_func = 0x00;
    bool spr = false;
    uint8_t* data = NULL;
    uint32_t size = 0;
    return uds_send_request(handle, UDS_SI_TesterPresent, &sub_func, spr, data, size, req);
}

/**
 * @brief UDS Service - secured data transmission
 * @param[inout] handle: UDS handle
 * @param[in] security_data_request_record: Pointer to transmitting data
 * @param[in] security_data_request_record_size: Size of data
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @note Not support sub-function
 * @retval A value of esp_err_t type
 */
esp_err_t uds_svc_secured_data_transmission(uds_handle_t handle, const uint8_t* security_data_request_record,
                                            uint16_t security_data_request_record_size, uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(handle && req && security_data_request_record_size > 0 && security_data_request_record,
                        ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    bool spr = false;
    const uint8_t* data = security_data_request_record;
    uint32_t size = security_data_request_record_size;
    return uds_send_request(handle, UDS_SI_SecuredDataTransmission, NULL, spr, data, size, req);
}

/**
 * @brief UDS Service - control dtc setting
 * @param[inout] handle: UDS handle
 * @param[in] dtc_setting_type: Set the type, like enable/disable
 * @param[in] dtc_setting_control_option_record: Pointer to optional data, usually not used
 * @param[in] dtc_setting_control_option_record_size: Size of data
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @note 
 * @retval A value of esp_err_t type
 */
esp_err_t uds_svc_control_dtc_setting(uds_handle_t handle, uint8_t dtc_setting_type,
                                      const uint8_t* dtc_setting_control_option_record,
                                      uint16_t dtc_setting_control_option_record_size, uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(handle && req, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");
    if (dtc_setting_control_option_record_size > 0) {
        ESP_RETURN_ON_FALSE(dtc_setting_control_option_record, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");
    }

    uint8_t sub_func = dtc_setting_type;
    bool spr = false;
    const uint8_t* data = dtc_setting_control_option_record;
    uint32_t size = dtc_setting_control_option_record_size;

    return uds_send_request(handle, UDS_SI_ControlDTCSetting, &sub_func, spr, data, size, req);
}

/**
 * @brief UDS Service - read data by identifier
 * @param[inout] handle: UDS handle
 * @param[in] data_identifier: Pointer to DID data, can be multiple
 * @param[in] data_identifier_length: Number of DID
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @note Not support sub-function
 * @retval A value of esp_err_t type
 */
esp_err_t uds_svc_read_data_by_identifier(uds_handle_t handle, const uint16_t* data_identifier,
                                          uint16_t data_identifier_length, uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(handle && req && data_identifier_length > 0 && data_identifier, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid parameters");

    bool spr = false;
    uint32_t size = data_identifier_length * 2;
    uint8_t* data = heap_caps_calloc(size, sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_RETURN_ON_FALSE(data, ESP_ERR_NO_MEM, TAG, "Failed to allocate buffer memory");

    for (uint16_t i = 0; i < data_identifier_length; i++) {
        data[2 * i] = (uint8_t)(data_identifier[i] >> 8);
        data[2 * i + 1] = (uint8_t)(data_identifier[i] & 0xff);
    }
    esp_err_t ret = uds_send_request(handle, UDS_SI_ReadDataByIdentifier, NULL, spr, data, size, req);

    free(data);
    data = NULL;
    return ret;
}

/**
 * @brief UDS Service - routine control
 * @param[inout] handle: UDS handle
 * @param[in] routine_control_type: Control type
 * @param[in] routine_identifier: Routine ID
 * @param[in] routine_control_option_record: Pointer to data required for the routine (optional)
 * @param[in] routine_control_option_record_size: Size of data
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @note
 * @retval A value of esp_err_t type
 */
esp_err_t uds_svc_routine_control(uds_handle_t handle, uint8_t routine_control_type, uint16_t routine_identifier,
                                  const uint8_t* routine_control_option_record,
                                  uint16_t routine_control_option_record_size, uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(handle && req, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");
    if (routine_control_option_record_size > 0) {
        ESP_RETURN_ON_FALSE(routine_control_option_record, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");
    }

    uint8_t sub_func = routine_control_type;
    bool spr = false;
    uint32_t size = 2 + routine_control_option_record_size;
    uint8_t* data = heap_caps_calloc(size, sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_RETURN_ON_FALSE(data, ESP_ERR_NO_MEM, TAG, "Failed to allocate buffer memory");

    data[0] = (uint8_t)(routine_identifier >> 8);
    data[1] = (uint8_t)(routine_identifier & 0xff);
    if (routine_control_option_record_size > 0 && routine_control_option_record != NULL) {
        memcpy(data + 2, routine_control_option_record, routine_control_option_record_size);
    }

    esp_err_t ret = uds_send_request(handle, UDS_SI_RoutineControl, &sub_func, spr, data, size, req);

    free(data);
    data = NULL;
    return ret;
}

/**
 * @brief UDS Service - request download
 * @param[inout] handle: UDS handle
 * @param[in] compression_method: Data compression method
 * @param[in] encrypting_method: Data encryption method
 * @param[in] memory_address_buffer: Pointer to the data address to download to
 * @param[in] memory_address_size: Size of memory_address_buffer
 * @param[in] memory_size_buffer: Poniter to the data size to download to
 * @param[in] memory_size_size: Size of memory_size_buffer
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @note Not support sub-function
 * @retval A value of esp_err_t type
 */
esp_err_t uds_svc_request_download(uds_handle_t handle, uint8_t compression_method, uint8_t encrypting_method,
                                   const uint8_t* memory_address_buffer, uint8_t memory_address_size,
                                   const uint8_t* memory_size_buffer, uint8_t memory_size_size, uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(
        handle && req && memory_address_size > 0 && memory_address_buffer && memory_size_size > 0 && memory_size_buffer,
        ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    uint8_t data_format = (compression_method << 4 & 0xf0) | (encrypting_method & 0x0f);
    uint8_t addr_and_len_size = (memory_address_size << 4 & 0xf0) | (memory_size_size & 0x0f);

    bool spr = false;
    uint32_t size = 2 + memory_address_size + memory_size_size;
    uint8_t* data = heap_caps_calloc(size, sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_RETURN_ON_FALSE(data, ESP_ERR_NO_MEM, TAG, "Failed to allocate buffer memory");

    data[0] = data_format;
    data[1] = addr_and_len_size;
    memcpy(data + 2, memory_address_buffer, memory_address_size);
    memcpy(data + 2 + memory_address_size, memory_size_buffer, memory_size_size);

    esp_err_t ret = uds_send_request(handle, UDS_SI_RequestDownload, NULL, spr, data, size, req);

    free(data);
    data = NULL;
    return ret;
}

/**
 * @brief UDS Service - transfer data
 * @param[inout] handle: UDS handle
 * @param[in] block_sequence_counter: The initial value is 0x01, starting from the first 0x36 data transfer service request
 *                                    after a 0x34 request download or a 0x35 request upload service. 
 *                                    Each subsequent 0x36 data transfer service request increases by 1,
 *                                    and when it reaches 0xff it turns into 0x00,
 *                                    then continues to increment with the next request.
 * @param[in] transfer_request_parameter_record: Pointer to transfer data
 * @param[in] transfer_request_parameter_record_size: Size of data
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @note Not support sub-function
 * @retval A value of esp_err_t type
 */
esp_err_t uds_svc_transfer_data(uds_handle_t handle, uint8_t block_sequence_counter,
                                const uint8_t* transfer_request_parameter_record,
                                uint16_t transfer_request_parameter_record_size, uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(
        handle && req && transfer_request_parameter_record_size > 0 && transfer_request_parameter_record,
        ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    bool spr = false;
    uint32_t size = 1 + transfer_request_parameter_record_size;
    uint8_t* data = heap_caps_calloc(size, sizeof(uint8_t), MALLOC_CAP_SPIRAM);
    ESP_RETURN_ON_FALSE(data, ESP_ERR_NO_MEM, TAG, "Failed to allocate buffer memory");

    data[0] = block_sequence_counter;
    memcpy(data + 1, transfer_request_parameter_record, transfer_request_parameter_record_size);

    esp_err_t ret = uds_send_request(handle, UDS_SI_TransferData, NULL, spr, data, size, req);

    free(data);
    data = NULL;
    return ret;
}

/**
 * @brief UDS Service - request transfer exit
 * @param[inout] handle: UDS handle
 * @param[in] transfer_request_parameter_record: Pointer to the required parameters,
 *                                               determined by the vehicle manufacturer
 * @param[in] transfer_request_parameter_record_size: Size of parameters
 * @param[out] req: Pointer to request message, if return ESP_OK will fill it
 * @note Not support sub-function
 * @retval A value of esp_err_t type
 */
esp_err_t uds_svc_request_transfer_exit(uds_handle_t handle, const uint8_t* transfer_request_parameter_record,
                                        uint16_t transfer_request_parameter_record_size, uds_msg_t* req) {
    ESP_RETURN_ON_FALSE(handle && req, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");
    if (transfer_request_parameter_record_size > 0) {
        ESP_RETURN_ON_FALSE(transfer_request_parameter_record, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");
    }

    bool spr = false;
    uint32_t size = transfer_request_parameter_record_size;
    const uint8_t* data = transfer_request_parameter_record;

    return uds_send_request(handle, UDS_SI_RequestTransferExit, NULL, spr, data, size, req);
}

/****************EOF****************/
