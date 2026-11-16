/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        eco_uds_flash.c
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

#include "eco_uds_flash.h"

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

/* Logging tag */
static const char* TAG = "eco_uds_flash";

/* UDS handle */
static uds_handle_t s_uds_handle = NULL;

/* Main task handle */
static TaskHandle_t s_main_task_handle = NULL;

/* Poll task handle */
static TaskHandle_t s_poll_task_handle = NULL;

/**
 * @brief Create connection to ECU
 * @param[inout] uds_handle: UDS handle
 * @retval A value of esp_err_t type
 * @note
 */
static esp_err_t _create_connect(uds_handle_t uds_handle) {
    ESP_RETURN_ON_FALSE(uds_handle, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    uds_msg_t uds_msg_req = UDS_EMPTY_MSG();
    uds_msg_t uds_msg_res = UDS_EMPTY_MSG();
    uds_nrc_t nrc = UDS_NRC_PR;
    uint32_t interval = 20;
    uint32_t connected_max = 3;
    uint32_t connected_count = 0;
    uint32_t start_time = utils_get_ms();
    uint32_t timeout_ms = uds_handle->recv_timeout;
    bool has_tip = false;

    /* Temporary change timeout to 0 to non-blocking wait for response */
    uds_handle->recv_timeout = interval;
    while (true) {
        uds_clear_msg(&uds_msg_req);
        uds_clear_msg(&uds_msg_res);

        uds_svc_diagnostic_session_control(uds_handle, UDS_SVC_PARAM_DSC_DS, &uds_msg_req);
        twai_node_transmit_wait_all_done(uds_handle->can_wrap->twai_node, 1000);

        nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
        if (nrc == UDS_NRC_PR &&
            uds_msg_res.tp_data_buffer[0] == UDS_SI_DiagnosticSessionControl + UDS_SI_POSITIVE_RESPONSE &&
            uds_msg_res.tp_data_buffer[1] == UDS_SVC_PARAM_DSC_DS) {
            connected_count++;
        }

        if (connected_count >= connected_max) {
            ret = ESP_OK;
            break;
        }

        if (!has_tip && utils_get_ms() - start_time >= 2000) {
            ESP_LOGW(TAG, "Please try doing power off and on cycle");
            /* Remote log */
            remote_log(REMOTE_LOG_TYPE_WRN, "请重新打开控制器电源");
            has_tip = true;
        }

        if (utils_get_ms() - start_time >= timeout_ms) {
            ret = ESP_ERR_TIMEOUT;
            break;
        }
    }

    /* Clear remain response messages */
    for (int i = 0; i < 10; i++) {
        uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
        vTaskDelay(pdMS_TO_TICKS(2));
    }

    /* Restore timeout to original value */
    uds_handle->recv_timeout = timeout_ms;

    return ret;
}

/**
 * @brief Prepare to flash, such as: create connection, switch session mode, check environment etc.
 * @param[inout] uds_handle: UDS handle
 * @retval A value of esp_err_t type
 */
static esp_err_t _flash_pre(uds_handle_t uds_handle) {
    ESP_RETURN_ON_FALSE(uds_handle, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    uds_msg_t uds_msg_req = UDS_EMPTY_MSG();
    uds_msg_t uds_msg_res = UDS_EMPTY_MSG();
    uds_nrc_t nrc = UDS_NRC_PR;

    /* Connect */
    ESP_LOGI(TAG, "-> Connect...");
    ret = _create_connect(uds_handle);
    if (ret == ESP_ERR_TIMEOUT) {
        ESP_LOGE(TAG, "-> Connect timeout");
        remote_log(REMOTE_LOG_TYPE_ERR, "连接控制器超时");
        return ret;
    } else if (ret != ESP_OK) {
        ESP_LOGE(TAG, "-> Connect failed");
        remote_log(REMOTE_LOG_TYPE_ERR, "连接控制器失败");
        return ret;
    }
    ESP_LOGI(TAG, "-> Connect succeed");
    remote_log(REMOTE_LOG_TYPE_MSG, "已连接控制器");

    ESP_LOGI(TAG, "-> Flash ...");
    remote_log(REMOTE_LOG_TYPE_MSG, "正在刷写...");

    /* Broadcast to extended diagnostic session */
    ESP_LOGI(TAG, "-> Broadcast to extended diagnostic session...");
    /* Set functional addressing */
    ESP_GOTO_ON_ERROR(uds_set_functional_addressing(uds_handle, true), pre_end, TAG,
                      "-> Set functional addressing failed");
    /* Request */
    ESP_GOTO_ON_ERROR(uds_svc_diagnostic_session_control(uds_handle, UDS_SVC_PARAM_DSC_ECUEDS, &uds_msg_req), pre_end,
                      TAG, "-> Request failed");
    /* Response */
    nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
    ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, pre_end, TAG, "-> Response error (nrc:0x%02x)", nrc);
    ESP_LOGI(TAG, "-> Succeed");
    uds_clear_msg(&uds_msg_req);
    uds_clear_msg(&uds_msg_res);

    /* Start routine to check programming conditions */
    ESP_LOGI(TAG, "-> Start Routine(RID=0x0203) to check programming conditions...");
    /* Set physical addressing */
    ESP_GOTO_ON_ERROR(uds_set_functional_addressing(uds_handle, false), pre_end, TAG,
                      "-> Set physical addressing failed");
    /* Request */
    ESP_GOTO_ON_ERROR(uds_svc_routine_control(uds_handle, UDS_SVC_PARAM_RC_STR, 0x0203, NULL, 0, &uds_msg_req), pre_end,
                      TAG, "-> Request failed");
    /* Response */
    nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
    ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, pre_end, TAG, "-> Response error (nrc:0x%02x)", nrc);
    ESP_GOTO_ON_FALSE(0 == uds_msg_res.tp_data_buffer[uds_msg_res.tp_data_size - 1], ESP_FAIL, pre_end, TAG,
                      "-> Not meet the programming conditions");
    ESP_LOGI(TAG, "-> Succeed");
    uds_clear_msg(&uds_msg_req);
    uds_clear_msg(&uds_msg_res);

    /* Broadcast to disable DTC update */
    ESP_LOGI(TAG, "-> Broadcast to disable DTC update...");
    /* Set functional addressing */
    ESP_GOTO_ON_ERROR(uds_set_functional_addressing(uds_handle, true), pre_end, TAG,
                      "-> Set functional addressing failed");
    /* Request */
    ESP_GOTO_ON_ERROR(uds_svc_control_dtc_setting(uds_handle, UDS_SVC_PARAM_CDTCS_OFF, NULL, 0, &uds_msg_req), pre_end,
                      TAG, "-> Request failed");
    /* Response */
    nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
    ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, pre_end, TAG, "-> Response error (nrc:0x%02x)", nrc);
    ESP_LOGI(TAG, "-> Succeed");
    uds_clear_msg(&uds_msg_req);
    uds_clear_msg(&uds_msg_res);

    /* Broadcast to disable application and network management messages */
    ESP_LOGI(TAG, "-> Broadcast to disable application and network management messages...");
    /* Request */
    ESP_GOTO_ON_ERROR(
        uds_svc_communication_control(uds_handle, UDS_SVC_PARAM_CC_DRXTX,
                                      UDS_SVC_PARAM_CC_FLAG_APPL | UDS_SVC_PARAM_CC_FLAG_NWM, 0, &uds_msg_req),
        pre_end, TAG, "-> Request failed");
    /* Response */
    nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
    ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, pre_end, TAG, "-> Response error (nrc:0x%02x)", nrc);
    ESP_LOGI(TAG, "-> Succeed");
    uds_clear_msg(&uds_msg_req);
    uds_clear_msg(&uds_msg_res);

    /* Read data of manufacturer spare part number */
    ESP_LOGI(TAG, "-> Read data(DID=0xF187) of manufacturer spare part number...");
    /* Set physical addressing */
    ESP_GOTO_ON_ERROR(uds_set_functional_addressing(uds_handle, false), pre_end, TAG,
                      "-> Set physical addressing failed");
    /* Request */
    uint16_t dids[] = {UDS_SVC_PARAM_DI_VMSPNDID};
    ESP_GOTO_ON_ERROR(uds_svc_read_data_by_identifier(uds_handle, dids, sizeof(dids) / sizeof(dids[0]), &uds_msg_req),
                      pre_end, TAG, "-> Request failed");
    /* Response */
    nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
    ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, pre_end, TAG, "-> Response error (nrc:0x%02x)", nrc);
    ESP_LOGI(TAG, "-> Succeed");
    uds_print_data((char*)"Data", uds_msg_res.tp_data_buffer, 3, uds_msg_res.tp_data_size - 3);
    uds_clear_msg(&uds_msg_req);
    uds_clear_msg(&uds_msg_res);

    /* Switch to Programming Session */
    ESP_LOGI(TAG, "-> Switch to Programming Session...");
    /* Request */
    ESP_GOTO_ON_ERROR(uds_svc_diagnostic_session_control(uds_handle, UDS_SVC_PARAM_DSC_ECUPS, &uds_msg_req), pre_end,
                      TAG, "-> Request failed");
    /* Response */
    nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
    ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, pre_end, TAG, "-> Response error (nrc:0x%02x)", nrc);
    ESP_LOGI(TAG, "-> Succeed");
    uds_clear_msg(&uds_msg_req);
    uds_clear_msg(&uds_msg_res);

    /* Request Seed */
    ESP_LOGI(TAG, "-> Request Seed...");
    /* Request */
    ESP_GOTO_ON_ERROR(uds_svc_security_access(uds_handle, UDS_SVC_PARAM_SA_RSD_3, NULL, 0, &uds_msg_req), pre_end, TAG,
                      "-> Request failed");
    /* Response */
    nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
    ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, pre_end, TAG, "-> Response error (nrc:0x%02x)", nrc);
    ESP_GOTO_ON_FALSE(uds_msg_res.tp_data_size - 2 == 4, ESP_FAIL, pre_end, TAG, "-> Seed length error");
    ESP_LOGI(TAG, "-> Succeed");
    uds_print_data((char*)"Seed", uds_msg_res.tp_data_buffer, 2, uds_msg_res.tp_data_size - 2);
    /* Calculate key */
    uint32_t sk_data[4] = {0};  // seed/key
    uint8_t key_data[4] = {0};  // key
    for (uint32_t i = 0; i < 4; i++) {
        sk_data[i] = uds_msg_res.tp_data_buffer[2 + i];
    }
    eco_base_uds_seed2key(sk_data, sk_data + 1, sk_data + 2, sk_data + 3);
    for (uint32_t i = 0; i < 4; i++) {
        key_data[i] = 0xFF & sk_data[i];
    }
    uds_print_data((char*)"Key", key_data, 0, sizeof(key_data));
    uds_clear_msg(&uds_msg_req);
    uds_clear_msg(&uds_msg_res);

    /* Send key */
    ESP_LOGI(TAG, "-> Send key...");
    /* Request */
    ESP_GOTO_ON_ERROR(uds_svc_security_access(uds_handle, UDS_SVC_PARAM_SA_SK_4, key_data,
                                              sizeof(key_data) / sizeof(key_data[0]), &uds_msg_req),
                      pre_end, TAG, "-> Request failed");
    /* Response */
    nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
    ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, pre_end, TAG, "-> Response error (nrc:0x%02x)", nrc);
    ESP_LOGI(TAG, "-> Succeed");
    uds_clear_msg(&uds_msg_req);
    uds_clear_msg(&uds_msg_res);

pre_end:
    if (ESP_OK != ret) {
        remote_log(REMOTE_LOG_TYPE_ERR, "刷写前置处理失败");
    }
    return ret;
}

/**
 * @brief Erase and write every section data
 * @param[inout] uds_handle: UDS handle
 * @param[in] srecord: Pointer to a srecord structure object to store the parsed srecord data
 * @retval A value of esp_err_t type
 */
static esp_err_t _flash_section(uds_handle_t uds_handle, const srecord_t* srecord) {
    ESP_RETURN_ON_FALSE(uds_handle && srecord, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    uds_msg_t uds_msg_req = UDS_EMPTY_MSG();
    uds_msg_t uds_msg_res = UDS_EMPTY_MSG();
    uds_nrc_t nrc = UDS_NRC_PR;
    uint8_t optional_data1[10] = {0};
    uint8_t optional_data2[10] = {0};

    ESP_LOGI(TAG, "-> Will flash %ld sections", srecord->ew_sections_count);

    for (uint32_t i = 0; i < srecord->ew_sections_count; i++) {
        ESP_LOGI(TAG, "-> Flash section %ld/%ld", i + 1, srecord->ew_sections_count);

        /* Start routine to erase memory */
        ESP_LOGI(TAG, "--> Start Routine(RID=0xFF00) to erase memory...");

        /* The first 4 is the number of bytes for the erase address,
           and the second 4 is the number of bytes for the erase size. */
        optional_data1[0] = 0x44;
        memcpy(&optional_data1[1], srecord->ew_sections[i].head.data_addr_bytes, 4);
        memcpy(&optional_data1[1 + 4], srecord->ew_sections[i].head.data_len_bytes, 4);

        /* Request */
        ESP_GOTO_ON_ERROR(uds_svc_routine_control(uds_handle, UDS_SVC_PARAM_RC_STR, UDS_SVC_PARAM_RC_RID_EM_,
                                                  optional_data1, 9, &uds_msg_req),
                          flash_section_end, TAG, "--> Request failed");
        /* Response */
        nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
        ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, flash_section_end, TAG, "-> Response error (nrc:0x%02x)", nrc);
        ESP_GOTO_ON_FALSE(0 == uds_msg_res.tp_data_buffer[uds_msg_res.tp_data_size - 1], ESP_FAIL, flash_section_end,
                          TAG, "--> Erase memory failed");
        ESP_LOGI(TAG, "--> Succeed");
        uds_clear_msg(&uds_msg_req);
        uds_clear_msg(&uds_msg_res);

        /* Request download */
        ESP_LOGI(TAG, "--> Request download...");
        /* Request */
        memcpy(optional_data1, srecord->ew_sections[i].head.data_addr_bytes, 4);  // Address
        memcpy(optional_data2, srecord->ew_sections[i].head.data_len_bytes, 4);   // Length
        ESP_GOTO_ON_ERROR(
            uds_svc_request_download(uds_handle, 0, 0, optional_data1, 4, optional_data2, 4, &uds_msg_req),
            flash_section_end, TAG, "--> Request failed");
        /* Response */
        nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
        ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, flash_section_end, TAG, "--> Response error (nrc:0x%02x)", nrc);
        uint64_t temp_block_size = 0;  // Temporary store the maximum block bytes size
        uint8_t temp_block_size_size = uds_msg_res.tp_data_buffer[1] >> 4;
        ESP_GOTO_ON_FALSE(
            0 == utils_bytes_to_uint(&temp_block_size, &uds_msg_res.tp_data_buffer[2], temp_block_size_size, true),
            ESP_FAIL, flash_section_end, TAG, "--> Calculate maximum bytes of each transmission block error");
        uint32_t block_size = (uint32_t)temp_block_size;
        ESP_LOGI(TAG, "--> Succeed, maximum bytes of each transmission block is %ld", block_size);
        uds_clear_msg(&uds_msg_req);
        uds_clear_msg(&uds_msg_res);

        /* Transfer data */

        /* Remove the 2 bytes for the command identifier and block sequence counter */
        block_size -= 2;
        /* Length of the section data to be transferred */
        uint32_t data_size = srecord->ew_sections[i].head.data_len;
        /* Block sequence counter, starts at 1, resets to 0 after 255 */
        uint8_t block_sequence_counter = 0;
        /* Total of blocks needed to transfer the section */
        uint32_t block_sum = (data_size + block_size - 1) / block_size;
        /* Actual size for transfer block */
        uint32_t size = 0;

        for (uint32_t bi = 0, counter = 3; bi < block_sum; bi++) {
            /* If the block sequence counter reaches 0xFF, reset it to 0; otherwise, increment it by 1. */
            if (block_sequence_counter == 0xFF) {
                block_sequence_counter = -1;
            }
            block_sequence_counter += 1;

            ESP_LOGI(TAG, "--> Transfer block %ld/%ld, seq=%d...", bi + 1, block_sum, block_sequence_counter);

            /* If the remaining bytes greater than the maximum block bytes,
               the transfer size is the maximum block bytes */
            size = data_size - bi * block_size;
            if (size > block_size) {
                size = block_size;
            }

            /* Request */
            ESP_GOTO_ON_ERROR(
                uds_svc_transfer_data(uds_handle, block_sequence_counter,
                                      srecord->ew_sections[i].data + bi * block_size, (uint16_t)size, &uds_msg_req),
                flash_section_end, TAG, "--> Request failed");
            /* Response */
            nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
            ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, flash_section_end, TAG, "--> Response error (nrc:0x%02x)",
                              nrc);
            ESP_GOTO_ON_FALSE(uds_msg_res.tp_data_buffer[1] == block_sequence_counter, ESP_FAIL, flash_section_end, TAG,
                              "--> Block sequence counter mismatch, sent=%d, returned=%d", block_sequence_counter,
                              uds_msg_res.tp_data_buffer[1]);
            uds_clear_msg(&uds_msg_req);
            uds_clear_msg(&uds_msg_res);
            /* Amount already flashed */
            uds_handle->flashed_data_amount += size;
            if (3 <= counter) {
                counter = 0;
                ESP_GOTO_ON_FALSE(uds_handle->flashed_data_amount <= uds_handle->flash_data_amount, ESP_FAIL,
                                  flash_section_end, TAG, "--> Flashed bytes overflow %ld/%ld",
                                  uds_handle->flashed_data_amount, uds_handle->flash_data_amount);
                ESP_LOGI(TAG, "--> Succeed, flashed bytes %ld/%ld %.1f%%", uds_handle->flashed_data_amount,
                         uds_handle->flash_data_amount,
                         uds_handle->flashed_data_amount * 100.0 / uds_handle->flash_data_amount);
                remote_log(REMOTE_LOG_TYPE_PRG, "%ld/%ld-%.1f", uds_handle->flashed_data_amount,
                           uds_handle->flash_data_amount,
                           uds_handle->flashed_data_amount * 100.0 / uds_handle->flash_data_amount);
            }
            counter++;
        }

        /* Request transfer exit */
        ESP_LOGI(TAG, "--> Request transfer exit...");
        /* Request */
        ESP_GOTO_ON_ERROR(uds_svc_request_transfer_exit(uds_handle, NULL, 0, &uds_msg_req), flash_section_end, TAG,
                          "--> Request failed");
        /* Response */
        nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
        ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, flash_section_end, TAG, "--> Response error (nrc:0x%02x)", nrc);
        ESP_LOGI(TAG, "--> Succeed");
        uds_clear_msg(&uds_msg_req);
        uds_clear_msg(&uds_msg_res);

        ESP_LOGI(TAG, "-> Flash section %ld/%ld succeed", i + 1, srecord->ew_sections_count);
    }

flash_section_end:
    if (ESP_OK != ret) {
        remote_log(REMOTE_LOG_TYPE_ERR, "刷写数据失败");
    }
    return ret;
}

/**
 * @brief After erase and write section data, execute post-processing
 * @param[inout] uds_handle: UDS handle
 * @param[in] srecord: Pointer to a srecord structure object to store the parsed srecord data
 * @retval A value of esp_err_t type
 */
static esp_err_t _flash_post(uds_handle_t uds_handle, const srecord_t* srecord) {
    ESP_RETURN_ON_FALSE(uds_handle, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    static uds_msg_t uds_msg_req = UDS_EMPTY_MSG();
    static uds_msg_t uds_msg_res = UDS_EMPTY_MSG();
    uds_nrc_t nrc = UDS_NRC_PR;

    /* Start routine to check data integrity */
    ESP_LOGI(TAG, "-> Start Routine(RID=0x0202) to check data integrity...");
    /* Request */
    ESP_GOTO_ON_ERROR(uds_svc_routine_control(uds_handle, UDS_SVC_PARAM_RC_STR, 0x0202, srecord->crc_bytes,
                                              sizeof(srecord->crc_bytes) / sizeof(srecord->crc_bytes[0]), &uds_msg_req),
                      post_end, TAG, "-> Request failed");
    /* Response */
    nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
    ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, post_end, TAG, "-> Response error (nrc:0x%02x)", nrc);
    ESP_GOTO_ON_FALSE(0 == uds_msg_res.tp_data_buffer[uds_msg_res.tp_data_size - 1], ESP_FAIL, post_end, TAG,
                      "-> Check data integrity failed");
    ESP_LOGI(TAG, "-> Succeed");
    uds_clear_msg(&uds_msg_req);
    uds_clear_msg(&uds_msg_res);

    /* Start routine to check programming dependencies */
    ESP_LOGI(TAG, "-> Start routine(RID=0xFF01) to check programming dependencies...");
    /* Request */
    ESP_GOTO_ON_ERROR(
        uds_svc_routine_control(uds_handle, UDS_SVC_PARAM_RC_STR, UDS_SVC_PARAM_RC_RID_CPD_, NULL, 0, &uds_msg_req),
        post_end, TAG, "-> Request failed");
    /* Response */
    nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
    ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, post_end, TAG, "-> Response error (nrc:0x%02x)", nrc);
    ESP_GOTO_ON_FALSE(0 == uds_msg_res.tp_data_buffer[uds_msg_res.tp_data_size - 1], ESP_FAIL, post_end, TAG,
                      "-> Check programming dependencies failed");
    ESP_LOGI(TAG, "-> Succeed");
    uds_clear_msg(&uds_msg_req);
    uds_clear_msg(&uds_msg_res);

    /* Hard reset ECU */
    ESP_LOGI(TAG, "-> Hard reset ECU...");
    /* Request */
    ESP_GOTO_ON_ERROR(uds_svc_ecu_reset(uds_handle, UDS_SVC_PARAM_ER_HR, &uds_msg_req), post_end, TAG,
                      "-> Request failed");
    /* Response */
    nrc = uds_wait_response(uds_handle, &uds_msg_req, &uds_msg_res);
    ESP_GOTO_ON_FALSE(UDS_NRC_PR == nrc, ESP_FAIL, post_end, TAG, "-> Response error (nrc:0x%02x)", nrc);
    ESP_LOGI(TAG, "-> Succeed");
    uds_clear_msg(&uds_msg_req);
    uds_clear_msg(&uds_msg_res);

post_end:
    if (ESP_OK != ret) {
        remote_log(REMOTE_LOG_TYPE_ERR, "刷写后置处理失败");
    }
    return ret;
}

/**
 * @brief Poll task(ISO-TP task)
 * @param[in] pvParameters: A struct 'uds_handle_t'
 * @retval A value of esp_err_t type
 * @note
 */
static void _poll_task(void* pvParameters) {
    esp_err_t ret = ESP_OK;
    uint32_t notified_value = 0;

    /* Notify the main task that this task has been started */
    if (s_main_task_handle) {
        ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotify(s_main_task_handle, EV_BIT_MAIN_RECV_STARTED_FROM_POLL, eSetBits),
                          ESP_FAIL, poll_end, TAG, "Notify task '%s' failed", ECO_UDS_FLASH_TASK_NAME);
    }
    ESP_LOGW(TAG, "Task '%s' started on core %d", __FUNCTION__, xPortGetCoreID());

    uds_handle_t uds_handle = (uds_handle_t)pvParameters;
    ESP_GOTO_ON_FALSE(uds_handle, ESP_ERR_INVALID_ARG, poll_end, TAG, "Invalid parameters");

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
                          ESP_FAIL, poll_end, TAG, "Notify task '%s' failed", ECO_UDS_FLASH_TASK_NAME);
    }

    /* Polling */
    while (true) {
        if (xSemaphoreTake(uds_handle->mutex, portMAX_DELAY) == pdTRUE) {
            esp_isotp_poll(uds_handle->isotp_handle);
            xSemaphoreGive(uds_handle->mutex);
            // vTaskDelay(pdMS_TO_TICKS(ECO_ISOTP_POLL_INTERVAL_MS));
        }

        /* Wait for notification of stop from flash task */
        if (pdTRUE ==
                xTaskNotifyWait(0xFFFFFFFF, 0xFFFFFFFF, &notified_value, pdMS_TO_TICKS(ECO_ISOTP_POLL_INTERVAL_MS)) &&
            notified_value & EV_BIT_POLL_RECV_STOP_FROM_MAIN) {
            break;
        }
    }

poll_end:
    /* Notify the main task that this task has been stoped */
    if (s_main_task_handle) {
        ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotify(s_main_task_handle, EV_BIT_MAIN_RECV_STOPED_FROM_POLL, eSetBits),
                          ESP_FAIL, poll_end, TAG, "Notify task '%s' failed", ECO_UDS_FLASH_TASK_NAME);
    }

    (void)ret;
    UBaseType_t remaining = uxTaskGetStackHighWaterMark(NULL);
    ESP_LOGW(TAG, "Task '%s' exited from core %d, stack remaining: %u bytes", __FUNCTION__, xPortGetCoreID(),
             remaining * sizeof(StackType_t));

    vTaskDelete(NULL);
}

/**
 * @brief Main task(Flash task)
 * @param[in] pvParameters: A pointer to struct 'eco_flash_config_t'
 * @retval
 * @note
 */
static void _main_task(void* pvParameters) {
    esp_err_t ret = ESP_OK;
    uint32_t notified_value = 0;
    srecord_t* srecord = NULL;
    uint32_t start_time = 0;
    uint32_t cost_time = 0;

    ESP_LOGW(TAG, "Task '%s' started on core %d", __FUNCTION__, xPortGetCoreID());

    /* Get configuration */
    const eco_flash_config_t* config = (eco_flash_config_t*)pvParameters;
    ESP_GOTO_ON_FALSE(config, ESP_ERR_INVALID_ARG, main_end, TAG, "Invalid parameters");

    ESP_LOGI(TAG, "Flash bitrate: %ld kbps, tx_id: 0x%lX, rx_id: 0x%lX, func_id: 0x%lX, file: %s", config->bitrate_kbps,
             config->txid, config->rxid, config->auxid, config->filepath);

    remote_log(REMOTE_LOG_TYPE_MSG, "刷写参数：波特率 %ldkbps, 请求地址 0x%lX, 响应地址 0x%lX, 功能地址 0x%lX, 文件 %s",
               config->bitrate_kbps, config->txid, config->rxid, config->auxid, config->filepath);

    /* Create UDS object */
    uds_config_t uds_cfg = {.timeout_config = {.send_timeout = ECO_UDS_FLASH_SEND_MSG_TIMEOUT_MS,
                                               .recv_timeout = ECO_UDS_FLASH_RECV_MSG_TIMEOUT_MS},
                            .bitrate = config->bitrate_kbps * 1000,
                            .tx_id = config->txid,
                            .rx_id = config->rxid,
                            .func_id = config->auxid,
                            .tx_buffer_size = ECO_UDS_FLASH_TX_BUFFER_MAX,
                            .rx_buffer_size = ECO_UDS_FLASH_RX_BUFFER_MAX};
    ESP_GOTO_ON_ERROR(uds_create(&uds_cfg, &s_uds_handle), main_end, TAG, "uds_create failed");

    /* Send a message to test CAN bus */
    can_wrap_test(false);

    /* Start poll task */
    BaseType_t task_created =
        xTaskCreatePinnedToCore(_poll_task, ECO_ISOTP_POLL_TASK_NAME, ECO_ISOTP_POLL_TASK_STACK_SIZE, s_uds_handle,
                                ECO_ISOTP_POLL_TASK_PRIORITY, &s_poll_task_handle, ECO_ISOTP_POLL_TASK_CORE_ID);
    ESP_GOTO_ON_FALSE(pdTRUE == task_created, ESP_FAIL, main_end, TAG, "Create task '%s' failed",
                      ECO_ISOTP_POLL_TASK_NAME);
    /* Wait for notification that poll task has been started*/
    ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotifyWait(0xFFFFFFFF, 0xFFFFFFFF, &notified_value,
                                                pdMS_TO_TICKS(ECO_UDS_FLASH_TASK_WAIT_NOTIFY_TIMEOUT_MS)) &&
                          notified_value & EV_BIT_MAIN_RECV_STARTED_FROM_POLL,
                      ESP_FAIL, main_end, TAG, "Task '%s' execute failed", ECO_ISOTP_POLL_TASK_NAME);
    /* Notify the poll task to start poll */
    ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotify(s_poll_task_handle, EV_BIT_POLL_RECV_START_FROM_MAIN, eSetBits), ESP_FAIL,
                      main_end, TAG, "Notify task '%s' failed", ECO_ISOTP_POLL_TASK_NAME);
    /* Wait for notification that poll task is polling */
    ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotifyWait(0xFFFFFFFF, 0xFFFFFFFF, &notified_value,
                                                pdMS_TO_TICKS(ECO_UDS_FLASH_TASK_WAIT_NOTIFY_TIMEOUT_MS)) &&
                          notified_value & EV_BIT_MAIN_RECV_POLLING_FROM_POLL,
                      ESP_FAIL, main_end, TAG, "Task '%s' started poll failed", ECO_ISOTP_POLL_TASK_NAME);

    /* Store parameter */
    char proto[] = "UDS";
    nvs_opt_set(NVS_TYPE_STR, "flash_proto", proto, sizeof(proto));
    nvs_opt_set(NVS_TYPE_U32, "flash_baud", &config->bitrate_kbps, sizeof(uint32_t));
    nvs_opt_set(NVS_TYPE_U32, "flash_txid", &config->txid, sizeof(uint32_t));
    nvs_opt_set(NVS_TYPE_U32, "flash_rxid", &config->rxid, sizeof(uint32_t));
    nvs_opt_set(NVS_TYPE_U32, "flash_auxid", &config->auxid, sizeof(uint32_t));

    /* Parse srecord file */
    start_time = utils_get_ms();
    srecord = srecord_create(ECO_UDS_FLASH_PRESET_EW_SECTIONS_CAPACITY);
    ESP_GOTO_ON_ERROR(srecord_parse(config->filepath, srecord), main_end, TAG, "srecord_parse failed");
    cost_time = utils_get_ms() - start_time;
    ESP_LOGW(TAG, "Parse srecord file cost %ld ms", cost_time);
    srecord_print(srecord);

    remote_log(REMOTE_LOG_TYPE_MSG, "解析文件 %s 完成, 耗时 %.2f s", srecord->filepath, cost_time / 1000.0);

    /* The amount of data to be flashed */
    s_uds_handle->flash_data_amount = srecord->ew_data_amount;

    /* Prepare to flash */
    ESP_GOTO_ON_ERROR(_flash_pre(s_uds_handle), main_end, TAG, "_flash_pre failed");

    /* Flash every section data */
    start_time = utils_get_ms();
    ESP_GOTO_ON_ERROR(_flash_section(s_uds_handle, srecord), main_end, TAG, "_flash_section failed");
    cost_time = utils_get_ms() - start_time;

    /* Finish */
    ESP_GOTO_ON_ERROR(_flash_post(s_uds_handle, srecord), main_end, TAG, "_flash_post failed");

    ESP_LOGI(TAG, "Flash file %s succeed, cost %.2f s", srecord->filepath, cost_time / 1000.0);

    remote_log(REMOTE_LOG_TYPE_FIN, "刷写完成，耗时 %.2f s", cost_time / 1000.0);

main_end:
    /* Notify the poll task to stop */
    if (s_poll_task_handle) {
        ESP_GOTO_ON_FALSE(pdTRUE == xTaskNotify(s_poll_task_handle, EV_BIT_POLL_RECV_STOP_FROM_MAIN, eSetBits),
                          ESP_FAIL, main_end, TAG, "Notify task '%s' failed", ECO_ISOTP_POLL_TASK_NAME);

        /* Wait for notification that poll task has been stoped */
        if (pdTRUE != xTaskNotifyWait(0xFFFFFFFF, 0xFFFFFFFF, &notified_value,
                                      pdMS_TO_TICKS(ECO_UDS_FLASH_TASK_WAIT_NOTIFY_TIMEOUT_MS)) ||
            !(notified_value & EV_BIT_MAIN_RECV_STOPED_FROM_POLL)) {
            ret = ESP_FAIL;
            ESP_LOGE(TAG, "%s(%d): Task '%s' stoped failed", __FUNCTION__, __LINE__, ECO_ISOTP_POLL_TASK_NAME);
        }

        s_poll_task_handle = NULL;
    }

    if (s_uds_handle) {
        uds_delete(s_uds_handle);
        s_uds_handle = NULL;
    }

    if (srecord) {
        srecord_delete(srecord);
    }

    if (ret != ESP_OK) {
        remote_log(REMOTE_LOG_TYPE_ERR, "刷写失败");
    }

    UBaseType_t remaining = uxTaskGetStackHighWaterMark(NULL);
    ESP_LOGW(TAG, "Task '%s' exited from core %d, stack remaining: %u bytes", __FUNCTION__, xPortGetCoreID(),
             remaining * sizeof(StackType_t));

    s_main_task_handle = NULL;
    vTaskDelete(NULL);
}

/**
 * @brief Start main task(UDS flash task)
 * @param[in] config: A pointer to struct 'eco_flash_config_t'
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t eco_uds_flash_start(const eco_flash_config_t* config) {
    esp_err_t ret = ESP_OK;

    ESP_GOTO_ON_FALSE(config, ESP_ERR_INVALID_ARG, start_end, TAG, "Invalid parameters");

    ESP_GOTO_ON_FALSE(!s_main_task_handle, ESP_ERR_NOT_ALLOWED, start_end, TAG, "Task '%s' is already running",
                      ECO_UDS_FLASH_TASK_NAME);
    ESP_GOTO_ON_FALSE(!s_poll_task_handle, ESP_ERR_NOT_ALLOWED, start_end, TAG, "Task '%s' is already running",
                      ECO_ISOTP_POLL_TASK_NAME);

    /* Start main task */
    BaseType_t task_created = xTaskCreatePinnedToCore(
        _main_task, ECO_UDS_FLASH_TASK_NAME, ECO_UDS_FLASH_TASK_STACK_SIZE, (eco_flash_config_t*)config,
        ECO_UDS_FLASH_TASK_PRIORITY, &s_main_task_handle, ECO_UDS_FLASH_TASK_CORE_ID);
    ESP_GOTO_ON_FALSE(pdTRUE == task_created, ESP_FAIL, start_end, TAG, "Start task '%s' failed",
                      ECO_UDS_FLASH_TASK_NAME);

start_end:
    if (ret == ESP_OK) {
        remote_log(REMOTE_LOG_TYPE_MSG, "启动 UDS Flash 任务");
    } else {
        remote_log(REMOTE_LOG_TYPE_ERR, "启动 UDS Flash 任务失败");
    }

    return ret;
}

/****************EOF****************/
