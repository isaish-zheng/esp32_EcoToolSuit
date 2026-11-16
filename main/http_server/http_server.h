/**
******************************************************************************
* @file        http_server.h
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

#ifndef __HTTP_SERVER_H
#define __HTTP_SERVER_H

#include <ctype.h>
#include <dirent.h>
#include <fcntl.h>
#include <inttypes.h>
#include <string.h>
#include <sys/param.h>
#include <unistd.h>

#include "esp_heap_caps.h"
#include "esp_http_server.h"
#include "esp_check.h"
#include "esp_random.h"
#include "esp_rom_gpio.h"
#include "esp_vfs.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/ringbuf.h"
#include "freertos/task.h"
#include "sdkconfig.h"
#include "soc/gpio_sig_map.h"

#include "utils.h"
#include "http_cors.h"
#include "eco_uds_flash.h"
#include "eco_ccp_flash.h"
#include "remote_log.h"
#include "wifi_ctrl.h"
#include "fat_fs.h"
#include "sdo_client.h"
#include "can_bridge.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Size of HTTP file read buffer.
 * Size of buffer used when reading files from storage during HTTP downloads in bytes.
 * This affects the chunk size sent to clients.
 * Larger values may improve download speed but require more memory.
 */
#define FILE_READ_BUFFER_SIZE (8 * 1024)

/**
 * Set the maximum allowed an individual file upload size in megabytes.
 * Set -1 for no limit.
 */
#define UPLOAD_MAX_FILE_SIZE_MB (-1)
/* Max file upload size in bytes. */
#define UPLOAD_MAX_FILE_SIZE (UPLOAD_MAX_FILE_SIZE_MB * 1024 * 1024)
/* Nest two layers to expand the macro into a string literal */
#define STR_HELPER(x) #x
#define STR(x) STR_HELPER(x)
#define UPLOAD_MAX_FILE_SIZE_MB_STR STR(UPLOAD_MAX_FILE_SIZE_MB) "MB"

/**
 * File write task stack size.
 * Stack size in bytes for the file write task.
 * The task handles receiving data from the RingBuffer and writing it to the filesystem.
 */
#define FILE_WRITE_TASK_STACK_SIZE (1024 * 4)

/**
 * Number of RingBuffer items for file writes.
 * Number of items that can be stored in the RingBuffer.
 * Higher values allow for more pending file chunks in the buffer,
 * which can improve throughput with slower SD cards.
 */
#define FILE_WRITE_BUFFER_COUNT (3)
/**
 * Size of each RingBuffer item (BYTE)
 * This determines the maximum size of each data chunk during file transfers.
 * Larger values may improve throughput but require more memory.
 */
#define FILE_WRITE_BUFFER_SIZE (8 * 1024)
/**
 * RingBuffer size for file uploads use async write system.
 */
#define RINGBUF_SIZE (FILE_WRITE_BUFFER_SIZE * FILE_WRITE_BUFFER_COUNT)

/**
 * Size of DMA buffer for file write operations in bytes.
 * This buffer is used by the file system to improve write performance.
 * Increasing this value can improve SD card write throughput.
 */
#define FILE_DMA_BUFFER_SIZE (24 * 1024)

/**
 * File write timeout (milliseconds)
 * Maximum time to wait for file write completion in milliseconds.
 * After this timeout, the HTTP upload will fail with a timeout error.
 * Set -1 to wait indefinitely.
 */
#define FILE_WRITE_TIMEOUT_MS (-1)

/* Item types for different data chunks - encoded in high 2 bits of file_id */
typedef enum {
    /* First chunk containing filepath (00) */
    CHUNK_TYPE_FIRST = 0,
    /* Middle chunk with no filepath   (01) */
    CHUNK_TYPE_MIDDLE,
    /* Final chunk of the file         (10) */
    CHUNK_TYPE_FINAL,
    /* Single chunk containing path and final data (11) */
    CHUNK_TYPE_FIRST_FINAL
} chunk_type_t;

/* Bit manipulation macros for file_id */
/* Lower 14 bits for actual ID (0011 1111 1111 1111) */
#define FILE_ID_MASK 0x3FFF
/* Shift amount for type bits  */
#define TYPE_SHIFT 14
/* Upper 2 bits for type       (1100 0000 0000 0000) */
#define TYPE_MASK 0xC000

/* Encode type and ID into a single uint16_t */
#define ENCODE_FILE_ID(type, id) (((uint16_t)(type) << TYPE_SHIFT) | ((id) & FILE_ID_MASK))

/* Extract type from encoded file_id */
#define GET_CHUNK_TYPE(file_id) (((file_id) & TYPE_MASK) >> TYPE_SHIFT)

/* Extract actual ID from encoded file_id */
#define GET_FILE_ID(file_id) ((file_id) & FILE_ID_MASK)

/* Item header structure for ringbuffer items - fixed size and compact */
typedef struct __attribute__((packed)) {
    /* Encoded ID and type: [TT][ID 14bits] */
    uint16_t file_id;
    /* Length of filepath string (only in FIRST chunks) */
    uint16_t path_len;
    /* Actual data size */
    uint32_t data_size;
} item_header_t;

/* Event group bits for file write synchronization */
#define FILE_WRITE_SUCCESS_BIT BIT0
#define FILE_WRITE_ERROR_BIT BIT1
#define FILE_WRITE_DONE_BIT (FILE_WRITE_SUCCESS_BIT | FILE_WRITE_ERROR_BIT)

/* Structure for server data */
struct http_server_data {
    /* Base path of file storage */
    char base_path[ESP_VFS_PATH_MAX + 1];

    /* Read scratch buffer for temporary storage during file transfer */
    char* file_read_buffer;

    /* RingBuffer for file data transfer */
    RingbufHandle_t file_ring_buffer;

    /* DMA buffer for file writing */
    char* file_dma_buffer;

    /* Event group for file write completion synchronization */
    EventGroupHandle_t file_event_group;

    /* HTTP server handle */
    httpd_handle_t hd;

    /* Internal websocket fd in order to use out of request send */
    int ws_fd;
};

/* Websocket handshake token */
#define WS_TOKEN_PREFIX "token="
#ifndef PROJECT_NAME
#error "PROJECT_NAME not defined"
#endif
#define WS_TOKEN_STR WS_TOKEN_PREFIX PROJECT_NAME

#define HTTPD_TASK_STACK_SIZE   (1024 * 8)
#define HTTPD_TASK_PRIORITY     (tskIDLE_PRIORITY + 5)
#define HTTPD_TASK_CORE_ID      (APP_CPU_NUM)

/* Start HTTP server */
esp_err_t http_server_start(const char* base_path);
/* Stop HTTP server */
void http_server_stop(void);

/* Sync send message to websocket client */
int ws_send_msg(const char* msg);

/* Async send message to websocket client, the message will be queued and sent later */
int ws_send_msg_async(const char* msg);
/* Async send data to websocket client */
int ws_send_data_async(const uint8_t* data, uint32_t len, bool is_copy);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
