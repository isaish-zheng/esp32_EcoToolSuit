/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        ccp.c
* @author      zyd
* @version     v1.0.0
* @date        2026-09-30
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/
#include "ccp.h"

/* Logging tag */
static const char* TAG = "ccp";

/**
 * @brief Establishes a logical connection between a master applicaiton and a slave unit
 * @param[inout] handle: CCP handle
 * @param[out] dto: Pointer to response message(DTO)
 * @note
 * @retval A value of ccp_err_t type
 */
ccp_err_t ccp_connect(ccp_handle_t handle, ccp_dto_t* dto) {
    ESP_RETURN_ON_FALSE(handle && dto, CCP_ERROR_UDAE, TAG, "Invalid parameters");

    ccp_cro_t cro = CCP_EMPTY_CRO();
    uint8_t data[] = {handle->sta_addr & 0xFF, (handle->sta_addr >> 8) & 0xFF};
    ccp_err_t ret = ccp_send_cro(handle, CCP_CMD_CONNECT, data, sizeof(data), &cro);
    if (CCP_ERROR_ACKNOWLEDGE_OK != ret) return ret;

    return ccp_wait_dto(handle, &cro, dto);
}

/**
 * @brief Exchanges IDs between Master and Slave for automatic session configuration
 * @param[inout] handle: CCP handle
 * @param[in] master_data: Optional master data (ID)
 * @param[in] data_len: Length of the master data
 * @param[out] ecu_data: Slave ID and Resource Information buffer
 * @param[out] dto: Pointer to response message(DTO)
 * @note
 * @retval A value of ccp_err_t type
 */
ccp_err_t ccp_exchange_id(ccp_handle_t handle, uint8_t* master_data, uint32_t data_len, ccp_exchange_data_t* ecu_data,
                          ccp_dto_t* dto) {
    ESP_RETURN_ON_FALSE(handle && ecu_data && dto, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    ccp_cro_t cro = CCP_EMPTY_CRO();
    ccp_err_t ret = ccp_send_cro(handle, CCP_CMD_EXCHANGE_ID, master_data, data_len, &cro);
    if (CCP_ERROR_ACKNOWLEDGE_OK != ret) return ret;

    ret = ccp_wait_dto(handle, &cro, dto);
    if (CCP_ERROR_ACKNOWLEDGE_OK == ret) {
        ecu_data->id_length = dto->data[0];
        ecu_data->data_type = dto->data[1];
        ecu_data->availability_mask = dto->data[2];
        ecu_data->protection_mask = dto->data[3];
    }

    return ret;
}

/**
 * @brief Returns Seed data for a seed&key algorithm to unlock a slave functionality
 * @param[inout] handle: CCP handle
 * @param[in] resource: The resource being asked. See 'Resource / Protection Mask' values
 * @param[out] current_status: Current protection status of the asked resource
 * @param[out] seed: Seed value for the seed&key algorithm, must be 4 bytes long
 * @param[out] dto: Pointer to response message(DTO)
 * @note
 * @retval A value of ccp_err_t type
 */
ccp_err_t ccp_get_seed(ccp_handle_t handle, uint8_t resource, bool* current_status, uint8_t* seed, ccp_dto_t* dto) {
    ESP_RETURN_ON_FALSE(handle && current_status && seed && dto, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    ccp_cro_t cro = CCP_EMPTY_CRO();
    ccp_err_t ret = ccp_send_cro(handle, CCP_CMD_GET_SEED, &resource, sizeof(uint8_t), &cro);
    if (CCP_ERROR_ACKNOWLEDGE_OK != ret) return ret;

    ret = ccp_wait_dto(handle, &cro, dto);
    if (CCP_ERROR_ACKNOWLEDGE_OK == ret) {
        *current_status = dto->data[0];
        memcpy(seed, &dto->data[1], 4);
    }

    return ret;
}

/**
 * @brief Unlocks the security protection of a resource within a connected slave
 * @param[inout] handle: CCP handle
 * @param[in] key: A buffer with the key computed from a seed value 
 * @param[in] key_len: The length in bytes of the key buffer value
 * @param[out] privileges: The current privileges status on the slave
 * @param[out] dto: Pointer to response message(DTO)
 * @note
 * @retval A value of ccp_err_t type
 */
ccp_err_t ccp_unlock(ccp_handle_t handle, uint8_t* key, uint8_t key_len, uint8_t* privileges, ccp_dto_t* dto) {
    ESP_RETURN_ON_FALSE(handle && privileges && dto, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    ccp_cro_t cro = CCP_EMPTY_CRO();
    ccp_err_t ret = ccp_send_cro(handle, CCP_CMD_UNLOCK, key, key_len, &cro);
    if (CCP_ERROR_ACKNOWLEDGE_OK != ret) return ret;

    ret = ccp_wait_dto(handle, &cro, dto);
    if (CCP_ERROR_ACKNOWLEDGE_OK == ret) {
        *privileges = dto->data[0];
    }

    return ret;
}

/**
 * @brief Initializes a base pointer for all following memory transfers
 * @param[inout] handle: CCP handle
 * @param[in] used_mta: Memory Transfer Address (MTA) number (0 or 1)
 * @param[in] addr_extension: Address extension
 * @param[in] addr: Address
 * @param[out] dto: Pointer to response message(DTO)
 * @note
 * @retval A value of ccp_err_t type
 */
ccp_err_t ccp_set_memory_transfer_address(ccp_handle_t handle, uint8_t used_mta, uint8_t addr_extension, uint32_t addr,
                                          ccp_dto_t* dto) {
    ESP_RETURN_ON_FALSE(handle && dto, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    ccp_cro_t cro = CCP_EMPTY_CRO();
    uint8_t data[] = {used_mta,           addr_extension, (addr >> 24) & 0xFF, (addr >> 16) & 0xFF,
                      (addr >> 8) & 0xFF, addr & 0xFF};
    ccp_err_t ret = ccp_send_cro(handle, CCP_CMD_SET_MEMORY_TRANS_ADDR, data, sizeof(data), &cro);
    if (CCP_ERROR_ACKNOWLEDGE_OK != ret) return ret;

    return ccp_wait_dto(handle, &cro, dto);
}

/**
 * @brief Erases non-volatile memory (FLASH EPROM) prior to reprogramming
 * @param[inout] handle: CCP handle
 * @param[in] memory_size: Memory size in bytes to be erased
 * @param[out] dto: Pointer to response message(DTO)
 * @note
 * @retval A value of ccp_err_t type
 */
ccp_err_t ccp_clear_memory(ccp_handle_t handle, uint32_t memory_size, ccp_dto_t* dto) {
    ESP_RETURN_ON_FALSE(handle && dto, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    ccp_cro_t cro = CCP_EMPTY_CRO();
    uint8_t data[] = {(memory_size >> 24) & 0xFF, (memory_size >> 16) & 0xFF, (memory_size >> 8) & 0xFF,
                      memory_size & 0xFF};
    ccp_err_t ret = ccp_send_cro(handle, CCP_CMD_CLEAR_MEMORY, data, sizeof(data), &cro);
    if (CCP_ERROR_ACKNOWLEDGE_OK != ret) return ret;

    return ccp_wait_dto(handle, &cro, dto);
}

/**
 * @brief Programms a block of data into non-volatile (FLASH, EPROM) memory, starting at the current MTA0
 * @param[inout] handle: CCP handle
 * @param[in] data: Buffer with the data to be programmed
 * @param[in] data_size: Size of the 'data' block to be programmed
 * @param[out] mta0_ext: MTA0 extension after post-increment
 * @param[out] mta0_addr: MTA0 Address after post-increment
 * @param[out] dto: Pointer to response message(DTO)
 * @note The MTA0 pointer is post-incremented by the value of 'data_size'
 * @retval A value of ccp_err_t type
 */
ccp_err_t ccp_program(ccp_handle_t handle, uint8_t* data, uint8_t data_size, uint8_t* mta0_ext, uint32_t* mta0_addr,
                      ccp_dto_t* dto) {
    ESP_RETURN_ON_FALSE(handle && data_size <= 5 && mta0_ext && mta0_addr && dto, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid parameters");
    if (data_size > 0) {
        ESP_RETURN_ON_FALSE(data, CCP_ERROR_UDAE, TAG, "Invalid parameters");
    }

    ccp_cro_t cro = CCP_EMPTY_CRO();
    uint8_t data_send[6] = {0};
    data_send[0] = data_size;
    if (data_size > 0) {
        memcpy(&data_send[1], data, data_size);
    }

    ccp_err_t ret = ccp_send_cro(handle, CCP_CMD_PROGRAM, data_send, 1 + data_size, &cro);
    if (CCP_ERROR_ACKNOWLEDGE_OK != ret) return ret;

    ret = ccp_wait_dto(handle, &cro, dto);
    if (CCP_ERROR_ACKNOWLEDGE_OK == ret) {
        *mta0_ext = dto->data[0];
        *mta0_addr = (dto->data[1] << 24) | (dto->data[2] << 16) | (dto->data[3] << 8) | dto->data[4];
    }

    return ret;
}

/**
 * @brief Calculates a checksum result of the memory block that is defined by MTA0
 * @param[inout] handle: CCP handle
 * @param[in] block_size: Block size in bytes
 * @param[out] checksum_data: Checksum data (implementation specific)
 * @param[inout] checksum_size: Size of the checksum data
 * @param[out] dto: Pointer to response message(DTO)
 * @note
 * @retval A value of ccp_err_t type
 */
ccp_err_t ccp_build_checksum(ccp_handle_t handle, uint32_t block_size, uint8_t* checksum_data, uint8_t* checksum_size,
                             ccp_dto_t* dto) {
    ESP_RETURN_ON_FALSE(handle && block_size > 0 && checksum_data && checksum_size && dto, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid parameters");

    ccp_cro_t cro = CCP_EMPTY_CRO();
    uint8_t data[] = {(block_size >> 24) & 0xFF, (block_size >> 16) & 0xFF, (block_size >> 8) & 0xFF,
                      block_size & 0xFF};
    ccp_err_t ret = ccp_send_cro(handle, CCP_CMD_BUILD_CHECKSUM, data, sizeof(data), &cro);
    if (CCP_ERROR_ACKNOWLEDGE_OK != ret) return ret;

    ret = ccp_wait_dto(handle, &cro, dto);
    if (CCP_ERROR_ACKNOWLEDGE_OK == ret) {
        *checksum_size = dto->data[0];
        memcpy(checksum_data, &dto->data[1], *checksum_size);
    }

    return ret;
}

/**
 * @brief User-defined function, Set program start address
 * @param[inout] handle: CCP handle
 * @param[in] start_type: program start type(should be 0x01)
 * @param[in] start_addr: program start address
 * @param[out] dto: Pointer to response message(DTO)
 * @note
 * @retval A value of ccp_err_t type
 */
ccp_err_t ccp_ud_set_program_start_address(ccp_handle_t handle, uint8_t start_type, uint32_t start_addr,
                                           ccp_dto_t* dto) {
    ESP_RETURN_ON_FALSE(handle && dto, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    ccp_cro_t cro = CCP_EMPTY_CRO();
    uint8_t data[] = {start_type, (start_addr >> 24) & 0xFF, (start_addr >> 16) & 0xFF, (start_addr >> 8) & 0xFF,
                      start_addr & 0xFF};
    ccp_err_t ret = ccp_send_cro(handle, CCP_CMD_UD_SET_PROGRAM_START_ADDR, data, sizeof(data), &cro);
    if (CCP_ERROR_ACKNOWLEDGE_OK != ret) return ret;

    return ccp_wait_dto(handle, &cro, dto);
}

/****************EOF****************/
