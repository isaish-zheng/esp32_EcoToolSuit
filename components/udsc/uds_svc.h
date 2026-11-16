/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        uds_svc.h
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

#ifndef __UDS_SVC_H
#define __UDS_SVC_H

#include "uds_base.h"

#ifdef __cplusplus
extern "C" {
#endif

/* UDS Service - diagnostic session control */
esp_err_t uds_svc_diagnostic_session_control(uds_handle_t handle, uint8_t session_type, uds_msg_t* req);

/* UDS Service - ecu reset */
esp_err_t uds_svc_ecu_reset(uds_handle_t handle, uint8_t reset_type, uds_msg_t* req);

/* UDS Service - security access */
esp_err_t uds_svc_security_access(uds_handle_t handle, uint8_t security_access_type,
                                  const uint8_t* security_access_data, uint16_t security_access_data_size,
                                  uds_msg_t* req);

/* UDS Service - communication control */
esp_err_t uds_svc_communication_control(uds_handle_t handle, uint8_t control_type, uint8_t communication_type,
                                        uint16_t node_identification_number, uds_msg_t* req);

/* UDS Service - tester present */
esp_err_t uds_svc_tester_present(uds_handle_t handle, uds_msg_t* req);

/* UDS Service - secured data transmission */
esp_err_t uds_svc_secured_data_transmission(uds_handle_t handle, const uint8_t* security_data_request_record,
                                            uint16_t security_data_request_record_size, uds_msg_t* req);

/* UDS Service - control dtc setting */
esp_err_t uds_svc_control_dtc_setting(uds_handle_t handle, uint8_t dtc_setting_type,
                                      const uint8_t* dtc_setting_control_option_record,
                                      uint16_t dtc_setting_control_option_record_size, uds_msg_t* req);

/* UDS Service - read data by identifier */
esp_err_t uds_svc_read_data_by_identifier(uds_handle_t handle, const uint16_t* data_identifier,
                                          uint16_t data_identifier_length, uds_msg_t* req);

/* UDS Service - routine control */
esp_err_t uds_svc_routine_control(uds_handle_t handle, uint8_t routine_control_type, uint16_t routine_identifier,
                                  const uint8_t* routine_control_option_record,
                                  uint16_t routine_control_option_record_size, uds_msg_t* req);

/* UDS Service - request download */
esp_err_t uds_svc_request_download(uds_handle_t handle, uint8_t compression_method, uint8_t encrypting_method,
                                   const uint8_t* memory_address_buffer, uint8_t memory_address_size,
                                   const uint8_t* memory_size_buffer, uint8_t memory_size_size, uds_msg_t* req);

/* UDS Service - transfer data */
esp_err_t uds_svc_transfer_data(uds_handle_t handle, uint8_t block_sequence_counter,
                                const uint8_t* transfer_request_parameter_record,
                                uint16_t transfer_request_parameter_record_size, uds_msg_t* req);

/* UDS Service - request transfer exit */
esp_err_t uds_svc_request_transfer_exit(uds_handle_t handle, const uint8_t* transfer_request_parameter_record,
                                        uint16_t transfer_request_parameter_record_size, uds_msg_t* req);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
