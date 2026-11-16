/**
******************************************************************************
* @file        http_server.c
* @author      zyd
* @version     v1.0.0
* @date        2026-07-27
* @brief       Provide an HTTP file management server
******************************************************************************
* @note
*   2026-07-29 v1.0.0 zyd: 
      - Initial version, do some stuff about optimizing responses and return values, etc.
      - Add websocket support.
      - Add .h file.
      - Add hd and ws_fd into struct http_server_data, limit only one WebSocket connection.
      - Add callbacks _open_fn and _close_fn to print socket status.
      - Add Sync and Async send message function to websocket client.
******************************************************************************
* @attention
*   Modified from the Espressif example
******************************************************************************
*/

/* SPDX-FileCopyrightText: 2022-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "http_server.h"

/* Logging tag */
static const char* TAG = "http_server";

/* File writing task handle */
static TaskHandle_t s_file_write_task_handle = NULL;

/* Global server data */
static struct http_server_data* s_server_data = NULL;

/**
 * @brief Centralized error handling function for file write task 
 * @param[inout] server_data: HTTP server data
 * @param[inout] current_fd:  File descriptor
 * @param[inout] current_filepath: File path
 * @param[inout] current_file_id: File ID
 * @param[inout] dma_buffer_used: DMA buffer used
 * @param[in] error_reason: Error reason
 * @retval
 * @note
 */
static void _handle_file_write_error(struct http_server_data* server_data, int* current_fd, char* current_filepath,
                                     uint32_t* current_file_id, size_t* dma_buffer_used, const char* error_reason) {
    /* Log the error */
    ESP_LOGE(TAG, "File write error: %s", error_reason);

    /* Clean up file if open */
    if (*current_fd >= 0) {
        close(*current_fd);
        *current_fd = -1;

        /* Delete incomplete/failed file */
        if (current_filepath[0] != '\0') {
            unlink(current_filepath);
            ESP_LOGE(TAG, "Deleted failed file: %s", current_filepath);
        }
    }

    /* Reset all state variables */
    current_filepath[0] = '\0';
    *current_file_id = 0;
    *dma_buffer_used = 0;

    /* Notify user of error */
    xEventGroupSetBits(server_data->file_event_group, FILE_WRITE_ERROR_BIT);
}

/**
 * @brief File writing task function
 * @param[in] pvParameters: A pointer to 'struct http_server_data'
 * @retval
 * @note
 */
static void _file_write_task(void* pvParameters) {
    struct http_server_data* server_data = (struct http_server_data*)pvParameters;
    int current_fd = -1; /* Use file descriptor instead of FILE pointer */
    char current_filepath[FAT_FS_FILE_PATH_MAX] = {0};
    uint32_t current_file_id = 0;
    size_t dma_buffer_used = 0; /* Track how much of DMA buffer is currently filled */

    ESP_LOGI(TAG, "File writing task started");

    while (1) {
        /* Receive item from ring buffer */
        size_t item_size;
        void* item = xRingbufferReceive(server_data->file_ring_buffer, &item_size, portMAX_DELAY);
        if (!item) {
            _handle_file_write_error(server_data, &current_fd, current_filepath, &current_file_id, &dma_buffer_used,
                                     "Failed to receive item from ring buffer");
            continue;
        }

        /* Extract item header */
        item_header_t* header = (item_header_t*)item;

        /* Calculate data start position and size */
        void* data;
        size_t data_size = header->data_size;

        /* Process different types of data chunks */
        chunk_type_t chunk_type = (chunk_type_t)GET_CHUNK_TYPE(header->file_id);
        if (chunk_type == CHUNK_TYPE_FIRST || chunk_type == CHUNK_TYPE_FIRST_FINAL) {
            /* First data chunk contains file path, read from after the header
             */
            char* filepath_ptr = (char*)item + sizeof(item_header_t);
            data = filepath_ptr + header->path_len + 1;  // +1 for null terminator

            /* Close previous file if open and flush any pending data */
            if (current_fd >= 0) {
                _handle_file_write_error(server_data, &current_fd, current_filepath, &current_file_id, &dma_buffer_used,
                                         "Closing previous file without FINAL chunk");
                /* Do not return item - continue processing this first chunk */
            }

            /* Open new file and reset DMA buffer */
            current_fd = open(filepath_ptr, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dma_buffer_used = 0;  // Reset DMA buffer for new file
            ESP_LOGI(TAG, "Opening file for writing: %s", filepath_ptr);
            if (current_fd < 0) {
                _handle_file_write_error(server_data, &current_fd, current_filepath, &current_file_id, &dma_buffer_used,
                                         "Failed to open file for writing");
                vRingbufferReturnItem(server_data->file_ring_buffer, item);
                continue;
            }

            /* Save file path and ID */
            strncpy(current_filepath, filepath_ptr, FAT_FS_FILE_PATH_MAX - 1);
            current_filepath[FAT_FS_FILE_PATH_MAX - 1] = '\0';  // Ensure null termination
            current_file_id = GET_FILE_ID(header->file_id);
        } else {
            /* Middle and final chunks data follows directly after the header */
            data = (char*)item + sizeof(item_header_t);

            /* Check if file ID matches */
            uint16_t chunk_file_id = GET_FILE_ID(header->file_id);
            if (chunk_file_id != current_file_id || current_fd < 0) {
                /* Received chunk with non-matching file ID, or no file is
                 * currently open */
                ESP_LOGE(TAG, "Received chunk for unknown file ID: %u (current: %u)", (unsigned int)chunk_file_id,
                         (unsigned int)current_file_id);
                _handle_file_write_error(server_data, &current_fd, current_filepath, &current_file_id, &dma_buffer_used,
                                         "File ID mismatch or no file open");
                vRingbufferReturnItem(server_data->file_ring_buffer, item);
                continue;
            }
        }

        /* Add data to DMA buffer using batched writing for optimal SD card performance */
        size_t remaining = data_size;
        char* data_ptr = (char*)data;

        /* Accumulate data in DMA buffer and write when full */
        while (remaining > 0) {
            size_t space_available = FILE_DMA_BUFFER_SIZE - dma_buffer_used;
            size_t copy_size = (remaining < space_available) ? remaining : space_available;

            /* Copy data into DMA buffer */
            memcpy(server_data->file_dma_buffer + dma_buffer_used, data_ptr, copy_size);
            dma_buffer_used += copy_size;
            data_ptr += copy_size;
            remaining -= copy_size;

            /* Write DMA buffer when full */
            if (dma_buffer_used == FILE_DMA_BUFFER_SIZE) {
                uint32_t start_time = esp_log_timestamp();
                ssize_t written = write(current_fd, server_data->file_dma_buffer, FILE_DMA_BUFFER_SIZE);
                uint32_t end_time = esp_log_timestamp();

                if (written != FILE_DMA_BUFFER_SIZE) {
                    ESP_LOGE(TAG, "DMA buffer write failed! %s (%d of %u bytes written)", current_filepath,
                             (int)written, (unsigned int)FILE_DMA_BUFFER_SIZE);
                    _handle_file_write_error(server_data, &current_fd, current_filepath, &current_file_id,
                                             &dma_buffer_used, "DMA buffer write failed");
                    /* Return current item and continue to next iteration */
                    vRingbufferReturnItem(server_data->file_ring_buffer, item);
                    continue;
                }

                ESP_LOGD(TAG, "Wrote DMA buffer %u bytes to %s in %u ms (%.2f KB/s)",
                         (unsigned int)FILE_DMA_BUFFER_SIZE, current_filepath, (unsigned int)(end_time - start_time),
                         (float)FILE_DMA_BUFFER_SIZE / (float)(end_time - start_time));
                dma_buffer_used = 0;
            }
        }

        /* Return item to the ring buffer */
        vRingbufferReturnItem(server_data->file_ring_buffer, item);

        /* If this is the final part of the file, close it */
        if (chunk_type == CHUNK_TYPE_FINAL || chunk_type == CHUNK_TYPE_FIRST_FINAL) {
            /* Flush any remaining data in DMA buffer */
            if (dma_buffer_used > 0) {
                ssize_t written = write(current_fd, server_data->file_dma_buffer, dma_buffer_used);

                if (written != (ssize_t)dma_buffer_used) {
                    ESP_LOGE(TAG,
                             "Final DMA buffer flush failed! %s (%d of %u "
                             "bytes written)",
                             current_filepath, (int)written, (unsigned int)dma_buffer_used);
                    _handle_file_write_error(server_data, &current_fd, current_filepath, &current_file_id,
                                             &dma_buffer_used, "Final DMA buffer flush failed");
                    continue;
                } else {
                    ESP_LOGD(TAG, "Final flush: %u bytes to %s", (unsigned int)dma_buffer_used, current_filepath);
                }
                dma_buffer_used = 0;
            }

            /* Always close the file descriptor */
            if (current_fd >= 0) {
                fsync(current_fd); /* Ensure data is written to storage device */
                close(current_fd);
                current_fd = -1;
            }

            /* Successful completion - no errors occurred */
            ESP_LOGI(TAG, "File writing complete: %s", current_filepath);
            xEventGroupSetBits(server_data->file_event_group, FILE_WRITE_SUCCESS_BIT);

            /* Reset state for next file */
            current_filepath[0] = '\0';
            current_file_id = 0;
            dma_buffer_used = 0;
        }
    }
}

/**
 * @brief URL decode, convert the % encoded string into raw string
 * @param[out] dst: buffer to store decoded string
 * @param[in] src: string to be decoded
 * @param[in] dst_size: length of the 'dst' buffer
 * @retval length of the decoded string
 * @note e.g.
 * ```
 *   src: /files/My%20Document.txt
 *   dst：/files/My Document.txt
 *   retval: 22
 * ```
 */
__attribute__((unused)) static size_t _url_decode(char* dst, const char* src, size_t dst_size) {
    size_t dst_len = 0;
    const char* src_ptr = src;
    char* dst_ptr = dst;

    while (*src_ptr && dst_len < dst_size - 1) {
        if (*src_ptr == '%' && src_ptr[1] && src_ptr[2]) {
            /* Check if next two characters are valid hex digits */
            if (isxdigit((unsigned char)src_ptr[1]) && isxdigit((unsigned char)src_ptr[2])) {
                /* Convert hex digits to character */
                uint8_t hex1 = isdigit((unsigned char)src_ptr[1]) ? src_ptr[1] - '0'
                                                                  : tolower((unsigned char)src_ptr[1]) - 'a' + 10;
                uint8_t hex2 = isdigit((unsigned char)src_ptr[2]) ? src_ptr[2] - '0'
                                                                  : tolower((unsigned char)src_ptr[2]) - 'a' + 10;

                *dst_ptr++ = (char)((hex1 << 4) | hex2);
                src_ptr += 3;
                dst_len++;
            } else {
                /* Invalid hex sequence, copy as-is */
                *dst_ptr++ = *src_ptr++;
                dst_len++;
            }
        } else if (*src_ptr == '+') {
            /* Convert '+' to space (mainly for query parameters, but harmless
             * in paths) */
            *dst_ptr++ = ' ';
            src_ptr++;
            dst_len++;
        } else {
            /* Copy character as-is */
            *dst_ptr++ = *src_ptr++;
            dst_len++;
        }
    }

    *dst_ptr = '\0';
    return dst_len;
}

/**
 * @brief URL encode, convert unsafe characters into % encoded characters
 * @param[out] dst: buffer to store encoded string
 * @param[in] src: string to be encoded
 * @param[in] dst_size: length of the 'dst' buffer
 * @retval length of the encoded string
 * @note 例如:
 *     src: /files/My Document.txt
 *     dst：/files/My%20Document.txt
 *     retval: 24
 */
__attribute__((unused)) static size_t _url_encode(char* dst, const char* src, size_t dst_size) {
    size_t dst_len = 0;
    const char* src_ptr = src;
    char* dst_ptr = dst;

    while (*src_ptr && dst_len < dst_size - 1) {
        char c = *src_ptr;

        /* Check if character needs encoding */
        if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.' || c == '~' || c == '/') {
            /* Safe character, copy as-is */
            *dst_ptr++ = c;
            dst_len++;
        } else {
            /* Unsafe character, encode as %XX */
            if (dst_len + 3 >= dst_size) {
                /* Not enough space for encoding */
                break;
            }
            uint8_t high = (c >> 4) & 0x0F;
            uint8_t low = c & 0x0F;
            *dst_ptr++ = '%';
            *dst_ptr++ = (high < 10) ? ('0' + high) : ('A' + high - 10);
            *dst_ptr++ = (low < 10) ? ('0' + low) : ('A' + low - 10);
            dst_len += 3;
        }
        src_ptr++;
    }

    *dst_ptr = '\0';
    return dst_len;
}

/**
 * @brief According to the base path and URI, get the full path
 * @param[out] dest: buffer to store full path
 * @param[in] base_path: base path
 * @param[in] uri: URI
 * @param[in] destsize: length of the 'dest' buffer
 * @retval Path without the base path and with the parts after ? and # in the URI removed
 * @note e.g.
 * ```
 *   base_path: /disk
 *   client req：http://192.168.4.1/filemanager/files/photo.jpg?size=thumb#preview
 *   uri: /filemanager/files/photo.jpg?size=thumb#preview
 *   dest: /disk/filemanager/files/photo.jpg (去掉?和#后的内容)
 *   retval: /filemanager/files/photo.jpg (不含/disk)
 * ```
 */
static const char* _get_path_from_uri(char* dest, const char* base_path, const char* uri, size_t destsize) {
    const size_t base_pathlen = strlen(base_path);
    size_t pathlen = strlen(uri);

    const char* quest = strchr(uri, '?');
    if (quest) {
        pathlen = MIN(pathlen, quest - uri);
    }
    const char* hash = strchr(uri, '#');
    if (hash) {
        pathlen = MIN(pathlen, hash - uri);
    }

    /* Create temporary buffer for URL decoding */
    char* temp_uri = alloca(pathlen + 1);
    strlcpy(temp_uri, uri, pathlen + 1);

    /* URL decode the path portion */
    char* decoded_path = alloca(pathlen + 1);
    size_t decoded_len = _url_decode(decoded_path, temp_uri, pathlen + 1);

    /* Check if full path (base + decoded path) fits in destination buffer */
    if (base_pathlen + decoded_len + 1 > destsize) {
        /* Full path string won't fit into destination buffer */
        return NULL;
    }

    /* Construct full path (base + decoded path) */
    strcpy(dest, base_path);
    strcpy(dest + base_pathlen, decoded_path);

    /* Return pointer to path, skipping the base */
    return dest + base_pathlen;
}

/**
 * @brief Check if the file name has the specified extension (case-insensitive)
 * @param[in] filename: file name 
 * @param[in] ext: specified extension
 * @retval true or false
 * @note
 */
#define IS_FILE_EXT(filename, ext)                                  \
    ((filename) != NULL && strlen(filename) >= (sizeof(ext) - 1) && \
     strcasecmp((filename) + strlen(filename) - (sizeof(ext) - 1), (ext)) == 0)

/**
 * @brief According to the file name, set the Content-Type in HTTP response headers
 * @param[in] req: HTTP request handle
 * @param[in] filename: file name
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _set_content_type_from_file(httpd_req_t* req, const char* filename) {
    /* Web resources */
    if (IS_FILE_EXT(filename, ".html") || IS_FILE_EXT(filename, ".htm")) {
        return httpd_resp_set_type(req, "text/html; charset=utf-8");
    } else if (IS_FILE_EXT(filename, ".css")) {
        return httpd_resp_set_type(req, "text/css; charset=utf-8");
    } else if (IS_FILE_EXT(filename, ".js") || IS_FILE_EXT(filename, ".mjs")) {
        return httpd_resp_set_type(req, "application/javascript; charset=utf-8");
    } else if (IS_FILE_EXT(filename, ".json")) {
        return httpd_resp_set_type(req, "application/json; charset=utf-8");
    } else if (IS_FILE_EXT(filename, ".map")) {
        return httpd_resp_set_type(req, "application/json; charset=utf-8");
    } else if (IS_FILE_EXT(filename, ".xml")) {
        return httpd_resp_set_type(req, "application/xml; charset=utf-8");
    } else if (IS_FILE_EXT(filename, ".txt")) {
        return httpd_resp_set_type(req, "text/plain; charset=utf-8");
    } else if (IS_FILE_EXT(filename, ".wasm")) {
        return httpd_resp_set_type(req, "application/wasm");
    } else if (IS_FILE_EXT(filename, ".woff")) {
        return httpd_resp_set_type(req, "font/woff");
    } else if (IS_FILE_EXT(filename, ".woff2")) {
        return httpd_resp_set_type(req, "font/woff2");
    } else if (IS_FILE_EXT(filename, ".ttf")) {
        return httpd_resp_set_type(req, "font/ttf");
    } else if (IS_FILE_EXT(filename, ".otf")) {
        return httpd_resp_set_type(req, "font/otf");
    }

    /* Image */
    if (IS_FILE_EXT(filename, ".jpg") || IS_FILE_EXT(filename, ".jpeg")) {
        return httpd_resp_set_type(req, "image/jpeg");
    } else if (IS_FILE_EXT(filename, ".gif")) {
        return httpd_resp_set_type(req, "image/gif");
    } else if (IS_FILE_EXT(filename, ".ico")) {
        return httpd_resp_set_type(req, "image/x-icon");
    } else if (IS_FILE_EXT(filename, ".svg")) {
        return httpd_resp_set_type(req, "image/svg+xml; charset=utf-8");
    } else if (IS_FILE_EXT(filename, ".bmp")) {
        return httpd_resp_set_type(req, "image/bmp");
    } else if (IS_FILE_EXT(filename, ".webp")) {
        return httpd_resp_set_type(req, "image/webp");
    } else if (IS_FILE_EXT(filename, ".png")) {
        return httpd_resp_set_type(req, "image/png");
    }

    /* Document */
    if (IS_FILE_EXT(filename, ".pdf")) {
        return httpd_resp_set_type(req, "application/pdf");
    } else if (IS_FILE_EXT(filename, ".csv")) {
        return httpd_resp_set_type(req, "text/csv; charset=utf-8");
    } else if (IS_FILE_EXT(filename, ".doc")) {
        return httpd_resp_set_type(req, "application/msword");
    } else if (IS_FILE_EXT(filename, ".docx")) {
        return httpd_resp_set_type(req, "application/vnd.openxmlformats-officedocument.wordprocessingml.document");
    } else if (IS_FILE_EXT(filename, ".xls")) {
        return httpd_resp_set_type(req, "application/vnd.ms-excel");
    } else if (IS_FILE_EXT(filename, ".xlsx")) {
        return httpd_resp_set_type(req, "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet");
    } else if (IS_FILE_EXT(filename, ".ppt")) {
        return httpd_resp_set_type(req, "application/vnd.ms-powerpoint");
    } else if (IS_FILE_EXT(filename, ".pptx")) {
        return httpd_resp_set_type(req, "application/vnd.openxmlformats-officedocument.presentationml.presentation");
    }

    /* Compress */
    if (IS_FILE_EXT(filename, ".rar")) {
        return httpd_resp_set_type(req, "application/x-rar-compressed");
    } else if (IS_FILE_EXT(filename, ".zip")) {
        return httpd_resp_set_type(req, "application/zip");
    } else if (IS_FILE_EXT(filename, ".gz")) {
        return httpd_resp_set_type(req, "application/gzip");
    }

    /* For any other type always set as plain text */
    return httpd_resp_set_type(req, "text/plain; charset=utf-8");
}

/**
 * @brief Send file to client
 * @param[in] req: HTTP request handle
 * @param [in] filepath: File path, like "/disk/dir/text1.txt"
 * @param[in] filename: File name, like "/dir/text1.txt"
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _send_file(httpd_req_t* req, const char* filepath, const char* filename) {
    struct stat file_stat;

    if (stat(filepath, &file_stat) == -1) {
        ESP_LOGE(TAG, "Not found %s in filesystem", filepath);
        /* Respond with 400 Bad Request */
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "File does not exist");
        return ESP_OK;
    }

    int fd = open(filepath, O_RDONLY, 0);
    if (fd == -1) {
        ESP_LOGE(TAG, "Failed to read existing file : %s", filepath);
        /* Respond with 500 Internal Server Error */
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to read existing file");
        return ESP_OK;
    }
    ESP_LOGI(TAG, "Sending file : %s (%ld bytes)...", filename, file_stat.st_size);
    _set_content_type_from_file(req, filename);

    cors_add_headers(req);

    /* Retrieve the pointer to file_read_buffer buffer for temporary storage */
    char* chunk = ((struct http_server_data*)req->user_ctx)->file_read_buffer;
    size_t chunksize;
    do {
        /* Read file in chunks into the file_read_buffer buffer */
        chunksize = read(fd, chunk, FILE_READ_BUFFER_SIZE);
        ESP_LOGD(TAG, "Read %u bytes", (unsigned int)chunksize);

        if (chunksize > 0) {
            /* Send the buffer contents as HTTP response chunk */
            if (httpd_resp_send_chunk(req, chunk, chunksize) != ESP_OK) {
                close(fd);
                ESP_LOGE(TAG, "File sending failed!");
                /* Abort sending file */
                httpd_resp_sendstr_chunk(req, NULL);
                /* Respond with 500 Internal Server Error */
                httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to send file");
                return ESP_OK;
            }
        }

        /* Keep looping till the whole file is sent */
    } while (chunksize != 0);

    /* Close file after sending complete */
    close(fd);
    ESP_LOGI(TAG, "File sending complete");

    /* Respond with an empty chunk to signal HTTP response completion */
    httpd_resp_send_chunk(req, NULL, 0);
    return ESP_OK;
}

/**
 * @brief Simulate USB connect and disconnect
 * @param[in] enable: connect/disconnect
 * @retval
 * @note
 * ```
 *   status      enable  VBUSVALID   BVALID      SESSEND         USB controller recognition
 *   connect     true    1(valid)    1(valid)    0(in progress)  VBUS power on
 *   disconnect  false   0(invalid)  0(invalid)  1(end)          VBUS power off
 * ```
 */
static void _usbd_vbus_enable(bool enable) {
    /* 0: VBUS power off, 1: VBUS power on */
    esp_rom_gpio_connect_in_signal(enable ? GPIO_MATRIX_CONST_ONE_INPUT : GPIO_MATRIX_CONST_ZERO_INPUT,
                                   USB_OTG_VBUSVALID_IN_IDX, 0);
    /* 0: Device B is invalid, 1: Device B is valid */
    esp_rom_gpio_connect_in_signal(enable ? GPIO_MATRIX_CONST_ONE_INPUT : GPIO_MATRIX_CONST_ZERO_INPUT,
                                   USB_SRP_BVALID_IN_IDX, 0);
    /* 0: Session is in progress, 1: Session is end */
    esp_rom_gpio_connect_in_signal(enable ? GPIO_MATRIX_CONST_ONE_INPUT : GPIO_MATRIX_CONST_ZERO_INPUT,
                                   USB_SRP_SESSEND_IN_IDX, 1);
    return;
}

/**
 * @brief Redirect GET requests for /index.html to /
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _redirect_index_html_get_handler(httpd_req_t* req) {
    httpd_resp_set_status(req, "307 Temporary Redirect");
    httpd_resp_set_hdr(req, "Location", "/");
    httpd_resp_send(req, NULL, 0);  // Response body can be empty
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /favicon.ico
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _favicon_get_handler(httpd_req_t* req) {
    extern const unsigned char favicon_ico_start[] asm("_binary_favicon_ico_start");
    extern const unsigned char favicon_ico_end[] asm("_binary_favicon_ico_end");
    const size_t file_size = (favicon_ico_end - favicon_ico_start);
    httpd_resp_set_type(req, "image/x-icon");
    httpd_resp_send(req, (const char*)favicon_ico_start, file_size);
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /home.html
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _home_page_get_handler(httpd_req_t* req) {
    extern const unsigned char home_html_start[] asm("_binary_home_html_start");
    extern const unsigned char home_html_end[] asm("_binary_home_html_end");
    const size_t file_size = (home_html_end - home_html_start);
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, (const char*)home_html_start, file_size);
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /home_styles.css
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _home_styles_get_handler(httpd_req_t* req) {
    extern const unsigned char home_styles_css_start[] asm("_binary_home_styles_css_start");
    extern const unsigned char home_styles_css_end[] asm("_binary_home_styles_css_end");
    const size_t file_size = (home_styles_css_end - home_styles_css_start);
    httpd_resp_set_type(req, "text/css");
    httpd_resp_send(req, (const char*)home_styles_css_start, file_size);
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /home_scripts.js
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _home_scripts_get_handler(httpd_req_t* req) {
    extern const unsigned char home_scripts_js_start[] asm("_binary_home_scripts_js_start");
    extern const unsigned char home_scripts_js_end[] asm("_binary_home_scripts_js_end");
    const size_t file_size = (home_scripts_js_end - home_scripts_js_start);
    httpd_resp_set_type(req, "text/javascript");
    httpd_resp_send(req, (const char*)home_scripts_js_start, file_size);
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /settings/settings.html
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _settings_page_get_handler(httpd_req_t* req) {
    extern const unsigned char settings_html_start[] asm("_binary_settings_html_start");
    extern const unsigned char settings_html_end[] asm("_binary_settings_html_end");
    const size_t file_size = (settings_html_end - settings_html_start);
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, (const char*)settings_html_start, file_size);
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /settings/settings_styles.css
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _settings_styles_get_handler(httpd_req_t* req) {
    extern const unsigned char settings_styles_css_start[] asm("_binary_settings_styles_css_start");
    extern const unsigned char settings_styles_css_end[] asm("_binary_settings_styles_css_end");
    const size_t file_size = (settings_styles_css_end - settings_styles_css_start);
    httpd_resp_set_type(req, "text/css");
    httpd_resp_send(req, (const char*)settings_styles_css_start, file_size);
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /settings/settings_scripts.js
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _settings_scripts_get_handler(httpd_req_t* req) {
    extern const unsigned char settings_scripts_js_start[] asm("_binary_settings_scripts_js_start");
    extern const unsigned char settings_scripts_js_end[] asm("_binary_settings_scripts_js_end");
    const size_t file_size = (settings_scripts_js_end - settings_scripts_js_start);
    httpd_resp_set_type(req, "text/javascript");
    httpd_resp_send(req, (const char*)settings_scripts_js_start, file_size);
    return ESP_OK;
}

/**
 * @brief Handle setting request via GET, return settings page or set parameters
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _settings_get_handler(httpd_req_t* req) {
    struct stat file_stat;
    char filepath[FAT_FS_FILE_PATH_MAX];

    const char* filename = _get_path_from_uri(filepath, FAT_FS_WEB_PATH, req->uri, sizeof(filepath));
    if (!filename) {
        /* Respond with 500 Internal Server Error */
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Filename too long");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "%s filepath: %s", __FUNCTION__, filepath);
    // ESP_LOGI(TAG, "%s filename: %s", __FUNCTION__, filename);

    char query[160], mode[16], ap_ssid[WIFI_CTRL_SSID_LEN], ap_passwd[WIFI_CTRL_PWD_LEN], sta_ssid[WIFI_CTRL_SSID_LEN],
        sta_passwd[WIFI_CTRL_PWD_LEN];

    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        ESP_LOGI(TAG, "Query: %s", query);

        if (httpd_query_key_value(query, "wifimode", mode, sizeof(mode)) == ESP_OK) {
            ESP_LOGI(TAG, "WIFI Mode: %s", mode);
        }

        if (httpd_query_key_value(query, "apssid", ap_ssid, sizeof(ap_ssid)) == ESP_OK) {
            ESP_LOGI(TAG, "AP SSID: %s", ap_ssid);
        }

        if (httpd_query_key_value(query, "appassword", ap_passwd, sizeof(ap_passwd)) == ESP_OK) {
            ESP_LOGI(TAG, "AP password: %s", ap_passwd);
        }

        if (httpd_query_key_value(query, "stassid", sta_ssid, sizeof(sta_ssid)) == ESP_OK) {
            ESP_LOGI(TAG, "STA SSID: %s", sta_ssid);
        }

        if (httpd_query_key_value(query, "stapassword", sta_passwd, sizeof(sta_passwd)) == ESP_OK) {
            ESP_LOGI(TAG, "STA password: %s", sta_passwd);
        }

        wifi_ctrl_set(mode, ap_ssid, ap_passwd, sta_ssid, sta_passwd);

        /* Send countdown to client*/
        const char* countdown = "10";
        httpd_resp_send(req, countdown, strlen(countdown));
        vTaskDelay(3000 / portTICK_PERIOD_MS);

        /* Reset to configured wifi mode */
        esp_restart();
        return ESP_OK;
    } else {
        if (stat(filepath, &file_stat) == 0) {
            return _send_file(req, filepath, filename);
        } else {
            ESP_LOGW(TAG, "Not found %s in filesystem, will try to find in hardcoded", filepath);

            if (strcmp(filename, "/settings/settings.html") == 0) {
                return _settings_page_get_handler(req);
            } else if (strcmp(filename, "/settings/settings_styles.css") == 0) {
                return _settings_styles_get_handler(req);
            } else if (strcmp(filename, "/settings/settings_scripts.js") == 0) {
                return _settings_scripts_get_handler(req);
            }

            ESP_LOGE(TAG, "Not found %s in hardcoded", filename);
            /* Respond with 404 Not Found */
            httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "File does not exist");
        }
    }

    return ESP_OK;
}

/**
 * @brief Handle various download pages(home, flash, sdo) requests via GET
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _download_pages_get_handler(httpd_req_t* req) {
    struct stat file_stat;
    char filepath[FAT_FS_FILE_PATH_MAX];

    const char* filename = _get_path_from_uri(filepath, FAT_FS_WEB_PATH, req->uri, sizeof(filepath));
    if (!filename) {
        /* Respond with 500 Internal Server Error */
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Filename too long");
        return ESP_OK;
    }

    if (strcmp(filename, "/index.html") == 0) {
        return _redirect_index_html_get_handler(req);
    }

    if (strcmp(filename, "/") == 0) {
        strlcpy(filepath, FAT_FS_WEB_PATH, sizeof(filepath));
        strlcat(filepath, "/home.html", sizeof(filepath));
        filename = filepath + strlen(FAT_FS_WEB_PATH);
    }

    ESP_LOGI(TAG, "%s filepath: %s", __FUNCTION__, filepath);
    // ESP_LOGI(TAG, "%s filename: %s", __FUNCTION__, filename);

    if (stat(filepath, &file_stat) == 0) {
        return _send_file(req, filepath, filename);
    } else {
        ESP_LOGW(TAG, "Not found %s in filesystem, will try to find in hardcoded", filepath);

        if (strcmp(filename, "/home.html") == 0) {
            return _home_page_get_handler(req);
        } else if (strcmp(filename, "/favicon.ico") == 0) {
            return _favicon_get_handler(req);
        } else if (strcmp(filename, "/home_styles.css") == 0) {
            return _home_styles_get_handler(req);
        } else if (strcmp(filename, "/home_scripts.js") == 0) {
            return _home_scripts_get_handler(req);
        }

        ESP_LOGE(TAG, "Not found %s in hardcoded", filename);
        /* Respond with 404 Not Found */
        httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "File does not exist");
    }

    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /filemanager/fm_list.html
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _fm_list_page_get_handler(httpd_req_t* req) {
    extern const unsigned char fm_list_start[] asm("_binary_fm_list_html_start");
    extern const unsigned char fm_list_end[] asm("_binary_fm_list_html_end");
    const size_t file_size = (fm_list_end - fm_list_start);
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, (const char*)fm_list_start, file_size);
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /filemanager/fm_list_styles.css
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _fm_list_styles_get_handler(httpd_req_t* req) {
    extern const unsigned char fm_list_styles_start[] asm("_binary_fm_list_styles_css_start");
    extern const unsigned char fm_list_styles_end[] asm("_binary_fm_list_styles_css_end");
    const size_t file_size = (fm_list_styles_end - fm_list_styles_start);
    httpd_resp_set_type(req, "text/css");
    httpd_resp_send(req, (const char*)fm_list_styles_start, file_size);
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /filemanager/fm_list_scripts.js
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _fm_list_scripts_get_handler(httpd_req_t* req) {
    extern const unsigned char fm_list_scripts_start[] asm("_binary_fm_list_scripts_js_start");
    extern const unsigned char fm_list_scripts_end[] asm("_binary_fm_list_scripts_js_end");
    const size_t file_size = (fm_list_scripts_end - fm_list_scripts_start);
    httpd_resp_set_type(req, "text/javascript");
    httpd_resp_send(req, (const char*)fm_list_scripts_start, file_size);
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send JSON object
 *        with the list of files and directories in the specified directory
 * @param[in] req: HTTP request handle
 * @param[in] dirpath: Directory, like "/disk/dir"
 * @retval A value of type esp_err_t
 * @note JSON object, e.g., 
 *       {"files": [{"name": "file1.txt", "type": "file" or "directory" , "size": 1024}, ...]}
 */

static esp_err_t _fm_list_dir_get_handler(httpd_req_t* req, const char* dirpath) {
    char entrypath[FAT_FS_FILE_PATH_MAX];
    char entrysize[16];
    const char* entrytype;

    struct dirent* entry;
    struct stat entry_stat;

    DIR* dir = opendir(dirpath);
    const size_t dirpath_len = strlen(dirpath);

    /* Retrieve the base path of file storage to construct the full path */
    strlcpy(entrypath, dirpath, sizeof(entrypath));

    if (!dir) {
        ESP_LOGE(TAG, "Failed to open dir : %s", dirpath);
        /* Respond with 404 Not Found */
        httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Directory does not exist");
        return ESP_OK;
    }

    cors_add_headers(req);

    /* Start send the JSON object */
    httpd_resp_set_type(req, "application/json; charset=utf-8");
    httpd_resp_sendstr_chunk(req, "{\"files\":[");

    /* Iterate over all files / folders and fetch their names and sizes */
    uint32_t file_num_count = 0;
    uint32_t dir_num_count = 0;
    bool first = true;
    while ((entry = readdir(dir)) != NULL) {
        entrytype = (entry->d_type == DT_DIR ? "directory" : "file");
        if (entry->d_type == DT_DIR) {
            /* Skip the current and parent directory entries */
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }
            dir_num_count++;
        } else {
            file_num_count++;
        }
        strlcpy(entrypath + dirpath_len, entry->d_name, sizeof(entrypath) - dirpath_len);
        if (stat(entrypath, &entry_stat) == -1) {
            ESP_LOGE(TAG, "Failed to stat %s : %s", entrytype, entry->d_name);
            continue;
        }
        sprintf(entrysize, "%ld", entry_stat.st_size);
        ESP_LOGD(TAG, "Found %s : %s (%s bytes)", entrytype, entry->d_name, entrysize);

        /* URL encode the filename for safe use in HTML href attributes */
        // char encoded_filename[CONFIG_FATFS_MAX_LFN * 3 + 1];
        // _url_encode(encoded_filename, entry->d_name, sizeof(encoded_filename));

        if (first) {
            first = false;
        } else {
            httpd_resp_sendstr_chunk(req, ",");
        }

        httpd_resp_sendstr_chunk(req, "{\"name\":\"");
        httpd_resp_sendstr_chunk(req, entry->d_name);
        if (entry->d_type == DT_DIR) {
            httpd_resp_sendstr_chunk(req, "/");
        }
        httpd_resp_sendstr_chunk(req, "\",\"type\":\"");
        httpd_resp_sendstr_chunk(req, entrytype);
        httpd_resp_sendstr_chunk(req, "\",\"size\":\"");
        httpd_resp_sendstr_chunk(req, entrysize);
        httpd_resp_sendstr_chunk(req, "\"}");
    }
    closedir(dir);
    ESP_LOGI(TAG, "Found %u files and %u directories in %s", (unsigned int)file_num_count, (unsigned int)dir_num_count,
             dirpath);

    /* Finish the JSON object */
    httpd_resp_sendstr_chunk(req, "]}");

    /* Send empty chunk to signal HTTP response completion */
    httpd_resp_sendstr_chunk(req, NULL);
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /filemanager/fm_upload.html
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _fm_upload_page_get_handler(httpd_req_t* req) {
    extern const unsigned char fm_upload_html_start[] asm("_binary_fm_upload_html_start");
    extern const unsigned char fm_upload_html_end[] asm("_binary_fm_upload_html_end");
    const size_t file_size = (fm_upload_html_end - fm_upload_html_start);
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, (const char*)fm_upload_html_start, file_size);
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /filemanager/fm_upload_styles.css
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _fm_upload_styles_get_handler(httpd_req_t* req) {
    extern const unsigned char fm_upload_styles_start[] asm("_binary_fm_upload_styles_css_start");
    extern const unsigned char fm_upload_styles_end[] asm("_binary_fm_upload_styles_css_end");
    const size_t file_size = (fm_upload_styles_end - fm_upload_styles_start);
    httpd_resp_set_type(req, "text/css");
    httpd_resp_send(req, (const char*)fm_upload_styles_start, file_size);
    return ESP_OK;
}

/**
 * @brief Respond to GET requests, send /filemanager/fm_upload_scripts.js
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _fm_upload_scripts_get_handler(httpd_req_t* req) {
    extern const unsigned char fm_upload_scripts_start[] asm("_binary_fm_upload_scripts_js_start");
    extern const unsigned char fm_upload_scripts_end[] asm("_binary_fm_upload_scripts_js_end");
    const size_t file_size = (fm_upload_scripts_end - fm_upload_scripts_start);
    httpd_resp_set_type(req, "text/javascript");
    httpd_resp_send(req, (const char*)fm_upload_scripts_start, file_size);
    return ESP_OK;
}

/**
 * @brief Handle filemanager reset MSC request via GET
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _fm_reset_msc_get_handler(httpd_req_t* req) {
    _usbd_vbus_enable(false);
    vTaskDelay(20 / portTICK_PERIOD_MS);
    _usbd_vbus_enable(true);

    httpd_resp_set_status(req, "200 OK");
    httpd_resp_set_type(req, "text/plain");
    httpd_resp_sendstr(req, "MSC Reset succeed");
    return ESP_OK;
}

/**
 * @brief Handle filemanager various requests via GET(Download Page、Folder、File, etc.)
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 * ```
 *   If the URL is a directory, then return the list of contents in that directory at runtime.
 *   If the URL is a file, then return that file.
 *   If the URL is command, then execute the command.
 *   If the URL is not found, then return a 404 error.
 * ```
 */
static esp_err_t _fm_get_handler(httpd_req_t* req) {
    struct stat file_stat;
    char filepath[FAT_FS_FILE_PATH_MAX];
    const char* base_path = ((struct http_server_data*)req->user_ctx)->base_path;

    const char* filename = _get_path_from_uri(filepath, "", req->uri + sizeof("/filemanager") - 1, sizeof(filepath));
    if (!filename) {
        /* Respond with 500 Internal Server Error */
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Filename too long");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "%s filepath: %s", __FUNCTION__, filepath);
    // ESP_LOGI(TAG, "%s filename: %s", __FUNCTION__, filename);

    if (filename[strlen(filename) - 1] == '/' && utils_str_starts_with(filename, "/list/")) {
        /* If name has trailing '/' and is list command, respond with listing directory */
        filename =
            _get_path_from_uri(filepath, base_path, req->uri + sizeof("/filemanager/list") - 1, sizeof(filepath));
        if (!filename) {
            /* Respond with 500 Internal Server Error */
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Filename too long");
            return ESP_OK;
        }
        return _fm_list_dir_get_handler(req, filepath);
    }

    if (strcmp(filename, "/reset_msc") == 0) {
        return _fm_reset_msc_get_handler(req);
    }

    if (filename[strlen(filename) - 1] == '/' && !utils_str_starts_with(filename, "/list/")) {
        /* If name has trailing '/' and is not list command, respond with home page */
        strlcpy(filepath, FAT_FS_WEB_PATH, sizeof(filepath));
        strlcat(filepath, "/filemanager/fm_list.html", sizeof(filepath));
        filename = filepath + strlen(FAT_FS_WEB_PATH);
    } else {
        if (strcmp(filename, "/fm_list.html") == 0 || strcmp(filename, "/fm_list_styles.css") == 0 ||
            strcmp(filename, "/fm_list_scripts.js") == 0 || strcmp(filename, "/fm_upload.html") == 0 ||
            strcmp(filename, "/fm_upload_styles.css") == 0 || strcmp(filename, "/fm_upload_scripts.js") == 0) {
            filename = _get_path_from_uri(filepath, FAT_FS_WEB_PATH, req->uri, sizeof(filepath));
        } else {
            filename = _get_path_from_uri(filepath, base_path, req->uri + sizeof("/filemanager") - 1, sizeof(filepath));
        }
    }

    if (!filename) {
        /* Respond with 500 Internal Server Error */
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Filename too long");
        return ESP_OK;
    }

    if (stat(filepath, &file_stat) == 0) {
        return _send_file(req, filepath, filename);
    } else {
        ESP_LOGW(TAG, "Not found %s in filesystem, will try to find in hardcoded", filepath);

        if (strcmp(filename, "/filemanager/fm_list.html") == 0) {
            return _fm_list_page_get_handler(req);
        } else if (strcmp(filename, "/filemanager/fm_list_styles.css") == 0) {
            return _fm_list_styles_get_handler(req);
        } else if (strcmp(filename, "/filemanager/fm_list_scripts.js") == 0) {
            return _fm_list_scripts_get_handler(req);
        } else if (strcmp(filename, "/filemanager/fm_upload.html") == 0) {
            return _fm_upload_page_get_handler(req);
        } else if (strcmp(filename, "/filemanager/fm_upload_styles.css") == 0) {
            return _fm_upload_styles_get_handler(req);
        } else if (strcmp(filename, "/filemanager/fm_upload_scripts.js") == 0) {
            return _fm_upload_scripts_get_handler(req);
        }

        ESP_LOGE(TAG, "Not found %s in hardcoded", filename);
        /* Respond with 404 Not Found */
        httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "File does not exist");
        return ESP_OK;
    }

    return ESP_OK;
}

/**
 * @brief Handle filemanager upload request via POST, receive file
 * @param[in] req: HTTP request handle
 * @param [in] filepath: File path, like "/disk/dir/test.txt"
 * @param[in] filename: File name, like "/dir/test.txt"
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _fm_upload_post_handler(httpd_req_t* req, const char* filepath, const char* filename) {
    struct stat file_stat;
    struct http_server_data* server_data = (struct http_server_data*)req->user_ctx;

    /* Filename cannot have a trailing '/' */
    if (filename[strlen(filename) - 1] == '/') {
        ESP_LOGE(TAG, "Invalid filename : %s", filename);
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Invalid filename");
        return ESP_OK;
    }

    if (stat(filepath, &file_stat) == 0) {
        ESP_LOGE(TAG, "File already exists : %s", filepath);
        /* Respond with 400 Bad Request */
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "File already exists");
        return ESP_OK;
    }

    /* File cannot be larger than a limit, unless unlimited (-1) */
    if (UPLOAD_MAX_FILE_SIZE_MB != -1 && req->content_len > UPLOAD_MAX_FILE_SIZE) {
        ESP_LOGE(TAG, "File too large : %d bytes", req->content_len);
        /* Respond with 400 Bad Request */
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "File size must be less than " UPLOAD_MAX_FILE_SIZE_MB_STR);
        /* Return failure to close underlying connection else the
         * incoming file content will keep the socket busy */
        return ESP_OK;
    }

    /* Use the async write system for all files */
    int remaining = req->content_len;
    bool file_write_success = true;
    xEventGroupClearBits(server_data->file_event_group, FILE_WRITE_DONE_BIT);
    /* Generate random file ID to identify different chunks of the same file,
     * limited to 14 bits */
    uint16_t file_id = (uint16_t)(esp_random() & FILE_ID_MASK);
    bool is_first_chunk = true;

    ESP_LOGI(TAG, "Starting upload of %s with file ID: %u, size: %d bytes", filename, (unsigned int)file_id,
             req->content_len);

    /* Loop to receive file chunk, then write to ringbuffer, util receive complete or error occurred */
    while (remaining > 0 && file_write_success) {
        ESP_LOGD(TAG, "Remaining size: %d bytes", remaining);
        int to_read = MIN(remaining, FILE_WRITE_BUFFER_SIZE);

        /* Calculate required memory size */
        size_t header_size = sizeof(item_header_t);
        size_t path_size = 0;
        size_t buffer_size = 0;

        if (is_first_chunk) {
            /* First chunk needs extra space to store the file path */
            path_size = strlen(filepath) + 1;  // Including null terminator
            buffer_size = header_size + path_size + to_read;
        } else {
            /* Middle and final chunks only need header plus data space */
            buffer_size = header_size + to_read;
        }

        /* Get buffer of sufficient size from the RingBuffer */
        void* buf = NULL;
        if (xRingbufferSendAcquire(server_data->file_ring_buffer, &buf, buffer_size, portMAX_DELAY) != pdTRUE) {
            ESP_LOGE(TAG, "Failed to acquire ring buffer");
            file_write_success = false;
            break;
        }

        /* First set up the item header */
        item_header_t* header = (item_header_t*)buf;

        /* Set header information */
        if (is_first_chunk && remaining - to_read <= 0) {
            /* Single chunk file: first and final at the same time */
            header->file_id = ENCODE_FILE_ID(CHUNK_TYPE_FIRST_FINAL, file_id);
            header->path_len = path_size - 1;  // Not including null terminator

            /* Copy file path after the header */
            char* path_ptr = (char*)buf + header_size;
            strcpy(path_ptr, filepath);

            /* Mark that it's no longer the first chunk */
            is_first_chunk = false;
        } else if (is_first_chunk) {
            /* First chunk: encode type and save path length */
            header->file_id = ENCODE_FILE_ID(CHUNK_TYPE_FIRST, file_id);
            header->path_len = path_size - 1;  // Not including null terminator

            /* Copy file path after the header */
            char* path_ptr = (char*)buf + header_size;
            strcpy(path_ptr, filepath);

            /* Mark that it's no longer the first chunk */
            is_first_chunk = false;
        } else if (remaining - to_read <= 0) {
            /* Final chunk: encode type as FINAL */
            header->file_id = ENCODE_FILE_ID(CHUNK_TYPE_FINAL, file_id);
            header->path_len = 0;
        } else {
            /* Middle chunk: encode type as MIDDLE */
            header->file_id = ENCODE_FILE_ID(CHUNK_TYPE_MIDDLE, file_id);
            header->path_len = 0;
        }

        header->data_size = to_read;

        /* Prepare location to receive HTTP data(file) */
        char* data_buf;
        if (GET_CHUNK_TYPE(header->file_id) == CHUNK_TYPE_FIRST ||
            GET_CHUNK_TYPE(header->file_id) == CHUNK_TYPE_FIRST_FINAL) {
            data_buf = (char*)buf + header_size + path_size;
        } else {
            data_buf = (char*)buf + header_size;
        }

        /* Size of received a file chunk */
        int total_received = 0;

        /* Receive a file chunk(size specified by 'to_read') */
        while (total_received < to_read) {
            int received = httpd_req_recv(req, data_buf + total_received, to_read - total_received);
            if (received <= 0) {
                if (received == HTTPD_SOCK_ERR_TIMEOUT) {
                    continue;
                }
                /* Cancel buffer acquisition on error */
                xRingbufferSendComplete(server_data->file_ring_buffer, NULL);
                unlink(filepath);
                ESP_LOGE(TAG, "File reception failed!");
                httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to receive file");
                return ESP_OK;
            }
            total_received += received;
        }

        /* Complete buffer sending */
        if (xRingbufferSendComplete(server_data->file_ring_buffer, buf) != pdTRUE) {
            ESP_LOGE(TAG, "Failed to complete buffer send");
            file_write_success = false;
            break;
        }

        remaining -= total_received;
    }

    if (!file_write_success) {
        /* Send error if queueing failed */
        unlink(filepath);
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Server write queue full");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "File writing in background: %s (%d bytes)", filename, req->content_len);

    /* Wait for file write completion or timeout */
    TickType_t timeout_ticks = (FILE_WRITE_TIMEOUT_MS <= 0) ? portMAX_DELAY : pdMS_TO_TICKS(FILE_WRITE_TIMEOUT_MS);
    EventBits_t bits =
        xEventGroupWaitBits(server_data->file_event_group, FILE_WRITE_DONE_BIT, pdTRUE, /* Clear bits after waiting */
                            pdFALSE,                                                    /* Wait for any bit (OR) */
                            timeout_ticks);

    if (bits & FILE_WRITE_SUCCESS_BIT) {
        ESP_LOGI(TAG, "File upload and write succeed: %s", filename);
    } else if (bits & FILE_WRITE_ERROR_BIT) {
        ESP_LOGE(TAG, "File write failed: %s", filename);
        /* File was already deleted by the write task */
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "File write failed");
        return ESP_OK;
    } else {
        ESP_LOGE(TAG, "File write timeout after %d ms: %s", FILE_WRITE_TIMEOUT_MS, filename);
        /* Timeout occurred, file might still be writing */
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "File write timeout");
        return ESP_OK;
    }

#ifdef CONFIG_HTTP_REDIRECT_TO_ROOT
    /* Redirect onto root to see the updated file list */
    httpd_resp_set_status(req, "303 See Other");
    httpd_resp_set_hdr(req, "Location", "/");
    httpd_resp_sendstr(req, "File uploaded succeed");
#else
    /* Just send success response without redirect */
    httpd_resp_set_status(req, "200 OK");
    httpd_resp_sendstr(req, "File uploaded succeed");
#endif

    return ESP_OK;
}

/**
 * @brief Handle filemanager create requests via POST, creat folder
 * @param[in] req: HTTP request handle
 * @param [in] filepath: File path, like "/disk/dir/"
 * @param[in] filename: File name, like "/dir/"
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _fm_create_post_handler(httpd_req_t* req, const char* filepath, const char* filename) {
    ESP_LOGI(TAG, "Creating folder : %s", filename);

    if (filename[strlen(filename) - 1] != '/') {
        ESP_LOGE(TAG, "Wrong folder name format");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Wrong folder name format");
        return ESP_OK;
    }

    int res = fs_create_folder(filepath);
    if (res == -1) {
        ESP_LOGE(TAG, "Create folder failed");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Create folder failed");
        return ESP_OK;
    }

    httpd_resp_set_status(req, "200 OK");
    httpd_resp_sendstr(req, "Created succeed");
    return ESP_OK;
}

/**
 * @brief Handle filemanager delete requests via POST, delete folder or file
 * @param[in] req: HTTP request handle
 * @param [in] filepath: File path, like "/disk/dir/test.txt" or "/disk/dir/"
 * @param[in] filename: File name, like "/dir/test.txt" or "/dir/"
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _fm_delete_post_handler(httpd_req_t* req, const char* filepath, const char* filename) {
    struct stat file_stat;

    if (filename[strlen(filename) - 1] == '/') {
        /* If filename have a trailing '/', delete folder */
        ESP_LOGI(TAG, "Deleting folder : %s", filename);
        int res = fs_delete_folder(filepath);
        if (res == -1) {
            ESP_LOGE(TAG, "Not found folder");
            httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Folder does not exist");
            return ESP_OK;
        } else if (res == -2) {
            ESP_LOGE(TAG, "Can't delete non-empty folder");
            httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Can't delete non-empty folder");
            return ESP_OK;
        } else if (res == -3) {
            ESP_LOGE(TAG, "Delete folder failed");
            httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Delete folder failed");
            return ESP_OK;
        }
    } else {
        /* Delete file */
        ESP_LOGI(TAG, "Deleting file : %s", filename);
        if (stat(filepath, &file_stat) == -1) {
            ESP_LOGE(TAG, "Not found file: %s", filename);
            /* Respond with 400 Bad Request */
            httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "File does not exist");
            return ESP_OK;
        }
        unlink(filepath);
    }

#ifdef CONFIG_HTTP_REDIRECT_TO_ROOT
    /* Redirect onto root to see the updated file list */
    httpd_resp_set_status(req, "303 See Other");
    httpd_resp_set_hdr(req, "Location", "/");
    httpd_resp_sendstr(req, "Deleted succeed");
#else
    /* Just send success response without redirect */
    httpd_resp_set_status(req, "200 OK");
    httpd_resp_sendstr(req, "Deleted succeed");
#endif
    return ESP_OK;
}

/**
 * @brief Handle filemanager various requests via POST(Create folder, Upload file, Delete folder/file)
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _fm_post_handler(httpd_req_t* req) {
    char filepath[FAT_FS_FILE_PATH_MAX];
    const char* base_path = ((struct http_server_data*)req->user_ctx)->base_path;

    const char* filename = _get_path_from_uri(filepath, "", req->uri + sizeof("/filemanager") - 1, sizeof(filepath));
    if (!filename) {
        /* Respond with 500 Internal Server Error */
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Filename too long");
        return ESP_OK;
    }

    ESP_LOGI(TAG, "%s filepath: %s", __FUNCTION__, filepath);
    // ESP_LOGI(TAG, "%s filename: %s", __FUNCTION__, filename);

    if (utils_str_starts_with(filename, "/create/")) {
        /* Skip leading "/create" from URI to get filename.
           Note sizeof() counts NULL termination hence the -1 */
        filename =
            _get_path_from_uri(filepath, base_path, req->uri + sizeof("/filemanager/create") - 1, sizeof(filepath));
        if (!filename) {
            /* Respond with 500 Internal Server Error */
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Filename too long");
            return ESP_OK;
        }
        return _fm_create_post_handler(req, filepath, filename);
    }

    if (utils_str_starts_with(filename, "/upload/")) {
        /* Skip leading "/upload" from URI to get filename.
           Note sizeof() counts NULL termination hence the -1 */
        filename =
            _get_path_from_uri(filepath, base_path, req->uri + sizeof("/filemanager/upload") - 1, sizeof(filepath));
        if (!filename) {
            /* Respond with 500 Internal Server Error */
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Filename too long");
            return ESP_OK;
        }
        return _fm_upload_post_handler(req, filepath, filename);
    }

    if (utils_str_starts_with(filename, "/delete/")) {
        /* Skip leading "/delete" from URI to get filename.
           Note sizeof() counts NULL termination hence the -1 */
        filename =
            _get_path_from_uri(filepath, base_path, req->uri + sizeof("/filemanager/delete") - 1, sizeof(filepath));
        if (!filename) {
            /* Respond with 500 Internal Server Error */
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Filename too long");
            return ESP_OK;
        }
        return _fm_delete_post_handler(req, filepath, filename);
    }

    ESP_LOGE(TAG, "Invalid POST request");
    /* Respond with 400 Bad Request */
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid POST request");
    return ESP_OK;
}

/**
 * @brief Custom session opening callback.
 * @param[in] hd: HTTP server handle
 * @param[in] sockfd: Socket file descriptor
 * @retval
 * @note
 */
static esp_err_t _open_fn(httpd_handle_t hd, int sockfd) {
    ESP_LOGI(TAG, "Socket %d opening", sockfd);
    return ESP_OK;
}

/**
 * @brief Custom session closing callback
 * @param[in] hd: HTTP server handle
 * @param[in] sockfd: Socket file descriptor
 * @retval
 * @note
 */
static void _close_fn(httpd_handle_t hd, int sockfd) {
    ESP_LOGI(TAG, "Socket %d closing", sockfd);
    close(sockfd);
    if (sockfd == s_server_data->ws_fd) {
        s_server_data->ws_fd = -1;
        ESP_LOGI(TAG, "WebSocket %d closed");
    } else {
        ESP_LOGI(TAG, "Socket %d closed", sockfd);
    }
}

#if CONFIG_HTTPD_WS_PRE_HANDSHAKE_CB_SUPPORT
/**
 * @brief Handle websocket pre handshake request via GET
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _ws_pre_handshake_cb(httpd_req_t* req) {
    ESP_LOGI(TAG, "WebSocket pre handshake");

    // Get the URI with query string
    const char* uri = req->uri;
    ESP_LOGI(TAG, "Requested URI: %s", uri ? uri : "NULL");

    int wsfd = httpd_req_to_sockfd(req);

    // Check if the query string contains "token=**"
    if (uri && strstr(uri, WS_TOKEN_STR) != NULL) {
        ESP_LOGI(TAG, "Valid token found, accepting handshake");

        if (-1 != s_server_data->ws_fd) {
            httpd_sess_trigger_close(req->handle, s_server_data->ws_fd);
            ESP_LOGW(TAG, "Will close existing WebSocket %d, and accept new %d", s_server_data->ws_fd, wsfd);
        } else {
            ESP_LOGI(TAG, "Will accept WebSocket %d", wsfd);
        }
        return ESP_OK;
    }
    ESP_LOGI(TAG, "No valid token found, rejecting handshake of WebSocket %d", wsfd);
    return ESP_FAIL;
}
#endif

#ifdef CONFIG_HTTPD_WS_POST_HANDSHAKE_CB_SUPPORT
/**
 * @brief Handle websocket post handshake request via GET
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _ws_post_handshake_cb(httpd_req_t* req) {
    ESP_LOGI(TAG, "WebSocket post handshake");

    esp_err_t ret = ESP_OK;

    // Get the URI with query string
    const char* uri = req->uri;
    ESP_LOGI(TAG, "WebSocket connection establishing for URI: %s", uri ? uri : "NULL");

    // Send a welcome message to the client
    httpd_ws_frame_t ws_pkt;
    memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;
    ws_pkt.payload = (uint8_t*)"Welcome to the WebSocket Server (post-handshake)!";
    ws_pkt.len = strlen((char*)ws_pkt.payload);
    ret = httpd_ws_send_frame(req, &ws_pkt);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Send welcome to WebSocket cilent failed with %d", ret);
        return ret;
    }

    /* Save the ws socket fd */
    s_server_data->ws_fd = httpd_req_to_sockfd(req);
    ESP_LOGI(TAG, "WebSocket connection established, socket: %d", s_server_data->ws_fd);

    /* Restore parameter, then send to the client */
    if (utils_str_starts_with(uri, "/WebSocket/alarm") || utils_str_starts_with(uri, "/WebSocket/canrec")) {
        uint32_t baud = 0;
        size_t len = sizeof(uint32_t);
        nvs_opt_get(NVS_TYPE_U32, "can_brg_baud", &baud, &len);
        remote_log(REMOTE_LOG_TYPE_JSON, "{\"type\":\"rcy\",\"baud\":\"%lu\"}", baud);
    } else if (utils_str_starts_with(uri, "/WebSocket/sdo")) {
        uint32_t baud = 0;
        uint8_t nodeid = 0;
        size_t len = sizeof(uint32_t);
        nvs_opt_get(NVS_TYPE_U32, "sdo_baud", &baud, &len);
        len = sizeof(uint8_t);
        nvs_opt_get(NVS_TYPE_U8, "sdo_nodeid", &nodeid, &len);
        remote_log(REMOTE_LOG_TYPE_JSON, "{\"type\":\"rcy\",\"baud\":\"%lu\",\"nodeid\":\"%d\"}", baud, nodeid);
    } else if (utils_str_starts_with(uri, "/WebSocket/flash")) {
        char proto[8] = {0};
        uint32_t baud = 0;
        uint32_t txid = 0;
        uint32_t rxid = 0;
        uint32_t auxid = 0;
        size_t len = sizeof(proto);
        nvs_opt_get(NVS_TYPE_STR, "flash_proto", proto, &len);
        len = sizeof(uint32_t);
        nvs_opt_get(NVS_TYPE_U32, "flash_baud", &baud, &len);
        nvs_opt_get(NVS_TYPE_U32, "flash_txid", &txid, &len);
        nvs_opt_get(NVS_TYPE_U32, "flash_rxid", &rxid, &len);
        nvs_opt_get(NVS_TYPE_U32, "flash_auxid", &auxid, &len);
        remote_log(
            REMOTE_LOG_TYPE_JSON,
            "{\"type\":\"rcy\",\"proto\":\"%s\",\"baud\":\"%lu\",\"txid\":\"%lu\",\"rxid\":\"%lu\",\"auxid\":\"%lu\"}",
            proto, baud, txid, rxid, auxid);
    }

    return ESP_OK;
}
#endif

/**
 * @brief Async send the message in queue to websocket client
 * @param[in] arg: Message
 * @retval
 * @note This function should be pushed into the queue through httpd_queue_work
 */
static void _ws_send_msg_async(void* arg) {
    char* msg = (char*)arg;
    if (!msg) return;

    if (s_server_data && s_server_data->hd && s_server_data->ws_fd != -1 &&
        HTTPD_WS_CLIENT_WEBSOCKET == httpd_ws_get_fd_info(s_server_data->hd, s_server_data->ws_fd)) {
        httpd_ws_frame_t ws_pkt = {
            .payload = (uint8_t*)msg,
            .len = strlen(msg),
            .type = HTTPD_WS_TYPE_TEXT,
        };
        if (ESP_OK != httpd_ws_send_frame_async(s_server_data->hd, s_server_data->ws_fd, &ws_pkt)) {
            ESP_LOGE(TAG, "httpd_ws_send_frame_async failed");
        }
    }

    free(msg);
}

/**
 * @brief Async send the data complete callback
 * @param[in] err: Error code
 * @param[in] socket: Socket fd
 * @param[in] arg
 * @retval
 * @note
 */
static void _ws_send_data_async_done_cb(esp_err_t err, int socket, void* arg) {
    uint8_t* data_copy = (uint8_t*)arg;
    if (data_copy) {
        free(data_copy);
    }
}

/**
 * @brief Handle WebSocket message
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
static esp_err_t _ws_handler(httpd_req_t* req) {
    httpd_ws_frame_t ws_pkt;
    uint8_t* buf = NULL;
    memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
    /* Set max_len = 0 to get the frame len and type */
    esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get ws frame length: %d", ret);
        goto ws_handler_end;
    }
    if (ws_pkt.len == 0) {
        ESP_LOGE(TAG, "ws packet length is 0");
        goto ws_handler_end;
    }

    /* ws_pkt.len + 1 is for NULL termination as we are expecting a string */
    buf = heap_caps_calloc(1, ws_pkt.len + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (buf == NULL) {
        ESP_LOGE(TAG, "Failed to calloc memory for ws buf");
        goto ws_handler_end;
    }
    ws_pkt.payload = buf;
    /* Set max_len = ws_pkt.len to get the frame payload */
    ret = httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get ws frame payload: %d", ret);
        goto ws_handler_end;
    }

    if (ws_pkt.type != HTTPD_WS_TYPE_TEXT) {
        ESP_LOGE(TAG, "Invalid ws frame type");
        goto ws_handler_end;
    }

    ESP_LOGI(TAG, "Got ws msg: %s", ws_pkt.payload);

    /* Echo message */
    // ret = httpd_ws_send_frame(req, &ws_pkt);
    // if (ret != ESP_OK) {
    //     ESP_LOGE(TAG, "Failed to echo send ws frame: %d", ret);
    // }

    /* Send "pong" if received "ping" */
    if (strncmp((char*)ws_pkt.payload, "ping", strlen("ping")) == 0) {
        ws_send_msg_async("pong");
        ESP_LOGI(TAG, "Sent ws msg: pong");
        goto ws_handler_end;
    }

    /* Try parse json */
    static sdo_client_req_t sdo_req = {0};
    static can_brg_config_t can_brg_cfg = {0};
    static eco_flash_config_t flash_cfg = {0};
    if (0 == try_parse_json_sdo_req((char*)ws_pkt.payload, ws_pkt.len, &sdo_req)) {
        if (SDO_CLIENT_REQ_CMD_START == sdo_req.cmd) {
            sdo_client_start(&sdo_req);
        } else if (SDO_CLIENT_REQ_CMD_START_CAN_BRG == sdo_req.cmd) {
            can_brg_cfg.bitrate_kbps = sdo_req.bitrate_kbps;
            can_brg_start(&can_brg_cfg);
        } else if (SDO_CLIENT_REQ_CMD_STOP_CAN_BRG == sdo_req.cmd) {
            can_brg_stop();
        } else {
            sdo_client_request(&sdo_req);
        }
    } else if (0 == try_parse_json_start_flash((char*)ws_pkt.payload, ws_pkt.len, &flash_cfg)) {
        if (flash_cfg.proto == ECO_FLASH_PROTO_UDS) {
            eco_uds_flash_start(&flash_cfg);
        } else if (flash_cfg.proto == ECO_FLASH_PROTO_CCP) {
            eco_ccp_flash_start(&flash_cfg);
        }
    } else {
        ESP_LOGW(TAG, "Not found valid json from ws msg");
    }

ws_handler_end:
    free(buf);
    return ESP_OK;
}

/**
 * @brief Start HTTP server
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 */
esp_err_t http_server_start(const char* base_path) {
    /* Validate file storage base path */
    if (!base_path) {  // || strcmp(base_path, "/spiflash") != 0) {
        ESP_LOGE(TAG, "base path can't be NULL");
        return ESP_ERR_INVALID_ARG;
    }

    if (s_server_data) {
        ESP_LOGE(TAG, "File server already started");
        return ESP_ERR_INVALID_STATE;
    }

    /* Allocate memory for server data */
    s_server_data = heap_caps_calloc(1, sizeof(struct http_server_data), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s_server_data) {
        ESP_LOGE(TAG, "Failed to allocate memory for server data");
        return ESP_ERR_NO_MEM;
    }
    s_server_data->hd = NULL;
    s_server_data->ws_fd = -1;
    s_server_data->file_dma_buffer = heap_caps_malloc(FILE_DMA_BUFFER_SIZE, MALLOC_CAP_DMA);
    if (!s_server_data->file_dma_buffer) {
        ESP_LOGE(TAG, "Failed to allocate DMA buffer");
        free(s_server_data);
        return ESP_ERR_NO_MEM;
    }

    /* Allocate memory for file read buffer */
    s_server_data->file_read_buffer = heap_caps_malloc(FILE_READ_BUFFER_SIZE, MALLOC_CAP_DMA);
    if (!s_server_data->file_read_buffer) {
        ESP_LOGE(TAG, "Failed to allocate read buffer");
        heap_caps_free(s_server_data->file_dma_buffer);
        free(s_server_data);
        return ESP_ERR_NO_MEM;
    }

    strlcpy(s_server_data->base_path, base_path, sizeof(s_server_data->base_path));

    /* Create ring buffer for zero-copy data transfer */
    s_server_data->file_ring_buffer = xRingbufferCreate(RINGBUF_SIZE, RINGBUF_TYPE_NOSPLIT);
    if (!s_server_data->file_ring_buffer) {
        ESP_LOGE(TAG, "Failed to create ring buffer");
        free(s_server_data->file_read_buffer);
        heap_caps_free(s_server_data->file_dma_buffer);
        free(s_server_data);
        return ESP_ERR_NO_MEM;
    }

    /* Create event group for file write synchronization */
    s_server_data->file_event_group = xEventGroupCreate();
    if (!s_server_data->file_event_group) {
        ESP_LOGE(TAG, "Failed to create event group");
        vRingbufferDelete(s_server_data->file_ring_buffer);
        free(s_server_data->file_read_buffer);
        heap_caps_free(s_server_data->file_dma_buffer);
        free(s_server_data);
        return ESP_ERR_NO_MEM;
    }

    /* Print buffer configuration information */
    ESP_LOGI(TAG, "File server buffer configuration:");
    ESP_LOGI(TAG, "  - Read buffer: %u KB", (unsigned int)(FILE_READ_BUFFER_SIZE / 1024));
    ESP_LOGI(TAG, "  - DMA buffer: %u KB", (unsigned int)(FILE_DMA_BUFFER_SIZE / 1024));
    ESP_LOGI(TAG, "  - Write buffer size: %u KB × %u items = %u KB total",
             (unsigned int)(FILE_WRITE_BUFFER_SIZE / 1024), (unsigned int)FILE_WRITE_BUFFER_COUNT,
             (unsigned int)(RINGBUF_SIZE / 1024));

    /* Start the httpd server */
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.task_priority = HTTPD_TASK_PRIORITY;
    config.core_id = HTTPD_TASK_CORE_ID;
    config.task_caps = (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    config.stack_size = HTTPD_TASK_STACK_SIZE;
    config.keep_alive_enable = true;
    config.keep_alive_idle = 5;
    config.keep_alive_interval = 5;
    config.keep_alive_count = 3;
    config.open_fn = _open_fn;
    config.close_fn = _close_fn;

    /* Create file write task */
    BaseType_t task_created =
        xTaskCreatePinnedToCore(_file_write_task, "file_write_task", FILE_WRITE_TASK_STACK_SIZE, s_server_data,
                                config.task_priority + 1, &s_file_write_task_handle, PRO_CPU_NUM);

    if (task_created != pdPASS) {
        ESP_LOGE(TAG, "Failed to create file write task");
        /* Free resources */
        vEventGroupDelete(s_server_data->file_event_group);
        vRingbufferDelete(s_server_data->file_ring_buffer);
        free(s_server_data->file_read_buffer);
        heap_caps_free(s_server_data->file_dma_buffer);
        free(s_server_data);
        return ESP_FAIL;
    }

    /* Use the URI wildcard matching function in order to
     * allow the same handler to respond to multiple different
     * target URIs which match the wildcard scheme */
    config.uri_match_fn = httpd_uri_match_wildcard;

    ESP_LOGI(TAG, "Starting HTTP Server");
    if (httpd_start(&s_server_data->hd, &config) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start file server!");
        return ESP_FAIL;
    }

    /* URI handler for settings Get */
    httpd_uri_t setting = {
        .uri = "/settings/*",
        .method = HTTP_GET,
        .handler = _settings_get_handler,
        .user_ctx = s_server_data,
    };
    httpd_register_uri_handler(s_server_data->hd, &setting);

    /* URI handler for filemanager GET */
    httpd_uri_t fm_get = {
        .uri = "/filemanager/*",
        .method = HTTP_GET,
        .handler = _fm_get_handler,
        .user_ctx = s_server_data,
    };
    httpd_register_uri_handler(s_server_data->hd, &fm_get);

    /* URI handler for filemanager POST */
    httpd_uri_t fm_post = {
        .uri = "/filemanager/*",
        .method = HTTP_POST,
        .handler = _fm_post_handler,
        .user_ctx = s_server_data,
    };
    httpd_register_uri_handler(s_server_data->hd, &fm_post);

    /* URI handler for WebSocket */
    httpd_uri_t websocket = {
        .uri = "/WebSocket/*",
        .method = HTTP_GET,
        .handler = _ws_handler,
        .user_ctx = s_server_data,
        .is_websocket = true,
#if CONFIG_HTTPD_WS_PRE_HANDSHAKE_CB_SUPPORT
        .ws_pre_handshake_cb = _ws_pre_handshake_cb,
#endif
#if CONFIG_HTTPD_WS_POST_HANDSHAKE_CB_SUPPORT
        .ws_post_handshake_cb = _ws_post_handshake_cb,
#endif
    };
    httpd_register_uri_handler(s_server_data->hd, &websocket);

    /* URI handler for downloading pages */
    httpd_uri_t file_download = {
        .uri = "/*",
        .method = HTTP_GET,
        .handler = _download_pages_get_handler,
        .user_ctx = s_server_data,
    };
    httpd_register_uri_handler(s_server_data->hd, &file_download);

    remote_log_register_fn(ws_send_msg_async);
    can_brg_register_fn(ws_send_data_async);

    return ESP_OK;
}

/**
 * @brief Stop HTTP server
 * @param
 * @retval
 * @note
 */
void http_server_stop(void) {
    remote_log_register_fn(NULL);
    can_brg_register_fn(NULL);

    if (s_file_write_task_handle) {
        vTaskDelete(s_file_write_task_handle);
        s_file_write_task_handle = NULL;
    }

    if (!s_server_data) {
        return;
    }

    if (s_server_data->hd) {
        httpd_stop(s_server_data->hd);
        s_server_data->hd = NULL;
    }

    if (s_server_data->file_event_group) {
        vEventGroupDelete(s_server_data->file_event_group);
        s_server_data->file_event_group = NULL;
    }

    if (s_server_data->file_ring_buffer) {
        vRingbufferDelete(s_server_data->file_ring_buffer);
        s_server_data->file_ring_buffer = NULL;
    }

    if (s_server_data->file_read_buffer) {
        free(s_server_data->file_read_buffer);
        s_server_data->file_read_buffer = NULL;
    }

    if (s_server_data->file_dma_buffer) {
        heap_caps_free(s_server_data->file_dma_buffer);
        s_server_data->file_dma_buffer = NULL;
    }

    free(s_server_data);
    s_server_data = NULL;
}

/**
 * @brief Sync send message to websocket client
 * @param[in] msg: Message, including null termination
 * @retval 0: success, -1: error
 * @note 
 */
int ws_send_msg(const char* msg) {
    ESP_RETURN_ON_FALSE(msg, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    uint32_t len = strlen(msg);
    char* msg_copy = NULL;

    ESP_GOTO_ON_FALSE(len > 0, ESP_FAIL, ws_send_msg_err, TAG, "Invalid message length");

    ESP_GOTO_ON_FALSE(s_server_data && s_server_data->hd, ESP_FAIL, ws_send_msg_err, TAG, "Invalid server data");

    if (s_server_data->ws_fd == -1 ||
        HTTPD_WS_CLIENT_WEBSOCKET != httpd_ws_get_fd_info(s_server_data->hd, s_server_data->ws_fd)) {
        goto ws_send_msg_err;
    }

    msg_copy = heap_caps_calloc(len + 1, sizeof(char), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_GOTO_ON_FALSE(msg_copy, ESP_ERR_NO_MEM, ws_send_msg_err, TAG, "Failed to allocate memory for msg_copy");
    memcpy(msg_copy, msg, len);

    httpd_ws_frame_t ws_pkt = {
        .payload = (uint8_t*)msg_copy,
        .len = len,
        .type = HTTPD_WS_TYPE_TEXT,
    };

    ret = httpd_ws_send_data(s_server_data->hd, s_server_data->ws_fd, &ws_pkt);
    if (ESP_OK != ret) {
        ESP_LOGE(TAG, "Sync send msg to WebSocket cilent failed");
    }

ws_send_msg_err:
    if (msg_copy) {
        free(msg_copy);
    }

    return ret == ESP_OK ? 0 : -1;
}

/**
 * @brief Async send message to websocket client, the message will be queued and sent later
 * @param[in] msg: Pointer to message
 * @retval 0: success, -1: error
 * @note The message will be copied to SPIRAM, and the caller is responsible for freeing the memory of parameter 'msg'.
 */
int ws_send_msg_async(const char* msg) {
    ESP_RETURN_ON_FALSE(msg, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    uint32_t len = strlen(msg);
    char* msg_copy = NULL;

    ESP_GOTO_ON_FALSE(len > 0, ESP_FAIL, ws_send_msg_async_err, TAG, "Invalid message length");

    ESP_GOTO_ON_FALSE(s_server_data && s_server_data->hd, ESP_FAIL, ws_send_msg_async_err, TAG, "Invalid server data");

    if (s_server_data->ws_fd == -1 ||
        HTTPD_WS_CLIENT_WEBSOCKET != httpd_ws_get_fd_info(s_server_data->hd, s_server_data->ws_fd)) {
        goto ws_send_msg_async_err;
    }

    msg_copy = heap_caps_calloc(len + 1, sizeof(char), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_GOTO_ON_FALSE(msg_copy, ESP_ERR_NO_MEM, ws_send_msg_async_err, TAG, "Failed to allocate memory for msg_copy");
    memcpy(msg_copy, msg, len);

    ESP_GOTO_ON_ERROR(httpd_queue_work(s_server_data->hd, _ws_send_msg_async, msg_copy), ws_send_msg_async_err, TAG,
                      "httpd_queue_work failed");

    return ret == ESP_OK ? 0 : -1;

ws_send_msg_async_err:
    if (msg_copy) {
        free(msg_copy);
    }
    return ret == ESP_OK ? 0 : -1;
}

/**
 * @brief Async send data to websocket client
 * @param[in] data: Pointer to data
 * @param[in] len: Length of data, in bytes
 * @param[in] is_copy: Whether to copy the data to SPIRAM or not
 * @retval 0: success, -1: error
 * @note If is_copy is true, the data will be copied to SPIRAM,
 *       and the caller is responsible for freeing the memory of parameter 'data'.
 *       If is_copy is false, the data will be used directly,f_settings_get_handler
 *       and the caller need not free the memory of parameter 'data',
 *       due to the data will be freed after sending whether succeed or not,
 *       so 'data' must be allocated.
 */
int ws_send_data_async(const uint8_t* data, uint32_t len, bool is_copy) {
    ESP_RETURN_ON_FALSE(len > 0 && data, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    esp_err_t ret = ESP_OK;
    uint8_t* data_copy = NULL;
    ESP_GOTO_ON_FALSE(s_server_data && s_server_data->hd && s_server_data->ws_fd != -1 &&
                          HTTPD_WS_CLIENT_WEBSOCKET == httpd_ws_get_fd_info(s_server_data->hd, s_server_data->ws_fd),
                      ESP_FAIL, ws_send_data_async_err, TAG, "Invalid server data");

    if (is_copy) {
        data_copy = heap_caps_calloc(len, sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        ESP_GOTO_ON_FALSE(data_copy, ESP_ERR_NO_MEM, ws_send_data_async_err, TAG,
                          "Failed to allocate memory for data_copy");
        memcpy(data_copy, data, len);
    } else {
        data_copy = (uint8_t*)data;
    }

    httpd_ws_frame_t ws_pkt = {
        .payload = data_copy,
        .len = len,
        .type = HTTPD_WS_TYPE_BINARY,
    };
    ESP_GOTO_ON_ERROR(httpd_ws_send_data_async(s_server_data->hd, s_server_data->ws_fd, &ws_pkt,
                                               _ws_send_data_async_done_cb, data_copy),
                      ws_send_data_async_err, TAG, "httpd_ws_send_data_async failed");

    return ret == ESP_OK ? 0 : -1;

ws_send_data_async_err:
    if (data_copy) {
        free(data_copy);
    }
    return ret == ESP_OK ? 0 : -1;
}

/****************EOF****************/
