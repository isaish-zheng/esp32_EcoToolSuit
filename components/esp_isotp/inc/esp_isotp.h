/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once
/**
 * @file esp_isotp.h
 * @brief ISO-TP (ISO 15765-2) Transport Protocol Implementation
 *
 * ISO-TP enables transmission of data larger than 8 bytes over TWAI networks
 * through automatic fragmentation and reassembly.
 *
 * ## How it Works
 *
 * **Small packets (≤7 bytes)**: Sent in a single TWAI frame immediately.
 * **Large packets (>7 bytes)**: Split into multiple frames - first frame sent immediately,
 * remaining frames sent during esp_isotp_poll() calls.
 *
 * ## Basic Usage
 * ```c
 * esp_isotp_handle_t handle;
 * esp_isotp_new_transport(twai_node, &config, &handle);
 *
 * while (1) {
 *     esp_isotp_poll(handle);  // MUST call regularly!
 *
 *     // Send data (non-blocking)
 *     esp_isotp_send(handle, data, size);
 *
 *     // Check for received data (non-blocking)
 *     uint16_t received_size;
 *     if (esp_isotp_receive(handle, buffer, sizeof(buffer), &received_size) == ESP_OK) {
 *         // Complete message received
 *     }
 *
 *     vTaskDelay(pdMS_TO_TICKS(5));
 * }
 * ```
 */

#include "esp_err.h"
// #include "esp_twai.h"
#include "can_wrap.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief ISO-TP link handle
 */
typedef struct esp_isotp_link_t *esp_isotp_handle_t;

/**
 * @brief Configuration structure for creating a new ISO-TP link
 */
typedef struct {
    uint32_t tx_id;                  /*!< TWAI ID for transmitting ISO-TP frames */
    uint32_t rx_id;                  /*!< TWAI ID for receiving ISO-TP frames */
    uint32_t tx_buffer_size;         /*!< Size of the transmit buffer (max message size to send) */
    uint32_t rx_buffer_size;         /*!< Size of the receive buffer (max message size to receive) */
} esp_isotp_config_t;

/**
 * @brief Create a new ISO-TP link
 *
 * @param can_wrap CAN wrapper handle
 * @param config Pointer to the configuration structure
 * @param[out] out_handle Pointer to store the created ISO-TP handle
 * @return esp_err_t
 *     - ESP_OK: Success
 *     - ESP_ERR_INVALID_ARG: Invalid argument
 *     - ESP_ERR_NO_MEM: Out of memory
 */
esp_err_t esp_isotp_new_transport(can_wrap_handle_t can_wrap, const esp_isotp_config_t *config, esp_isotp_handle_t *out_handle);

/**
 * @brief Send data over an ISO-TP link (non-blocking)
 *
 * Immediately sends first/single frame and returns. For multi-frame messages,
 * remaining frames are sent during subsequent esp_isotp_poll() calls.
 *
 * @param handle ISO-TP handle
 * @param data Data to send
 * @param size Data length in bytes
 * @return
 *     - ESP_OK: Send initiated successfully
 *     - ESP_ERR_NOT_FINISHED: Previous send still in progress
 *     - ESP_ERR_NO_MEM: Data too large for buffer
 *     - ESP_ERR_INVALID_ARG: Invalid parameters
 */
esp_err_t esp_isotp_send(esp_isotp_handle_t handle, const uint8_t *data, uint32_t size);

/**
 * @brief Extract a complete received message (non-blocking)
 *
 * This function only extracts data that has already been assembled by esp_isotp_poll().
 * It does NOT process incoming TWAI frames - that happens in esp_isotp_poll().
 *
 * Process: TWAI frames → esp_isotp_poll() assembles → esp_isotp_receive() extracts
 *
 * @param handle ISO-TP handle
 * @param data Buffer to store received data
 * @param size Buffer size in bytes
 * @param[out] received_size Actual received data length
 * @return
 *     - ESP_OK: Complete message extracted and internal buffer cleared
 *     - ESP_ERR_NOT_FOUND: No complete message ready for extraction
 *     - ESP_ERR_INVALID_ARG: Invalid parameters
 */
esp_err_t esp_isotp_receive(esp_isotp_handle_t handle, uint8_t *data, uint32_t size, uint32_t *received_size);

/**
 * @brief Poll the ISO-TP link to process messages (CRITICAL - call regularly!)
 *
 * This function drives the ISO-TP state machine. Call every 1-10ms for proper operation.
 *
 * What it does:
 * - Sends remaining frames for multi-frame messages
 * - Processes incoming TWAI frames and assembles complete messages
 * - Handles flow control and timeouts
 * - Updates internal state machine
 *
 * Without regular polling: multi-frame sends will stall and receives won't complete.
 *
 * @param handle ISO-TP handle
 * @return
 *     - ESP_OK: Processing successful
 *     - ESP_ERR_INVALID_ARG: Invalid parameters
 */
esp_err_t esp_isotp_poll(esp_isotp_handle_t handle);

/**
 * @brief Delete an ISO-TP link
 *
 * @param handle The handle of the ISO-TP link to delete
 * @return
 *     - ESP_OK: Success
 *     - ESP_ERR_INVALID_ARG: Invalid argument
 */
esp_err_t esp_isotp_delete(esp_isotp_handle_t handle);

/**
 * @brief Set the transmit ID for an ISO-TP link
 *
 * @param handle The handle of the ISO-TP link
 * @param tx_id The transmit ID to set
 * @return
 *     - ESP_OK: Success
 *     - ESP_ERR_INVALID_ARG: Invalid argument
 * @note Custom function
 */
esp_err_t esp_isotp_set_tx_id(esp_isotp_handle_t handle, uint32_t tx_id);

/**
 * @brief CAN frame received callback
 * 
 * @param[in] frame: Pointer to CAN frame received
 * @param[in] user_ctx: User context(esp_isotp_handle_t)
 * @retval A value of bool type
 * @note Custom function
 */
esp_err_t esp_isotp_rx_frame_cb(const can_wrap_frame_t* frame, void* user_ctx);

#ifdef __cplusplus
}
#endif
