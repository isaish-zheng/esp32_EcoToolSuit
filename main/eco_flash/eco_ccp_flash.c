/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        eco_ccp_flash.c
* @author      zyd
* @version     v1.0.0
* @date        2026-10-08
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#include "eco_ccp_flash.h"

/* Logging tag */
static const char* TAG = "eco_ccp_flash";

/* CCP handle */
static ccp_handle_t s_ccp_handle = NULL;

/* Main task handle */
static TaskHandle_t s_main_task_handle = NULL;

/**
 * @brief Create connection to ECU
 * @param[inout] ccp_handle: CCP handle
 * @retval A value of esp_err_t type
 * @note
 */
static esp_err_t _create_connect(ccp_handle_t ccp_handle) {
    ESP_RETURN_ON_FALSE(ccp_handle, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    ccp_cro_t cro = CCP_EMPTY_CRO();
    ccp_dto_t dto = CCP_EMPTY_DTO();
    ccp_err_t err = CCP_ERROR_ACKNOWLEDGE_OK;
    uint32_t interval = 20;
    uint32_t connected_max = 3;
    uint32_t connected_count = 0;
    uint32_t start_time = utils_get_ms();
    uint32_t timeout_ms = ccp_handle->timeout_ms;
    bool has_tip = false;

    /* Temporary change timeout to x to brief wait for response */
    ccp_handle->timeout_ms = interval;
    while (true) {
        ccp_clear_msg(&cro, &dto);

        uint8_t data[] = {ccp_handle->sta_addr & 0xFF, (ccp_handle->sta_addr >> 8) & 0xFF};
        ccp_handle->ctr = 0;
        ccp_send_cro(ccp_handle, CCP_CMD_CONNECT, data, sizeof(data), &cro);
        twai_node_transmit_wait_all_done(ccp_handle->can_wrap->twai_node, 1000);

        err = ccp_wait_dto(ccp_handle, &cro, &dto);
        if (CCP_ERROR_ACKNOWLEDGE_OK == err) {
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
    for (int i = 0; i < ECO_CCP_FLASH_RX_DTO_QUEUE_LEN; i++) {
        ccp_wait_dto(ccp_handle, &cro, &dto);
        vTaskDelay(pdMS_TO_TICKS(2));
    }

    /* Restore timeout to original value */
    ccp_handle->timeout_ms = timeout_ms;

    return ret;
}

/**
 * @brief Prepare to flash, such as: create connection, check environment etc.
 * @param[inout] ccp_handle: CCP handle
 * @retval A value of esp_err_t type
 */
static esp_err_t _flash_pre(ccp_handle_t ccp_handle) {
    ESP_RETURN_ON_FALSE(ccp_handle, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    ccp_dto_t dto = CCP_EMPTY_DTO();
    ccp_err_t err = CCP_ERROR_ACKNOWLEDGE_OK;

    ESP_LOGI(TAG, "-> Connect...");
    ret = _create_connect(ccp_handle);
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

    ESP_LOGI(TAG, "-> Exchange ID...");
    ccp_exchange_data_t ecu_data = {0};
    err = ccp_exchange_id(ccp_handle, NULL, 0, &ecu_data, &dto);
    ESP_GOTO_ON_FALSE(CCP_ERROR_ACKNOWLEDGE_OK == err, ESP_FAIL, pre_end, TAG, "-> Failed (err:0x%02x)", err);
    ESP_LOGI(TAG, "-> Succeed");
    ESP_LOGI(TAG, "--> Length of the Slave Device ID: 0x%02x", ecu_data.id_length);
    ESP_LOGI(TAG, "--> Data type qualifier of the Slave Device ID: 0x%02x", ecu_data.data_type);
    ESP_LOGI(TAG, "--> Resource Availability Mask: 0x%02x", ecu_data.availability_mask);
    ESP_LOGI(TAG, "--> Resource Protection Mask: 0x%02x", ecu_data.protection_mask);
    ccp_clear_msg(NULL, &dto);

    ESP_LOGI(TAG, "-> Get seed...");
    bool current_status = false;
    uint8_t seed[4] = {0};
    err = ccp_get_seed(ccp_handle, CCP_RSM_MEMORY_PROGRAMMING, &current_status, seed, &dto);
    ESP_GOTO_ON_FALSE(CCP_ERROR_ACKNOWLEDGE_OK == err, ESP_FAIL, pre_end, TAG, "-> Failed (err:0x%02x)", err);
    ESP_LOGI(TAG, "-> Succeed");
    ESP_LOGI(TAG, "--> Flashing resource locked: %s", current_status ? "yes" : "no");
    ccp_print_data((char*)"Seed", seed, 0, sizeof(seed));
    /* Calculate key */
    uint8_t key[4] = {0};
    uint16_t size_key = 0;
    ASAP1A_CCP_ComputeKeyFromSeed(seed, sizeof(seed), key, sizeof(key), &size_key);
    ccp_print_data((char*)"Key", key, 0, sizeof(key));
    ccp_clear_msg(NULL, &dto);

    ESP_LOGI(TAG, "-> Unlock...");
    uint8_t privileges = 0;
    err = ccp_unlock(ccp_handle, key, size_key, &privileges, &dto);
    ESP_GOTO_ON_FALSE(CCP_ERROR_ACKNOWLEDGE_OK == err, ESP_FAIL, pre_end, TAG, "-> Failed (err:0x%02x)", err);
    ESP_LOGI(TAG, "-> Succeed");
    ESP_LOGI(TAG, "--> Resource Privileges Mask: 0x%02x", privileges);
    ccp_clear_msg(NULL, &dto);

pre_end:
    if (ESP_OK != ret) {
        remote_log(REMOTE_LOG_TYPE_ERR, "刷写前置处理失败");
    }
    return ret;
}

/**
 * @brief Erase and write every section data
 * @param[inout] ccp_handle: UDS handle
 * @param[in] srecord: Pointer to a srecord structure object to store the parsed srecord data
 * @retval A value of esp_err_t type
 */
static esp_err_t _flash_section(ccp_handle_t ccp_handle, const srecord_t* srecord) {
    ESP_RETURN_ON_FALSE(ccp_handle && srecord, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    ccp_dto_t dto = CCP_EMPTY_DTO();
    ccp_err_t err = CCP_ERROR_ACKNOWLEDGE_OK;

    ESP_LOGI(TAG, "-> Will erase %ld sections", srecord->ew_sections_count);

    for (uint32_t i = 0; i < srecord->ew_sections_count; i++) {
        ESP_LOGI(TAG, "-> Erase section %ld/%ld, addr: 0x%08x, size: 0x%08x", i + 1, srecord->ew_sections_count,
                 srecord->ew_sections[i].head.data_addr, srecord->ew_sections[i].head.data_len);

        /* Set MTA */
        err = ccp_set_memory_transfer_address(ccp_handle, 0, 0, srecord->ew_sections[i].head.data_addr, &dto);
        ESP_GOTO_ON_FALSE(CCP_ERROR_ACKNOWLEDGE_OK == err, ESP_FAIL, flash_section_end, TAG, "-> Failed (err:0x%02x)",
                          err);
        ccp_clear_msg(NULL, &dto);

        /* Clear memory */
        err = ccp_clear_memory(ccp_handle, srecord->ew_sections[i].head.data_len, &dto);
        ESP_GOTO_ON_FALSE(CCP_ERROR_ACKNOWLEDGE_OK == err, ESP_FAIL, flash_section_end, TAG, "-> Failed (err:0x%02x)",
                          err);
        ccp_clear_msg(NULL, &dto);
    }

    ESP_LOGI(TAG, "-> Will flash %ld sections", srecord->ew_sections_count);

    uint8_t mta0_ext = 0;
    uint32_t mta0_addr = 0;
    uint32_t mta0_addr_old = 0;
    for (uint32_t i = 0; i < srecord->ew_sections_count; i++) {
        ESP_LOGI(TAG, "-> Flash section %ld/%ld, addr: 0x%08x, size: 0x%08x", i + 1, srecord->ew_sections_count,
                 srecord->ew_sections[i].head.data_addr, srecord->ew_sections[i].head.data_len);

        /* Set MTA */
        err = ccp_set_memory_transfer_address(ccp_handle, 0, 0, srecord->ew_sections[i].head.data_addr, &dto);
        ESP_GOTO_ON_FALSE(CCP_ERROR_ACKNOWLEDGE_OK == err, ESP_FAIL, flash_section_end, TAG, "-> Failed (err:0x%02x)",
                          err);
        ccp_clear_msg(NULL, &dto);

        /* The maximum number of bytes transmitted per block */
        uint32_t block_size = 5;
        /* Length of the section data to be transferred */
        uint32_t data_size = srecord->ew_sections[i].head.data_len;
        /* Total of blocks needed to transfer the section */
        uint32_t block_sum = (data_size + block_size - 1) / block_size;
        /* Actual size for transfer block */
        uint32_t size = 0;

        mta0_addr_old = srecord->ew_sections[i].head.data_addr;
        for (uint32_t bi = 0, counter = 3000; bi < block_sum; bi++) {
            /* If the remaining bytes greater than the maximum block bytes,
               the transfer size is the maximum block bytes */
            size = data_size - bi * block_size;
            if (size > block_size) {
                size = block_size;
            }

            /* Program */
            err = ccp_program(ccp_handle, srecord->ew_sections[i].data + bi * block_size, (uint8_t)size, &mta0_ext,
                              &mta0_addr, &dto);
            ESP_GOTO_ON_FALSE(CCP_ERROR_ACKNOWLEDGE_OK == err, ESP_FAIL, flash_section_end, TAG,
                              "-> Failed (err:0x%02x)", err);
            ccp_clear_msg(NULL, &dto);

            ESP_GOTO_ON_FALSE(mta0_addr - mta0_addr_old == size, ESP_FAIL, flash_section_end, TAG,
                              "-> Failed (flash block size: %lu, expected: %lu)", mta0_addr - mta0_addr_old, size);
            mta0_addr_old = mta0_addr;

            /* Amount already flashed */
            ccp_handle->flashed_data_amount += size;
            if (3000 <= counter) {
                counter = 0;
                ESP_GOTO_ON_FALSE(ccp_handle->flashed_data_amount <= ccp_handle->flash_data_amount, ESP_FAIL,
                                  flash_section_end, TAG, "--> Flashed bytes overflow %ld/%ld",
                                  ccp_handle->flashed_data_amount, ccp_handle->flash_data_amount);
                ESP_LOGI(TAG, "--> Flashed bytes %ld/%ld %.1f%%", ccp_handle->flashed_data_amount,
                         ccp_handle->flash_data_amount,
                         ccp_handle->flashed_data_amount * 100.0 / ccp_handle->flash_data_amount);
                remote_log(REMOTE_LOG_TYPE_PRG, "%ld/%ld-%.1f", ccp_handle->flashed_data_amount,
                           ccp_handle->flash_data_amount,
                           ccp_handle->flashed_data_amount * 100.0 / ccp_handle->flash_data_amount);
            }
            counter++;
        }
    }

    /* Send a programming frame with all zeros only after programming all data segments,
       otherwise the checksum of the last data segment will be incorrect */
    err = ccp_program(ccp_handle, NULL, 0, &mta0_ext, &mta0_addr, &dto);
    ESP_GOTO_ON_FALSE(CCP_ERROR_ACKNOWLEDGE_OK == err, ESP_FAIL, flash_section_end, TAG, "-> Failed (err:0x%02x)", err);
    ccp_clear_msg(NULL, &dto);

    ESP_LOGI(TAG, "-> Will check %ld sections", srecord->ew_sections_count);

    for (uint32_t i = 0; i < srecord->ew_sections_count; i++) {
        ESP_LOGI(TAG, "-> Check section %ld/%ld, addr: 0x%08x, size: 0x%08x", i + 1, srecord->ew_sections_count,
                 srecord->ew_sections[i].head.data_addr, srecord->ew_sections[i].head.data_len);

        /* Set MTA */
        err = ccp_set_memory_transfer_address(ccp_handle, 0, 0, srecord->ew_sections[i].head.data_addr, &dto);
        ESP_GOTO_ON_FALSE(CCP_ERROR_ACKNOWLEDGE_OK == err, ESP_FAIL, flash_section_end, TAG, "-> Failed (err:0x%02x)",
                          err);
        ccp_clear_msg(NULL, &dto);

        /* Build checksum */
        uint8_t checksum[4] = {0};
        uint8_t checksum_len = 0;
        err = ccp_build_checksum(ccp_handle, srecord->ew_sections[i].head.data_len, checksum, &checksum_len, &dto);
        ESP_GOTO_ON_FALSE(CCP_ERROR_ACKNOWLEDGE_OK == err, ESP_FAIL, flash_section_end, TAG, "-> Failed (err:0x%02x)",
                          err);
        ccp_clear_msg(NULL, &dto);

        ESP_GOTO_ON_FALSE(2 == checksum_len, ESP_FAIL, flash_section_end, TAG,
                          "-> Failed (checksum size: %d, expected: 2)", checksum_len);
        uint16_t crc =
            crc_calc(CRC16_MODBUS, srecord->ew_sections[i].data, srecord->ew_sections[i].head.data_len) & 0xFFFF;
        ccp_print_data((char*)"Received checksum", checksum, 0, checksum_len);
        uint8_t crc_data[2] = {crc >> 8 & 0xFF, crc & 0xFF};
        ccp_print_data((char*)"Calculated checksum", crc_data, 0, sizeof(crc_data));
        ESP_GOTO_ON_FALSE(checksum[0] == (crc >> 8 & 0xFF) && checksum[1] == (crc & 0xFF), ESP_FAIL, flash_section_end,
                          TAG, "-> Failed (checksum mismatch)");
    }

flash_section_end:
    if (ESP_OK != ret) {
        remote_log(REMOTE_LOG_TYPE_ERR, "刷写数据失败");
    }
    return ret;
}

/**
 * @brief After erase and write section data, execute post-processing
 * @param[inout] ccp_handle: UDS handle
 * @param[in] srecord: Pointer to a srecord structure object to store the parsed srecord data
 * @retval A value of esp_err_t type
 */
static esp_err_t _flash_post(ccp_handle_t ccp_handle, const srecord_t* srecord) {
    ESP_RETURN_ON_FALSE(ccp_handle, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    ccp_dto_t dto = CCP_EMPTY_DTO();
    ccp_err_t err = CCP_ERROR_ACKNOWLEDGE_OK;

    ESP_LOGI(TAG, "-> Set program start address...");
    uint32_t start_addr = srecord->pgm_addr_bytes[0] << 24 | srecord->pgm_addr_bytes[1] << 16 |
                          srecord->pgm_addr_bytes[2] << 8 | srecord->pgm_addr_bytes[3];
    err = ccp_ud_set_program_start_address(ccp_handle, 1, start_addr, &dto);
    ESP_GOTO_ON_FALSE(CCP_ERROR_ACKNOWLEDGE_OK == err, ESP_FAIL, post_end, TAG, "-> Failed (err:0x%02x)", err);
    ESP_LOGI(TAG, "-> Succeed");
    ccp_clear_msg(NULL, &dto);

post_end:
    if (ESP_OK != ret) {
        remote_log(REMOTE_LOG_TYPE_ERR, "刷写后置处理失败");
    }
    return ret;
}

/**
 * @brief Main task(Flash task)
 * @param[in] pvParameters: A pointer to struct 'eco_flash_config_t'
 * @retval
 * @note
 */
static void _main_task(void* pvParameters) {
    esp_err_t ret = ESP_OK;
    srecord_t* srecord = NULL;
    uint32_t start_time = 0;
    uint32_t cost_time = 0;

    ESP_LOGW(TAG, "Task '%s' started on core %d", __FUNCTION__, xPortGetCoreID());

    /* Get configuration */
    const eco_flash_config_t* config = (eco_flash_config_t*)pvParameters;
    ESP_GOTO_ON_FALSE(config, ESP_ERR_INVALID_ARG, main_end, TAG, "Invalid parameters");

    ESP_LOGI(TAG, "Flash bitrate: %ld kbps, cro_id: 0x%lX, dto_id: 0x%lX, ecu_addr: 0x%lX, file: %s",
             config->bitrate_kbps, config->txid, config->rxid, config->auxid, config->filepath);

    remote_log(REMOTE_LOG_TYPE_MSG, "刷写参数：波特率 %ldkbps, 请求地址 0x%lX, 响应地址 0x%lX, 站地址 0x%lX, 文件 %s",
               config->bitrate_kbps, config->txid, config->rxid, config->auxid, config->filepath);

    /* Create CCP object */
    ccp_config_t ccp_cfg = {.timeout_ms = ECO_CCP_FLASH_CRO_TIMEOUT_MS,
                            .bitrate = config->bitrate_kbps * 1000,
                            .cro_id = config->txid,
                            .dto_id = config->rxid,
                            .sta_addr = config->auxid,
                            .rx_queue_len = ECO_CCP_FLASH_RX_DTO_QUEUE_LEN};
    ESP_GOTO_ON_ERROR(ccp_create(&ccp_cfg, &s_ccp_handle), main_end, TAG, "ccp_create failed");

    /* Send a message to test CAN bus */
    can_wrap_test(false);

    /* Store parameter */
    char proto[] = "CCP";
    nvs_opt_set(NVS_TYPE_STR, "flash_proto", proto, sizeof(proto));
    nvs_opt_set(NVS_TYPE_U32, "flash_baud", &config->bitrate_kbps, sizeof(uint32_t));
    nvs_opt_set(NVS_TYPE_U32, "flash_txid", &config->txid, sizeof(uint32_t));
    nvs_opt_set(NVS_TYPE_U32, "flash_rxid", &config->rxid, sizeof(uint32_t));
    nvs_opt_set(NVS_TYPE_U32, "flash_auxid", &config->auxid, sizeof(uint32_t));

    /* Parse srecord file */
    start_time = utils_get_ms();
    srecord = srecord_create(ECO_CCP_FLASH_PRESET_EW_SECTIONS_CAPACITY);
    ESP_GOTO_ON_ERROR(srecord_parse(config->filepath, srecord), main_end, TAG, "srecord_parse failed");
    cost_time = utils_get_ms() - start_time;
    ESP_LOGW(TAG, "Parse srecord file cost %ld ms", cost_time);
    srecord_print(srecord);

    remote_log(REMOTE_LOG_TYPE_MSG, "解析文件 %s 完成, 耗时 %.2f s", srecord->filepath, cost_time / 1000.0);

    /* The amount of data to be flashed */
    s_ccp_handle->flash_data_amount = srecord->ew_data_amount;

    /* Prepare to flash */
    ESP_GOTO_ON_ERROR(_flash_pre(s_ccp_handle), main_end, TAG, "_flash_pre failed");

    /* Flash every section data */
    start_time = utils_get_ms();
    ESP_GOTO_ON_ERROR(_flash_section(s_ccp_handle, srecord), main_end, TAG, "_flash_section failed");
    cost_time = utils_get_ms() - start_time;

    /* Finish */
    ESP_GOTO_ON_ERROR(_flash_post(s_ccp_handle, srecord), main_end, TAG, "_flash_post failed");

    ESP_LOGI(TAG, "Flash file %s succeed, cost %.2f s", srecord->filepath, cost_time / 1000.0);

    remote_log(REMOTE_LOG_TYPE_FIN, "刷写完成，耗时 %.2f s", cost_time / 1000.0);

main_end:
    if (s_ccp_handle) {
        ccp_delete(s_ccp_handle);
        s_ccp_handle = NULL;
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
 * @brief Start main task(CCP flash task)
 * @param[in] config: A pointer to struct 'eco_flash_config_t'
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t eco_ccp_flash_start(const eco_flash_config_t* config) {
    esp_err_t ret = ESP_OK;

    ESP_GOTO_ON_FALSE(config, ESP_ERR_INVALID_ARG, start_end, TAG, "Invalid parameters");

    ESP_GOTO_ON_FALSE(!s_main_task_handle, ESP_ERR_NOT_ALLOWED, start_end, TAG, "Task '%s' is already running",
                      ECO_CCP_FLASH_TASK_NAME);

    /* Start main task */
    BaseType_t task_created = xTaskCreatePinnedToCore(
        _main_task, ECO_CCP_FLASH_TASK_NAME, ECO_CCP_FLASH_TASK_STACK_SIZE, (eco_flash_config_t*)config,
        ECO_CCP_FLASH_TASK_PRIORITY, &s_main_task_handle, ECO_CCP_FLASH_TASK_CORE_ID);
    ESP_GOTO_ON_FALSE(pdTRUE == task_created, ESP_FAIL, start_end, TAG, "Start task '%s' failed",
                      ECO_CCP_FLASH_TASK_NAME);

start_end:
    if (ret == ESP_OK) {
        remote_log(REMOTE_LOG_TYPE_MSG, "启动 CCP Flash 任务");
    } else {
        remote_log(REMOTE_LOG_TYPE_ERR, "启动 CCP Flash 任务失败");
    }

    return ret;
}

/****************EOF****************/
