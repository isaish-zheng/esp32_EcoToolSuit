/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        ccp.h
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

#ifndef __CAN_CAL_PROTO_H
#define __CAN_CAL_PROTO_H

#include "ccp_base.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Establishes a logical connection between a master applicaiton and a slave unit */
ccp_err_t ccp_connect(ccp_handle_t handle, ccp_dto_t* dto);

/* Exchanges IDs between Master and Slave for automatic session configuration */
ccp_err_t ccp_exchange_id(ccp_handle_t handle, uint8_t* master_data, uint32_t data_len, ccp_exchange_data_t* ecu_data,
                          ccp_dto_t* dto);

/* Returns Seed data for a seed&key algorithm to unlock a slave functionality */
ccp_err_t ccp_get_seed(ccp_handle_t handle, uint8_t resource, bool* current_status, uint8_t* seed, ccp_dto_t* dto);

/* Unlocks the security protection of a resource within a connected slave */
ccp_err_t ccp_unlock(ccp_handle_t handle, uint8_t* key, uint8_t key_len, uint8_t* privileges, ccp_dto_t* dto);

/* Initializes a base pointer for all following memory transfers */
ccp_err_t ccp_set_memory_transfer_address(ccp_handle_t handle, uint8_t used_mta, uint8_t addr_extension, uint32_t addr,
                                          ccp_dto_t* dto);

/* Erases non-volatile memory (FLASH EPROM) prior to reprogramming */
ccp_err_t ccp_clear_memory(ccp_handle_t handle, uint32_t memory_size, ccp_dto_t* dto);

/* Programms a block of data into non-volatile (FLASH, EPROM) memory, starting at the current MTA0 */
ccp_err_t ccp_program(ccp_handle_t handle, uint8_t* data, uint8_t data_size, uint8_t* mta0_ext, uint32_t* mta0_addr,
                      ccp_dto_t* dto);

/* Calculates a checksum result of the memory block that is defined by MTA0 */
ccp_err_t ccp_build_checksum(ccp_handle_t handle, uint32_t block_size, uint8_t* checksum_data, uint8_t* checksum_size,
                             ccp_dto_t* dto);

/* User-defined function, Set program start address */
ccp_err_t ccp_ud_set_program_start_address(ccp_handle_t handle, uint8_t start_type, uint32_t start_addr,
                                           ccp_dto_t* dto);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
